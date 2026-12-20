
void InitInterface_gm(string iniName)
{
	GameInterface.title = "titleGameMenu";

	// COOP s49f: Кооп: Офицеры - the Esc menu of the host does not stop the game (the officers play on)
	bool bGmNoPause = false;
	if (CheckAttribute(&InterfaceStates, "CoopActive")) { bGmNoPause = true; }
	if (!bGmNoPause)
	{
		SetTimeScale(0.0);
		locCameraSleep(true);
	}

	EngineLayersOffOn(true);

	SendMessage(&GameInterface,"ls",MSG_INTERFACE_INIT,iniName);
	// COOP s49b: Кооп: Офицеры - "Использовать мультиплеерный скин" (net\coop\CoopHost.c does the change)
	bool bGmCoop = false;
	if (CheckAttribute(&InterfaceStates, "CoopActive")) { bGmCoop = true; }
	SetNodeUsing("CB_COOPSKIN", bGmCoop);
	int iGmCoopSkin = 0;
	if (CheckAttribute(pchar, "CoopMPSkin")) { iGmCoopSkin = sti(pchar.CoopMPSkin); }
	SendMessage(&GameInterface, "lslll", MSG_INTERFACE_MSG_TO_NODE, "CB_COOPSKIN", 2, 1, iGmCoopSkin);
	// COOP s49g: "Урон от своих": the blows between the host and the officers (net\coop\CoopHost.c)
	SetNodeUsing("CB_COOPFF", bGmCoop);
	int iGmCoopFF = 0;
	if (CheckAttribute(pchar, "CoopFF")) { iGmCoopFF = sti(pchar.CoopFF); }
	SendMessage(&GameInterface, "lslll", MSG_INTERFACE_MSG_TO_NODE, "CB_COOPFF", 2, 1, iGmCoopFF);
	// COOP s49s: "Игроки инициируют бой (Осторожно: Баги)" (net\coop\CoopHost.c CoopHost_PlInit), off by default
	SetNodeUsing("CB_COOPINIT", bGmCoop);
	int iGmCoopInit = 0;
	if (CheckAttribute(pchar, "CoopInit")) { iGmCoopInit = sti(pchar.CoopInit); }
	SendMessage(&GameInterface, "lslll", MSG_INTERFACE_MSG_TO_NODE, "CB_COOPINIT", 2, 1, iGmCoopInit);
	SetEventHandler("CheckButtonChange","GM_CoopSkinChange",0);
	// COOP s49j: "Админ-меню" of the coop host
	SetNodeUsing("MB_COOPADMIN", bGmCoop);
	SetEventHandler("CoopAdmOpen","GM_CoopAdmOpen",0);
	SetEventHandler("CoopAdmBack","GM_CoopAdmBack",0);
	SetEventHandler("CoopAdmBring","GM_CoopAdmBring",0);
	SetEventHandler("CoopAdmBringAll","GM_CoopAdmBringAll",0);
	SetEventHandler("CoopAdmTpTo","GM_CoopAdmTpTo",0);
	SetEventHandler("CoopAdmHeal","GM_CoopAdmHeal",0);
	SetEventHandler("CoopAdmKill","GM_CoopAdmKill",0);
	SetEventHandler("CoopAdmMute","GM_CoopAdmMute",0);
	SetEventHandler("CoopAdmGod","GM_CoopAdmGod",0);
	SetEventHandler("CoopAdmKick","GM_CoopAdmKick",0);
	SetEventHandler("CoopAdmNoclip","GM_CoopAdmNoclip",0);		// COOP s49n
	SetEventHandler("CoopAdmFreecam","GM_CoopAdmFreecam",0);
	SetEventHandler("CoopAdmMake","GM_CoopAdmMake",0);
	SetEventHandler("CoopAdmWthrDec","GM_CoopAdmWthrDec",0);
	SetEventHandler("CoopAdmWthrInc","GM_CoopAdmWthrInc",0);
	SetEventHandler("CoopAdmTimeDec","GM_CoopAdmTimeDec",0);
	SetEventHandler("CoopAdmTimeInc","GM_CoopAdmTimeInc",0);
	SetEventHandler("CoopAdmWindDec","GM_CoopAdmWindDec",0);
	SetEventHandler("CoopAdmWindInc","GM_CoopAdmWindInc",0);
	SetEventHandler("CoopAdmWspdDec","GM_CoopAdmWspdDec",0);
	SetEventHandler("CoopAdmWspdInc","GM_CoopAdmWspdInc",0);
	SetEventHandler("CoopAdmBotAdd","GM_CoopAdmBotAdd",0);		// COOP s64
	SetEventHandler("CoopBotDo","GM_CBotDo",0);		// COOP s66: the window of the bots
	SetEventHandler("CoopBotBack","GM_CBotBack",0);
	SetEventHandler("CoopBot1Dec","GM_CBot1Dec",0);
	SetEventHandler("CoopBot1Inc","GM_CBot1Inc",0);
	SetEventHandler("CoopBot2Dec","GM_CBot2Dec",0);
	SetEventHandler("CoopBot2Inc","GM_CBot2Inc",0);
	SetEventHandler("CoopBot3Dec","GM_CBot3Dec",0);
	SetEventHandler("CoopBot3Inc","GM_CBot3Inc",0);
	SetEventHandler("CoopBot4Dec","GM_CBot4Dec",0);
	SetEventHandler("CoopBot4Inc","GM_CBot4Inc",0);
	SetEventHandler("CoopBot5Dec","GM_CBot5Dec",0);
	SetEventHandler("CoopBot5Inc","GM_CBot5Inc",0);
	SetEventHandler("CoopAdmBotRel","GM_CoopAdmBotRel",0);
	SetEventHandler("CoopAdmBots","GM_CoopAdmBots",0);

	SetEventHandler("InterfaceBreak","ProcessCancelExit",0);
	SetEventHandler("exitCancel","ProcessCancelExit",0);
	SetEventHandler("ievnt_command","ProcessCommandExecute",0);
	SetEventHandler("frame","IProcessFrame",0);

	SetEventHandler("NewClick","NewClick",0);
	SetEventHandler("LoadClick","LoadClick",0);
	SetEventHandler("SaveClick","SaveClick",0);
	SetEventHandler("ResumeClick","ResumeClick",0);
	SetEventHandler("OptionsClick","OptionsClick",0);
	SetEventHandler("QuitClick","QuitClick",0);
	SetEventHandler("QuitProcess","QuitProcess",0);

	SetEventHandler("ConfirmExitClick","ConfirmExitClick",0);
	SetEventHandler("ConfirmExitCancel","ConfirmExitCancel",0);

	InterfaceStates.showGameMenuOnExit = true;

	//EI_CreateFrame("MENU_BORDERS",257,117,542,438);

	if(CheckAttribute(&InterfaceStates,"Buttons.Resume.enable") && sti(InterfaceStates.Buttons.Resume.enable) == true)
	{
		SetSelectable("MB_RESUME", true);
	} else {

		SetSelectable("MB_RESUME", false);
	}

	if (QuickSaveGameEnabledHardcore()) // boal 09.07.06
	{
		SetSelectable("MB_SAVE", true);
	} 
	else 
	{
		SetSelectable("MB_SAVE", false);
	}

	if (!CheckSaveGameEnabled())
	{
		SetSelectable("MB_SAVE", false);
	}

	SetFormatedText("VERSION_TEXT", VERSION_NUMBER1 + GetVerNum());

	string sText = "";
	//if(LanguageGetLanguage() == "Russian")
	//{
		sText = "BlackMark Studio, Seaward.Ru, Akella ";
		//sText = sText + "";//"\n";
		sText = sText + "- 2010";
		SetFormatedText("COPYRIGHTS_TEXT", sText);
	/*}
	else
	{
		sText = "Playlogic 2007";
		sText = sText + "\n";
		sText = sText + "Akella 2007";
		SetFormatedText("COPYRIGHTS_TEXT", sText);
	}  */

	SetNewPicture("LOGO", "Interfaces\SL_logo.tga");

	if(LAi_IsBoardingProcess())	SetSelectable("MB_RESUME",false);

	//XI_RegistryExitKey("IExit_Escape");
	//XI_RegistryExitKey("IExit_F1");
}


void IProcessFrame()
{
}

void ProcessCancelExit()
{
	if(CheckAttribute(&InterfaceStates,"Buttons.Resume.enable") && sti(InterfaceStates.Buttons.Resume.enable) == true)
	IDoExit(RC_INTERFACE_DO_RESUME_GAME, true);
}

void IDoExit(int exitCode, bool bClear)
{
	DelEventHandler("InterfaceBreak","ProcessCancelExit");
	DelEventHandler("exitCancel","ProcessCancelExit");
	DelEventHandler("ievnt_command","ProcessCommandExecute");
	DelEventHandler("frame","IProcessFrame");

	DelEventHandler("NewClick","NewClick");
	DelEventHandler("LoadClick","LoadClick");
	DelEventHandler("SaveClick","SaveClick");
	DelEventHandler("ResumeClick","ResumeClick");
	DelEventHandler("OptionsClick","OptionsClick");
	DelEventHandler("QuitClick","QuitClick");
    DelEventHandler("QuitProcess","QuitProcess");
    
	DelEventHandler("ConfirmExitClick","ConfirmExitClick");
	DelEventHandler("ConfirmExitCancel","ConfirmExitCancel");
	DelEventHandler("CheckButtonChange","GM_CoopSkinChange");		// COOP s49b
	DelEventHandler("CoopAdmOpen","GM_CoopAdmOpen");
	DelEventHandler("CoopAdmBack","GM_CoopAdmBack");
	DelEventHandler("CoopAdmBring","GM_CoopAdmBring");
	DelEventHandler("CoopAdmBringAll","GM_CoopAdmBringAll");
	DelEventHandler("CoopAdmTpTo","GM_CoopAdmTpTo");
	DelEventHandler("CoopAdmHeal","GM_CoopAdmHeal");
	DelEventHandler("CoopAdmKill","GM_CoopAdmKill");
	DelEventHandler("CoopAdmMute","GM_CoopAdmMute");
	DelEventHandler("CoopAdmGod","GM_CoopAdmGod");
	DelEventHandler("CoopAdmKick","GM_CoopAdmKick");
	DelEventHandler("CoopAdmNoclip","GM_CoopAdmNoclip");		// COOP s49n
	DelEventHandler("CoopAdmFreecam","GM_CoopAdmFreecam");
	DelEventHandler("CoopAdmMake","GM_CoopAdmMake");
	DelEventHandler("CoopAdmWthrDec","GM_CoopAdmWthrDec");
	DelEventHandler("CoopAdmWthrInc","GM_CoopAdmWthrInc");
	DelEventHandler("CoopAdmTimeDec","GM_CoopAdmTimeDec");
	DelEventHandler("CoopAdmTimeInc","GM_CoopAdmTimeInc");
	DelEventHandler("CoopAdmWindDec","GM_CoopAdmWindDec");
	DelEventHandler("CoopAdmWindInc","GM_CoopAdmWindInc");
	DelEventHandler("CoopAdmWspdDec","GM_CoopAdmWspdDec");
	DelEventHandler("CoopAdmWspdInc","GM_CoopAdmWspdInc");
	DelEventHandler("CoopAdmBotAdd","GM_CoopAdmBotAdd");		// COOP s64
	DelEventHandler("CoopBotDo","GM_CBotDo");		// COOP s66
	DelEventHandler("CoopBotBack","GM_CBotBack");
	DelEventHandler("CoopBot1Dec","GM_CBot1Dec");
	DelEventHandler("CoopBot1Inc","GM_CBot1Inc");
	DelEventHandler("CoopBot2Dec","GM_CBot2Dec");
	DelEventHandler("CoopBot2Inc","GM_CBot2Inc");
	DelEventHandler("CoopBot3Dec","GM_CBot3Dec");
	DelEventHandler("CoopBot3Inc","GM_CBot3Inc");
	DelEventHandler("CoopBot4Dec","GM_CBot4Dec");
	DelEventHandler("CoopBot4Inc","GM_CBot4Inc");
	DelEventHandler("CoopBot5Dec","GM_CBot5Dec");
	DelEventHandler("CoopBot5Inc","GM_CBot5Inc");
	DelEventHandler("CoopAdmBotRel","GM_CoopAdmBotRel");
	DelEventHandler("CoopAdmBots","GM_CoopAdmBots");

	SetTimeScale(1.0);
	TimeScaleCounter = 0;
	DelPerkFromActiveList("TimeSpeed");
	locCameraSleep(false);
	DeleteAttribute(pchar, "pause");

	interfaceResultCommand = exitCode;

	if( interfaceResultCommand == RC_INTERFACE_DO_RESUME_GAME ) {
		DeleteEntitiesByType("scrshoter");
	}
	EndCancelInterface(bClear);
}

void ProcessCommandExecute()
{
	string comName = GetEventData();
	string nodName = GetEventData();

	switch(nodName)
	{
		case "MB_NEW":

			if (comName == "click" || comName == "activate"){

				if(CheckAttribute(&InterfaceStates,"Buttons.Resume.enable") && sti(InterfaceStates.Buttons.Resume.enable) == true)
				{
					ShowConfirmWindow(true);
				} else {

					NewClick();
				}
			}

			break;

		case "CONFIRM_WINDOW_MB_YES":

			if (comName == "click" || comName == "activate"){

				//ShowConfirmWindow(false);
				NewClick();
			}

			if (comName == "deactivate"){

				ShowConfirmWindow(false);
			}

			break;

		case "CONFIRM_WINDOW_MB_NO":

			if (comName == "click" || comName == "activate"){
				ShowConfirmWindow(false);
			}

			if (comName == "deactivate"){

				ShowConfirmWindow(false);
			}

			break;
	}

}

// COOP s49b: the switch of the net skin of the host (Кооп: Офицеры)
void GM_CoopSkinChange()
{
	string sNode = GetEventData();
	int iBtn = GetEventData();
	int bChecked = GetEventData();
	if (sNode == "CB_COOPFF")		// COOP s49g
	{
		pchar.CoopFF = bChecked;
		Event("CoopHost_FFEvent");
		return;
	}
	if (sNode == "CB_COOPINIT")		// COOP s49s
	{
		pchar.CoopInit = bChecked;
		Event("CoopHost_InitEvent");
		return;
	}
	if (sNode != "CB_COOPSKIN") { return; }
	pchar.CoopMPSkin = bChecked;
	Event("CoopHost_SkinEvent");
}

void NewClick()
{
	InterfaceStates.showGameMenuOnExit = false;
	IDoExit( RC_INTERFACE_DO_NEW_GAME, true);
}

void LoadClick()
{
	IDoExit( RC_INTERFACE_DO_LOAD_GAME, true);
}

void SaveClick()
{
	IDoExit( RC_INTERFACE_DO_SAVE_GAME, true);
}

void ResumeClick()
{
	IDoExit(RC_INTERFACE_DO_RESUME_GAME, true);
}


void OptionsClick()
{
	IDoExit(RC_INTERFACE_DO_OPTIONS, true);
}

void QuitClick()
{
	XI_WindowDisable("MAIN_WINDOW",true);
	XI_WindowDisable("CONFIRM_EXIT_WINDOW",false);
	XI_WindowShow("CONFIRM_EXIT_WINDOW", true);
	SetCurrentNode("CONFIRM_EXIT_NO");
}

void ConfirmExitClick()
{
	// COOP s49p: the host of a coop game goes to the main menu (net\coop\CoopHost.c CoopHost_ToMenuEvent), not out of the game
	if (CheckAttribute(&InterfaceStates, "CoopActive"))
	{
		PostEvent("CoopHost_ToMenuEvent", 100);
		IDoExit(RC_INTERFACE_DO_RESUME_GAME, true);
		return;
	}
    PauseParticles(true); //fix вылета у форта
	EngineLayersOffOn(false);
	QuitProcess();
	//IDoExit(-1, false); // fix
	//ExitProgram();
}

void ConfirmExitCancel()
{
    XI_WindowDisable("CONFIRM_EXIT_WINDOW",true);
	XI_WindowShow("CONFIRM_EXIT_WINDOW",false);
	XI_WindowDisable("MAIN_WINDOW",false);
	SetCurrentNode("MB_EXITGAME");
}

void ShowConfirmWindow(bool show)
{
	if (show){

		SetCurrentNode("CONFIRM_WINDOW_MB_NO");

		XI_WindowDisable("MAIN_WINDOW", true);
		XI_WindowDisable("CONFIRM_WINDOW", false);
		XI_WindowShow("CONFIRM_WINDOW", true);
		EI_CreateFrame("CONFIRM_WINDOW_BORDER", XI_WX + 190,190, XI_WX + 610,360);

	} else {

		XI_WindowDisable("CONFIRM_WINDOW", true);
		XI_WindowShow("CONFIRM_WINDOW", false);
		XI_WindowDisable("MAIN_WINDOW", false);

		if(GetSelectable("MB_RESUME")) 
			SetCurrentNode("MB_RESUME"); 
		else
			SetCurrentNode("MB_NEW");
	}
}

void QuitProcess()
{
    // вылетам у форта НЕТ -->
    if (bSeaActive && !bAbordageStarted)
    {
		SendMessage(&AIBalls, "l", MSG_MODEL_RELEASE);
	}
	// вылетам у форта НЕТ <--
	IDoExit(-1, false);
	ExitProgram();
}


// COOP s49j: "Админ-меню" of the coop host: the officers (net\coop\CoopHostLand.c CoopHost_AdmFill / CoopHost_AdmCmd, the
// data go through InterfaceStates.CoopAdm; no net function here: a vanilla save has none)
void GM_CoopAdmOpen()
{
	if (!CheckAttribute(&InterfaceStates, "CoopActive")) { return; }
	XI_WindowDisable("MAIN_WINDOW", true);
	XI_WindowShow("COOPADM_WINDOW", true);
	XI_WindowDisable("COOPADM_WINDOW", false);
	GameInterface.TABLE_COOPADM.select = 1;
	InterfaceStates.CoopAdm.msg = "";
	GM_CoopAdmFill();
	SetCurrentNode("TABLE_COOPADM");
}

void GM_CoopAdmBack()
{
	XI_WindowDisable("COOPADM_WINDOW", true);
	XI_WindowShow("COOPADM_WINDOW", false);
	XI_WindowDisable("MAIN_WINDOW", false);
	SetCurrentNode("MB_COOPADMIN");
}

void GM_CoopAdmFill()
{
	int iSel = 1;
	if (CheckAttribute(&GameInterface, "TABLE_COOPADM.select")) { iSel = sti(GameInterface.TABLE_COOPADM.select); }
	Event("CoopHost_AdmFill");
	DeleteAttribute(&GameInterface, "TABLE_COOPADM");
	GameInterface.TABLE_COOPADM.hr.td1.str = "Игрок";
	GameInterface.TABLE_COOPADM.hr.td2.str = "Где";
	GameInterface.TABLE_COOPADM.hr.td3.str = "Здоровье";
	GameInterface.TABLE_COOPADM.hr.td4.str = "Чат";
	GameInterface.TABLE_COOPADM.hr.td5.str = "Бессм.";
	int n = 0;
	if (CheckAttribute(&InterfaceStates, "CoopAdm.n")) { n = sti(InterfaceStates.CoopAdm.n); }
	for (int i=0; i<n; i++)
	{
		string sP = "p" + i;
		string sRow = "tr" + (i + 1);
		GameInterface.TABLE_COOPADM.(sRow).id = InterfaceStates.CoopAdm.p.(sP).id;
		GameInterface.TABLE_COOPADM.(sRow).td1.str = InterfaceStates.CoopAdm.p.(sP).nick;
		GameInterface.TABLE_COOPADM.(sRow).td2.str = InterfaceStates.CoopAdm.p.(sP).where;
		GameInterface.TABLE_COOPADM.(sRow).td3.str = InterfaceStates.CoopAdm.p.(sP).hp;
		GameInterface.TABLE_COOPADM.(sRow).td4.str = InterfaceStates.CoopAdm.p.(sP).mute;
		GameInterface.TABLE_COOPADM.(sRow).td5.str = InterfaceStates.CoopAdm.p.(sP).god;
	}
	if (iSel < 1) { iSel = 1; }
	if (n > 0) { if (iSel > n) { iSel = n; } }
	GameInterface.TABLE_COOPADM.select = iSel;
	SendMessage(&GameInterface, "lsl", MSG_INTERFACE_MSG_TO_NODE, "TABLE_COOPADM", 0);
	string sInfo = "";
	if (n <= 1) { sInfo = "В игре нет офицеров"; }
	if (CheckAttribute(&InterfaceStates, "CoopAdm.msg")) { if (InterfaceStates.CoopAdm.msg != "") { sInfo = InterfaceStates.CoopAdm.msg; } }
	SetFormatedText("COOPADM_INFO", sInfo);
	string sEnv = "";		// COOP s49n: the weather, the time, the wind
	if (CheckAttribute(&InterfaceStates, "CoopAdm.env")) { sEnv = InterfaceStates.CoopAdm.env; }
	SetFormatedText("COOPADM_ENV", sEnv);
}

void GM_CoopAdmDo(string sCmd)
{
	int wID = -1;
	if (CheckAttribute(&GameInterface, "TABLE_COOPADM.select"))
	{
		string sRow = "tr" + sti(GameInterface.TABLE_COOPADM.select);
		if (CheckAttribute(&GameInterface, "TABLE_COOPADM." + sRow + ".id")) { wID = sti(GameInterface.TABLE_COOPADM.(sRow).id); }
	}
	InterfaceStates.CoopAdm.cmd = sCmd;
	InterfaceStates.CoopAdm.id = wID;
	Event("CoopHost_AdmCmd");
	GM_CoopAdmFill();
}

void GM_CoopAdmBring() { GM_CoopAdmDo("bring"); }
void GM_CoopAdmBringAll() { GM_CoopAdmDo("bringall"); }
void GM_CoopAdmTpTo() { GM_CoopAdmDo("tpto"); }
void GM_CoopAdmHeal() { GM_CoopAdmDo("heal"); }
void GM_CoopAdmKill() { GM_CoopAdmDo("kill"); }
void GM_CoopAdmMute() { GM_CoopAdmDo("mute"); }
void GM_CoopAdmGod() { GM_CoopAdmDo("god"); }
void GM_CoopAdmKick() { GM_CoopAdmDo("kick"); }
void GM_CoopAdmNoclip() { GM_CoopAdmDo("noclip"); }		// COOP s49n
void GM_CoopAdmFreecam() { GM_CoopAdmDo("freecam"); }
void GM_CoopAdmMake() { GM_CoopAdmDo("admin"); }
void GM_CoopAdmWthrDec() { GM_CoopAdmDo("wthr-"); }
void GM_CoopAdmWthrInc() { GM_CoopAdmDo("wthr+"); }
void GM_CoopAdmTimeDec() { GM_CoopAdmDo("time-"); }
void GM_CoopAdmTimeInc() { GM_CoopAdmDo("time+"); }
void GM_CoopAdmWindDec() { GM_CoopAdmDo("wind-"); }
void GM_CoopAdmWindInc() { GM_CoopAdmDo("wind+"); }
void GM_CoopAdmWspdDec() { GM_CoopAdmDo("wspd-"); }
void GM_CoopAdmWspdInc() { GM_CoopAdmDo("wspd+"); }
void GM_CoopAdmBotAdd() { GM_CBotOpen(); }		// COOP s64, s66: the window of the bots
void GM_CoopAdmBotRel() { GM_CoopAdmDo("botrel"); }
void GM_CoopAdmBots() { GM_CoopAdmDo("bots"); }

// COOP s66: "Бот +" of the coop host opens the window of the bots (as the bot window of the net admin): at sea the ship, the
// guns, the crew, the hull, the relation; on land the model, the blade, the pistol, the level, the relation. "Добавить" sends
// "botadd2" (net\coop\CoopHostSea.c CoopBot_HostCmd) with InterfaceStates.CoopBotW
string GM_CBotModel(int i)
{
	switch (i)
	{
		case 0: return "pirate_1"; break;
		case 1: return "pirate_2"; break;
		case 2: return "pirate_3"; break;
		case 3: return "pirate_4"; break;
		case 4: return "pirate_5"; break;
		case 5: return "pirate_6"; break;
		case 6: return "pirate_7"; break;
		case 7: return "pirate_8"; break;
		case 8: return "pirate_9"; break;
		case 9: return "pirate_10"; break;
		case 10: return "off_eng_1"; break;
		case 11: return "off_fra_1"; break;
		case 12: return "off_hol_1"; break;
		case 13: return "off_spa_1"; break;
		case 14: return "sold_eng_1"; break;
		case 15: return "sold_fra_1"; break;
		case 16: return "citiz_1"; break;
		case 17: return "capitan"; break;
		case 18: return "corsair1_2"; break;
	}
	return "";
}

int GM_CBotW(string sF, int iDef)
{
	string sA = "CoopBotW." + sF;
	if (!CheckAttribute(&InterfaceStates, sA)) { InterfaceStates.(sA) = iDef; }
	return sti(InterfaceStates.(sA));
}

void GM_CBotOpen()
{
	if (!CheckAttribute(&InterfaceStates, "CoopActive")) { return; }
	bool bSea = bSeaActive;
	if (bAbordageStarted || bCabinStarted || bDeckBoatStarted) { bSea = false; }
	InterfaceStates.CoopBotW.sea = bSea;
	int iLvl = 1;
	if (CheckAttribute(pchar, "rank")) { iLvl = sti(pchar.rank); }
	GM_CBotW("ship", -1);
	GM_CBotW("guns", 0);
	GM_CBotW("crew", 100);
	GM_CBotW("hull", 100);
	GM_CBotW("rel", 2);
	GM_CBotW("model", -1);		// s67: the face of the net skins (NetLand_FaceToModel), -1 random
	GM_CBotW("blade", -1);
	GM_CBotW("gun", -1);
	GM_CBotW("lvl", iLvl);
	XI_WindowDisable("COOPADM_WINDOW", true);
	XI_WindowShow("COOPBOT_WINDOW", true);
	XI_WindowDisable("COOPBOT_WINDOW", false);
	InterfaceStates.CoopAdm.msg = "";
	GM_CBotFill();
	SetCurrentNode("BTN_CBOT_ADD");
}

void GM_CBotBack()
{
	XI_WindowDisable("COOPBOT_WINDOW", true);
	XI_WindowShow("COOPBOT_WINDOW", false);
	XI_WindowDisable("COOPADM_WINDOW", false);
	GM_CoopAdmFill();
	SetCurrentNode("BTN_CADM_BOTADD");
}

string GM_CBotItemName(int i, string sNone)
{
	if (i < 0 || i >= ITEMS_QUANTITY) { return sNone; }
	if (!CheckAttribute(&Items[i], "name")) { return Items[i].id; }
	string sN = GetConvertStr(Items[i].name, "ItemsDescribe.txt");
	if (sN == "") { sN = Items[i].id; }
	return sN;
}

// the next / previous item of the group (-1 = none between the last and the first)
int GM_CBotItemStep(int iCur, string sGroup, int iDir)
{
	int i = iCur;
	for (int k=0; k<=ITEMS_QUANTITY; k++)
	{
		i = i + iDir;
		if (i >= ITEMS_QUANTITY) { i = -1; }
		if (i < -1) { i = ITEMS_QUANTITY - 1; }
		if (i == -1) { return -1; }
		if (!CheckAttribute(&Items[i], "groupID")) { continue; }
		if (Items[i].groupID != sGroup) { continue; }
		if (!CheckAttribute(&Items[i], "id")) { continue; }
		return i;
	}
	return -1;
}

void GM_CBotFill()
{
	bool bSea = sti(InterfaceStates.CoopBotW.sea);
	string s1, s2, s3, s4;
	int v;
	if (bSea)
	{
		SetFormatedText("COOPBOT_TITLE", "Добавить бота: море");
		v = GM_CBotW("ship", -1);
		s1 = "Корабль: как у хоста";
		if (v >= 0)
		{
			s1 = "Корабль: " + XI_ConvertString(ShipsTypes[v].name);
			if (CheckAttribute(&ShipsTypes[v], "Class")) { s1 = s1 + " (" + ShipsTypes[v].Class + " класс)"; }
		}
		v = GM_CBotW("guns", 0);
		s2 = "Орудия: обычные";
		if (v == 1) { s2 = "Орудия: кулеврины, наибольший калибр"; }
		if (v == 2) { s2 = "Орудия: пушки, наибольший калибр"; }
		s3 = "Команда: " + GM_CBotW("crew", 100) + "%";
		s4 = "Корпус: " + GM_CBotW("hull", 100) + "%";
	}
	else
	{
		SetFormatedText("COOPBOT_TITLE", "Добавить бота: суша");
		v = GM_CBotW("model", -1);
		s1 = "Скин: случайный пират";
		if (v >= 0) { s1 = "Скин: " + NetLand_FaceToModel(v); }
		s2 = "Клинок: " + GM_CBotItemName(GM_CBotW("blade", -1), "обычный");
		s3 = "Пистолет: " + GM_CBotItemName(GM_CBotW("gun", -1), "нет");
		s4 = "Уровень: " + GM_CBotW("lvl", 1);
	}
	string s5 = "Отношение: враг";
	v = GM_CBotW("rel", 2);
	if (v == 1) { s5 = "Отношение: союзник"; }
	if (v == 3) { s5 = "Отношение: нейтрал"; }
	SetFormatedText("COOPBOT_T1", s1);
	SetFormatedText("COOPBOT_T2", s2);
	SetFormatedText("COOPBOT_T3", s3);
	SetFormatedText("COOPBOT_T4", s4);
	SetFormatedText("COOPBOT_T5", s5);
	string sInfo = "";
	if (CheckAttribute(&InterfaceStates, "CoopAdm.msg")) { sInfo = InterfaceStates.CoopAdm.msg; }
	SetFormatedText("COOPBOT_INFO", sInfo);
	GM_CBotPics(bSea);		// s67
}

// s67: the pictures: the ship (sea) or the portrait of the skin, the blade and the gun (land)
void GM_CBotPics(bool bSea)
{
	SetNodeUsing("COOPBOT_PIC1", false);
	SetNodeUsing("COOPBOT_PIC2", false);
	SetNodeUsing("COOPBOT_PIC3", false);
	int v;
	if (bSea)
	{
		v = GM_CBotW("ship", -1);
		if (v < 0) { return; }
		if (!CheckAttribute(&ShipsTypes[v], "name")) { return; }
		SetNodeUsing("COOPBOT_PIC1", true);
		SetNewPicture("COOPBOT_PIC1", "interfaces\ships\" + ShipsTypes[v].name + ".tga");
		return;
	}
	v = GM_CBotW("model", -1);
	if (v >= 0)
	{
		SetNodeUsing("COOPBOT_PIC1", true);
		SetNewPicture("COOPBOT_PIC1", "interfaces\portraits\256\face_" + v + ".tga");
	}
	GM_CBotItemPic("COOPBOT_PIC2", GM_CBotW("blade", -1));
	GM_CBotItemPic("COOPBOT_PIC3", GM_CBotW("gun", -1));
}

void GM_CBotItemPic(string sNode, int i)
{
	if (i < 0 || i >= ITEMS_QUANTITY) { return; }
	if (!CheckAttribute(&Items[i], "picTexture")) { return; }
	SetNodeUsing(sNode, true);
	SetNewGroupPicture(sNode, Items[i].picTexture, "itm" + Items[i].picIndex);
}

// s67: the next face of the net skins; "random" between the last and the first
int GM_CBotFace(int iCur, int iDir)
{
	if (iCur < 0)
	{
		if (iDir > 0) { return NetLand_BotNextFace(-1, 1); }
		return NetLand_BotNextFace(0, -1);
	}
	int iN = NetLand_BotNextFace(iCur, iDir);
	if (iDir > 0) { if (iN <= iCur) { return -1; } }
	if (iDir < 0) { if (iN >= iCur) { return -1; } }
	return iN;
}

int GM_CBotWrap(int v, int iMin, int iMax)
{
	if (v < iMin) { return iMax; }
	if (v > iMax) { return iMin; }
	return v;
}

int GM_CBotClamp(int v, int iMin, int iMax)
{
	if (v < iMin) { return iMin; }
	if (v > iMax) { return iMax; }
	return v;
}

void GM_CBotStep(int iRow, int iDir)
{
	bool bSea = sti(InterfaceStates.CoopBotW.sea);
	int v;
	InterfaceStates.CoopAdm.msg = "";
	if (iRow == 5)
	{
		InterfaceStates.CoopBotW.rel = GM_CBotWrap(GM_CBotW("rel", 2) + iDir, 1, 3);
		GM_CBotFill();
		return;
	}
	if (bSea)
	{
		if (iRow == 1)
		{
			v = GM_CBotW("ship", -1);
			for (int k=0; k<SHIP_TYPES_QUANTITY; k++)
			{
				v = GM_CBotWrap(v + iDir, -1, SHIP_BOAT - 1);
				if (v < 0) { break; }
				if (CheckAttribute(&ShipsTypes[v], "name")) { break; }
			}
			InterfaceStates.CoopBotW.ship = v;
		}
		if (iRow == 2) { InterfaceStates.CoopBotW.guns = GM_CBotWrap(GM_CBotW("guns", 0) + iDir, 0, 2); }
		if (iRow == 3) { InterfaceStates.CoopBotW.crew = GM_CBotClamp(GM_CBotW("crew", 100) + iDir * 10, 10, 100); }
		if (iRow == 4) { InterfaceStates.CoopBotW.hull = GM_CBotClamp(GM_CBotW("hull", 100) + iDir * 10, 10, 100); }
		GM_CBotFill();
		return;
	}
	if (iRow == 1) { InterfaceStates.CoopBotW.model = GM_CBotFace(GM_CBotW("model", -1), iDir); }		// s67
	if (iRow == 2) { InterfaceStates.CoopBotW.blade = GM_CBotItemStep(GM_CBotW("blade", -1), BLADE_ITEM_TYPE, iDir); }
	if (iRow == 3) { InterfaceStates.CoopBotW.gun = GM_CBotItemStep(GM_CBotW("gun", -1), GUN_ITEM_TYPE, iDir); }
	if (iRow == 4)
	{
		v = (GM_CBotW("lvl", 1) / 5 + iDir) * 5;
		InterfaceStates.CoopBotW.lvl = GM_CBotClamp(v, 1, 50);
	}
	GM_CBotFill();
}

void GM_CBot1Dec() { GM_CBotStep(1, -1); }
void GM_CBot1Inc() { GM_CBotStep(1, 1); }
void GM_CBot2Dec() { GM_CBotStep(2, -1); }
void GM_CBot2Inc() { GM_CBotStep(2, 1); }
void GM_CBot3Dec() { GM_CBotStep(3, -1); }
void GM_CBot3Inc() { GM_CBotStep(3, 1); }
void GM_CBot4Dec() { GM_CBotStep(4, -1); }
void GM_CBot4Inc() { GM_CBotStep(4, 1); }
void GM_CBot5Dec() { GM_CBotStep(5, -1); }
void GM_CBot5Inc() { GM_CBotStep(5, 1); }

void GM_CBotDo()
{
	InterfaceStates.CoopBotW.modelname = "";
	if (GM_CBotW("model", -1) >= 0) { InterfaceStates.CoopBotW.modelname = NetLand_FaceToModel(GM_CBotW("model", -1)); }		// s67
	InterfaceStates.CoopAdm.cmd = "botadd2";
	InterfaceStates.CoopAdm.id = -1;
	Event("CoopHost_AdmCmd");
	GM_CBotFill();
}
