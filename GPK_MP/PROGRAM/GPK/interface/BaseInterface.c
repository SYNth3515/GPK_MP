extern void initFastReloadTable();

void InitBaseInterfaces()
{
	InterfaceStates.BackEnvironmentIsCreated = false;
	SetEventHandler("GetQuestTextFileName","GetQuestTextFileName",0);
	GameInterface.GameTime.sec = InterfaceStates.GameTime.sec;
	GameInterface.GameTime.min = InterfaceStates.GameTime.min;
	GameInterface.GameTime.hour = InterfaceStates.GameTime.hour;
	CreateEntity(&GameInterface,"xinterface");
	DelEventHandler("GetQuestTextFileName","GetQuestTextFileName");
	LayerAddObject("iExecute",&GameInterface,-100);
	LayerAddObject("iRealize",&GameInterface,-100);
	if(!IsEntity(&LanguageObject))
	{	CreateEntity(&LanguageObject,"obj_strservice");
	}
	InitLogInterface();
	InitBattleLandInterface();
	InterfaceStates.Launched = false;
	if( storeDayUpdateCnt>=0 ) // обновление магазина можно включить
	{
		Event("EvStoreDayUpdate");
	}
	LanguageCloseFile("LocLables.txt");
	g_LocLngFileID = LanguageOpenFile("LocLables.txt");
	InitTimerInterface();
	CoopBoot_Check();		// COOP s49
	if (!CheckAttribute(&InterfaceStates, "CoopActive")) { CoopBoot_Clean(); }		// COOP s49v
	SaveVer_Check();		// COOP s64
}

// COOP s49: "Кооп: Офицеры". The load screen (save_load.c) wrote SAVE\NetSaves\Coop.nsv with Pending = 1 and the tick of
// the button, then loaded the save. A save brings back the scripts it was made with, so the start of the host lives in
// segments compiled from the disk: this one (called by OnLoad of every save) and net\coop\CoopHost.c, which stays loaded
// for the whole coop game. An old request (a load that failed, a crash) is ignored after 3 minutes.
void CoopBoot_Check()
{
	DeleteAttribute(&InterfaceStates, "CoopActive");		// s49b: a save made in a coop game has it: no server runs after a load
	object oCoopBoot;
	Net_LoadFile(false, &oCoopBoot, "Coop.nsv");
	if (!CheckAttribute(&oCoopBoot, "Pending")) { return; }
	if (sti(oCoopBoot.Pending) == 0) { return; }
	oCoopBoot.Pending = 0;
	int iCoopAge = Net_GetTickCount() - sti(oCoopBoot.Tick);
	// the config goes through InterfaceStates (main segment): this segment is unloaded right after OnLoad
	DeleteAttribute(&InterfaceStates, "CoopStart");
	InterfaceStates.CoopStart = "";
	aref arCoopStart;
	makearef(arCoopStart, InterfaceStates.CoopStart);
	CopyAttributes(arCoopStart, &oCoopBoot);
	oCoopBoot.ServerPassword = "";		// the passwords are not kept on the disk
	oCoopBoot.AdminPassword = "";
	Net_SaveFile(false, &oCoopBoot, "Coop.nsv");
	if (iCoopAge < 0 || iCoopAge > 180000) { Trace("COOP s49: an old coop request (" + iCoopAge + " ms) ignored"); return; }
	if (!LoadSegment("GPK\net\coop\CoopHost.c")) { Trace("COOP s49: net\coop\CoopHost.c does not compile"); return; }
	// a function of a segment that is not loaded yet is an undeclared identifier for the compiler: call it by an event
	SetEventHandler("CoopHost_StartEvent", "CoopHost_StartEvent", 0);
	Event("CoopHost_StartEvent");
	DelEventHandler("CoopHost_StartEvent", "CoopHost_StartEvent");
}

// COOP s49v: a save of a coop game loaded without the server (a single player game): the hero still wore the net skin, the
// officers of the players stood in the location as statues (actors, immortal, the net loadout) and came back there. The clean up
// is net\coop\CoopClean.c (it uses the functions of the coop scripts); here only the test, with functions of every save (a save
// of the game without the mod compiles this segment too)
void CoopBoot_Clean()
{
	ref rCbMain = GetMainCharacter();
	bool bCbLeft = false;
	if (CheckAttribute(rCbMain, "CoopOrig.model")) { bCbLeft = true; }
	if (CheckAttribute(rCbMain, "CoopGod")) { bCbLeft = true; }
	int iCbQ = GetPassengersQuantity(rCbMain);
	int iCbC = -1;
	for (int iCb=0; iCb<iCbQ; iCb++)
	{
		iCbC = GetPassenger(rCbMain, iCb);
		if (iCbC < 0) { continue; }
		if (CheckAttribute(&Characters[iCbC], "CoopNick")) { bCbLeft = true; }
	}
	if (!bCbLeft) { return; }
	if (!LoadSegment("GPK\net\coop\CoopClean.c")) { Trace("COOP s49v: net\coop\CoopClean.c does not compile"); return; }
	SetEventHandler("CoopClean_Event", "CoopClean_Event", 0);
	Event("CoopClean_Event");
	DelEventHandler("CoopClean_Event", "CoopClean_Event");
	UnloadSegment("GPK\net\coop\CoopClean.c");
}

string questTextFileName[3];
ref GetQuestTextFileName()
{
	questTextFileName[0] = "PROGRAM\QuestBook\QuestBook_Part1.txt";
	questTextFileName[1] = "PROGRAM\QuestBook\QuestBook_Part2.txt";
	questTextFileName[2] = "PROGRAM\QuestBook\QuestBook_New.txt"; // Warship. Это наш квестбук
	return &questTextFileName;
}

void InitBaseInterfaces_main()
{
	GameInterface.Scroll.current = 0;
	GameInterface.FourImage.current = 0;

	InterfaceStates.GameTime.sec = 0;
	InterfaceStates.GameTime.min = 0;
	InterfaceStates.GameTime.hour = 0;

	InterfaceStates.Buttons.New.enable = true;
	InterfaceStates.Buttons.Resume.enable = false;
	InterfaceStates.Buttons.Load.enable = false;
	InterfaceStates.Buttons.Save.enable = false;
	InterfaceStates.Buttons.Options.enable = true;
	InterfaceStates.Buttons.Credits.enable = true;
	InterfaceStates.Buttons.Quit.enable = true;
	InterfaceStates.Buttons.Controls.enable = true;


	InterfaceStates.BattleShow.FastCommand	= true;
	InterfaceStates.BattleShow.LogString	= true;
	InterfaceStates.BattleShow.Navigator	= true;
	InterfaceStates.BattleShow.Command		= true;
	InterfaceStates.BattleShow.Alarm		= true;
	

	InterfaceStates.doUnFreeze = true;
	InterfaceStates.Launched = false;

	InitInterfaceTables();

	if( LoadSegment("GPK\battle_interface\fast_reload_table.c") )
	{
		initFastReloadTable();
		UnloadSegment("GPK\battle_interface\fast_reload_table.c");
	}
}

void InitInterfaceTables()
{
	SetArraySize(&Interfaces,INTERFACE_QUANTITY+3);

	Interfaces[INTERFACE_CANNONS].SectionName = "GPK\interface\cannons.c";
	Interfaces[INTERFACE_CANNONS].IniFile = "RESOURCE\INI\INTERFACES\cannons.ini";
	Interfaces[INTERFACE_STORE].SectionName = "GPK\interface\store.c";
	Interfaces[INTERFACE_STORE].IniFile = "RESOURCE\INI\INTERFACES\store.ini";
	Interfaces[INTERFACE_SHIP_CHOOSE].SectionName = "GPK\interface\ship.c";
	Interfaces[INTERFACE_SHIP_CHOOSE].IniFile = "RESOURCE\INI\INTERFACES\ship.ini";
	Interfaces[INTERFACE_SHIPYARD].SectionName = "GPK\interface\shipyard.c";
	Interfaces[INTERFACE_SHIPYARD].IniFile = "RESOURCE\INI\INTERFACES\shipyard.ini";
	Interfaces[INTERFACE_CHARACTER].SectionName = "GPK\interface\character.c";
	Interfaces[INTERFACE_CHARACTER].IniFile = "RESOURCE\INI\INTERFACES\character.ini";
	Interfaces[INTERFACE_CHARACTER_ALL].SectionName = "GPK\interface\character_all.c";
	Interfaces[INTERFACE_CHARACTER_ALL].IniFile = "RESOURCE\INI\INTERFACES\LSCchar_all.ini";
	Interfaces[INTERFACE_MAINMENU].SectionName = "GPK\interface\mainmenu.c";
	Interfaces[INTERFACE_MAINMENU].IniFile = "RESOURCE\INI\INTERFACES\mainmenu.ini";
	Interfaces[INTERFACE_SAILSGERALD].SectionName = "GPK\interface\SailsGerald.c";
	Interfaces[INTERFACE_SAILSGERALD].IniFile = "RESOURCE\INI\INTERFACES\SailsGerald.ini";
	Interfaces[INTERFACE_HIRECREW].SectionName = "GPK\interface\hirecrew.c";
	Interfaces[INTERFACE_HIRECREW].IniFile = "RESOURCE\INI\INTERFACES\hirecrew.ini";
	//Interfaces[INTERFACE_PASSENGERS].SectionName = "GPK\interface\passengers.c";
	//Interfaces[INTERFACE_PASSENGERS].IniFile = "RESOURCE\INI\INTERFACES\passengers.ini";
	Interfaces[INTERFACE_CHARACTER_SELECT].SectionName = "GPK\interface\selectCharacter.c";
	Interfaces[INTERFACE_CHARACTER_SELECT].IniFile = "RESOURCE\INI\INTERFACES\selectCharacter.ini";
	//Interfaces[INTERFACE_NATION_SELECT].SectionName = "GPK\interface\selectNation.c";
	//Interfaces[INTERFACE_NATION_SELECT].IniFile = "RESOURCE\INI\INTERFACES\selectNation.ini";
	Interfaces[INTERFACE_QUESTBOOK].SectionName = "GPK\interface\questbook.c";
	Interfaces[INTERFACE_QUESTBOOK].IniFile = "RESOURCE\INI\INTERFACES\questbook.ini";
	Interfaces[INTERFACE_TRADEBOOK].SectionName = "GPK\interface\tradebook.c";
	Interfaces[INTERFACE_TRADEBOOK].IniFile = "RESOURCE\INI\INTERFACES\tradebook.ini";
	Interfaces[INTERFACE_NATIONRELATION].SectionName = "GPK\interface\NationRelation.c";
	Interfaces[INTERFACE_NATIONRELATION].IniFile = "RESOURCE\INI\INTERFACES\NationRelation.ini";
	Interfaces[INTERFACE_SAVELOAD].SectionName = "GPK\interface\save_load.c";
	Interfaces[INTERFACE_SAVELOAD].IniFile = "RESOURCE\INI\INTERFACES\save_load.ini";
	Interfaces[INTERFACE_ITEMS].SectionName = "GPK\interface\items.c";
	Interfaces[INTERFACE_ITEMS].IniFile = "RESOURCE\INI\INTERFACES\items.ini";
	Interfaces[INTERFACE_FORTCAPTURE].SectionName = "GPK\interface\fortcapture.c";
	Interfaces[INTERFACE_FORTCAPTURE].IniFile = "RESOURCE\INI\INTERFACES\fortcapture.ini";
	Interfaces[INTERFACE_ITEMSBOX].SectionName = "GPK\interface\itemsbox.c";
	Interfaces[INTERFACE_ITEMSBOX].IniFile = "RESOURCE\INI\INTERFACES\itemsbox.ini";

	Interfaces[INTERFACE_OPTIONSCREEN].SectionName = "GPK\interface\option_screen.c";
	Interfaces[INTERFACE_OPTIONSCREEN].IniFile = "RESOURCE\INI\INTERFACES\option_screen.ini";

	Interfaces[INTERFACE_ITEMSTRADE].SectionName = "GPK\interface\itemstrade.c";
	Interfaces[INTERFACE_ITEMSTRADE].IniFile = "RESOURCE\INI\INTERFACES\itemstrade.ini";
	// boal -->
	Interfaces[INTERFACE_FOR_TEST].SectionName = "GPK\interface\for_test.c";
	Interfaces[INTERFACE_FOR_TEST].IniFile     = "RESOURCE\INI\INTERFACES\for_test.ini";
	
	Interfaces[INTERFACE_NATION_LEGEND].SectionName = "GPK\interface\NationLegend.c";
    Interfaces[INTERFACE_NATION_LEGEND].IniFile = "RESOURCE\INI\INTERFACES\NationLegend.ini";
    
    Interfaces[INTERFACE_COLONY_CAPTURE].SectionName = "GPK\interface\ColonyCapture.c";
    Interfaces[INTERFACE_COLONY_CAPTURE].IniFile = "RESOURCE\INI\INTERFACES\ColonyCapture.ini";
	// boal <--
	Interfaces[INTERFACE_SALARY].SectionName = "GPK\interface\salary.c";
	Interfaces[INTERFACE_SALARY].IniFile = "RESOURCE\INI\INTERFACES\salary.ini";

	Interfaces[INTERFACE_NET_FINDGAME].SectionName = "GPK\net\interfaces\FindGame.c";
	Interfaces[INTERFACE_NET_FINDGAME].IniFile = "RESOURCE\INI\INTERFACES\Net\FindGame.ini";

	Interfaces[INTERFACE_NET_CREATEGAME].SectionName = "GPK\net\interfaces\CreateGame.c";
	Interfaces[INTERFACE_NET_CREATEGAME].IniFile = "RESOURCE\INI\INTERFACES\Net\CreateGame.ini";

	Interfaces[INTERFACE_NET_BUY].SectionName = "GPK\net\interfaces\Buy.c";
	Interfaces[INTERFACE_NET_BUY].IniFile = "RESOURCE\INI\INTERFACES\Net\Buy.ini";

	Interfaces[INTERFACE_NET_CHAT].SectionName = "GPK\net\interfaces\Chat.c";
	Interfaces[INTERFACE_NET_CHAT].IniFile = "RESOURCE\INI\INTERFACES\Net\Chat.ini";

	Interfaces[INTERFACE_NET_GAMESTATE].SectionName = "GPK\net\interfaces\GameState.c";
	Interfaces[INTERFACE_NET_GAMESTATE].IniFile = "RESOURCE\INI\INTERFACES\Net\GameState.ini";

	Interfaces[INTERFACE_NET_TOPLIST].SectionName = "GPK\net\interfaces\TopList.c";
	Interfaces[INTERFACE_NET_TOPLIST].IniFile = "RESOURCE\INI\INTERFACES\Net\TopList.ini";

	Interfaces[INTERFACE_NET_CHATSTRING].SectionName = "GPK\net\interfaces\ChatString.c";
	Interfaces[INTERFACE_NET_CHATSTRING].IniFile = "RESOURCE\INI\INTERFACES\Net\ChatString.ini";

	Interfaces[INTERFACE_NET_PLAYERSETTINGS].SectionName = "GPK\net\interfaces\PlayerSettings.c";
	Interfaces[INTERFACE_NET_PLAYERSETTINGS].IniFile = "RESOURCE\INI\INTERFACES\Net\PlayerSettings.ini";

	Interfaces[INTERFACE_NET_ENDGAME].SectionName = "GPK\net\interfaces\EndGame.c";
	Interfaces[INTERFACE_NET_ENDGAME].IniFile = "RESOURCE\INI\INTERFACES\Net\EndGame.ini";

	Interfaces[INTERFACE_NET_NETMENU].SectionName = "GPK\net\interfaces\NetMenu.c";
	Interfaces[INTERFACE_NET_NETMENU].IniFile = "RESOURCE\INI\INTERFACES\Net\NetMenu.ini";

	Interfaces[INTERFACE_PAPER_MAP].SectionName = "GPK\interface\PaperMap.c";
	Interfaces[INTERFACE_PAPER_MAP].IniFile = "RESOURCE\INI\INTERFACES\PaperMap.ini";

	//Interfaces[INTERFACE_RANSACK_MAIN].SectionName = "GPK\interface\ransack_main.c";
	//Interfaces[INTERFACE_RANSACK_MAIN].IniFile = "RESOURCE\INI\INTERFACES\ransack_main.ini";
	Interfaces[INTERFACE_RANSACK_MAIN].SectionName = "GPK\interface\transfer_main.c";
	Interfaces[INTERFACE_RANSACK_MAIN].IniFile = "RESOURCE\INI\INTERFACES\transfer_main.ini"; // теперь это одна форма, но разные вызовы, тк проверка на море и абордаж нужна
	
	Interfaces[INTERFACE_TRANSFER_MAIN].SectionName = "GPK\interface\transfer_main.c";
	Interfaces[INTERFACE_TRANSFER_MAIN].IniFile = "RESOURCE\INI\INTERFACES\transfer_main.ini";

	Interfaces[INTERFACE_MAP].SectionName = "GPK\interface\map.c";
	Interfaces[INTERFACE_MAP].IniFile = "RESOURCE\INI\INTERFACES\map.ini";
	Interfaces[INTERFACE_COLONY_INFO].SectionName = "GPK\interface\ColonyInfo.c";
	Interfaces[INTERFACE_COLONY_INFO].IniFile = "RESOURCE\INI\INTERFACES\ColonyInfo.ini";

	Interfaces[INTERFACE_GAMEMENU].SectionName = "GPK\interface\game_menu.c";
	Interfaces[INTERFACE_GAMEMENU].IniFile = "RESOURCE\INI\INTERFACES\game_menu.ini";
	Interfaces[INTERFACE_GAMEMENU].ENG_IniFile = "RESOURCE\INI\INTERFACES\game_menu_eng.ini";

	Interfaces[INTERFACE_DISEASE_ALERT].SectionName = "GPK\interface\disease_alert.c";
	Interfaces[INTERFACE_DISEASE_ALERT].IniFile = "RESOURCE\INI\INTERFACES\disease_alert.ini";

	Interfaces[INTERFACE_QUICK_SAVE].SectionName = "GPK\interface\quick_save.c";
	Interfaces[INTERFACE_QUICK_SAVE].IniFile = "RESOURCE\INI\INTERFACES\quick_save.ini";
	// boal -->
	Interfaces[INTERFACE_DEBUGER].SectionName = "GPK\interface\debuger.c";
	Interfaces[INTERFACE_DEBUGER].IniFile     = "RESOURCE\INI\INTERFACES\debuger.ini";
	
	Interfaces[INTERFACE_BOAL_BETA].SectionName = "GPK\interface\boal_beta.c";
	Interfaces[INTERFACE_BOAL_BETA].IniFile = "RESOURCE\INI\INTERFACES\boal_beta.ini";
	
	Interfaces[INTERFACE_CARDSGAME].SectionName = "GPK\interface\boal_cards.c";
	Interfaces[INTERFACE_CARDSGAME].IniFile = "RESOURCE\INI\INTERFACES\boal_cards.ini";
	
	Interfaces[INTERFACE_DICE_GAME].SectionName = "GPK\interface\boal_dice.c";
	Interfaces[INTERFACE_DICE_GAME].IniFile = "RESOURCE\INI\INTERFACES\boal_dice.ini";
	
	Interfaces[INTERFACE_FRAMEFORM].SectionName = "GPK\interface\boal_frame.c";
	Interfaces[INTERFACE_FRAMEFORM].IniFile     = "RESOURCE\INI\INTERFACES\boal_frame.ini";
	
	Interfaces[INTERFACE_PS_HERO].SectionName = "GPK\interface\PsHero.c";
	Interfaces[INTERFACE_PS_HERO].IniFile = "RESOURCE\INI\INTERFACES\PsHero.ini";
	
	Interfaces[INTERFACE_LEAVE_BATTLE].SectionName = "GPK\interface\LeaveBattle.c";
	Interfaces[INTERFACE_LEAVE_BATTLE].IniFile = "RESOURCE\INI\INTERFACES\LeaveBattle.ini";
	
	Interfaces[INTERFACE_ABOUT].SectionName = "GPK\interface\about.c";
	Interfaces[INTERFACE_ABOUT].IniFile = "RESOURCE\INI\INTERFACES\about.ini";
	// boal <--
	
	// Warship -->
	// Интерфейс отличной карты
	Interfaces[INTERFACE_BEST_MAP].SectionName = "GPK\interface\MapBest.c";
	Interfaces[INTERFACE_BEST_MAP].IniFile = "RESOURCE\INI\INTERFACES\MapBest.ini";
	
	// Интерфейс отдыха в таверне
	Interfaces[INTERFACE_TAVERN_WAIT].SectionName = "GPK\interface\TavernWait.c";
	Interfaces[INTERFACE_TAVERN_WAIT].IniFile = "RESOURCE\INI\INTERFACES\TavernWait.ini";
	
	// Интерфейс закупки товара казначеем
	Interfaces[INTERFACE_GOODS_TRANSFER].SectionName = "GPK\interface\GoodsTransfer.c";
	Interfaces[INTERFACE_GOODS_TRANSFER].IniFile = "RESOURCE\INI\INTERFACES\GoodsTransfer.ini";
	// Warship <--
	
	// ugeen --> 
	// Интерфейс атласа карт
	Interfaces[INTERFACE_MAPVIEW].SectionName = "GPK\interface\mapview.c";
	Interfaces[INTERFACE_MAPVIEW].IniFile = "RESOURCE\INI\INTERFACES\mapview.ini";	
	
	Interfaces[INTERFACE_STORAGE].SectionName = "GPK\interface\storage.c";
	Interfaces[INTERFACE_STORAGE].IniFile = "RESOURCE\INI\INTERFACES\storage.ini";
	// ugeen <--
}
// COOP s64: the format of the save of the mod (pchar.MPSave.Ver). This file is compiled from the disk at every load (and new
// game), so a save of any age - an old one of the mod, one of the single player moved by SaveTransfer.bat - is brought up to
// the format of now here, one step after another; the stamp then goes into the next save. Format 1: the first one (nothing to
// convert yet). A new format: MPSAVE_FORMAT + 1 and a step SaveVer_To<N> below
#define MPSAVE_FORMAT		1

void SaveVer_Check()
{
	ref rSv = GetMainCharacter();
	int iSvOld = 0;
	if (CheckAttribute(rSv, "MPSave.Ver")) { iSvOld = sti(rSv.MPSave.Ver); }
	if (iSvOld >= MPSAVE_FORMAT) { return; }
	if (iSvOld < 1) { SaveVer_To1(rSv); }
	rSv.MPSave.Ver = MPSAVE_FORMAT;
	rSv.MPSave.Mod = "GPK_MP";
	Trace("COOP s64: the save format " + iSvOld + " -> " + MPSAVE_FORMAT);
}

// 0 -> 1: a save of the single player or of the mod before s64. Where it came from stays for the later steps
void SaveVer_To1(ref rSv)
{
	string sSvFrom = "sp";
	if (CheckAttribute(rSv, "version_number")) { sSvFrom = "sp" + rSv.version_number; }
	if (CheckAttribute(&InterfaceStates, "CoopActive")) { sSvFrom = "mp"; }
	rSv.MPSave.From = sSvFrom;
}
