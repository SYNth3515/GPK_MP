// ================================================================================================
// COOP s49: "Кооп: Офицеры" - the client (the player who joins the host as his officer).
// The connect answer of a coop host has the byte "coop" = 1 (client\OnConnect.c): the lobby is not opened, the window of the
// connect (interfaces\FindGame.c) shows the state of the host. The client sends its skin, its loadout and its progress
// (the coop profile file SAVE\NetSaves\CoopProfile.nsv, one entry per nick), the host makes / finds the officer in his
// save and sends the state and the progress back; the progress is written into the coop profile.
// Stage 2 (s49b): the join and the profile. Next: the officer in the location of the host.
// ================================================================================================
bool bNCCoop = false;		// the server we are connected to is a coop host
object NCCoopState;			// the last NSC_COOP_STATE
object NCCoopProf;			// SAVE\NetSaves\CoopProfile.nsv
bool bNCCoopStoreWnd = false;	// s69: the store window of the host is open (net\interfaces\CoopStore.c)
bool bNCCoopDlgOk = false;		// the host allows it (NSC_COOP_FF + 2)
bool bNCCoopDlg = false;		// the window is open
bool bNCCoopDlgWant = false;	// a window is to be made (NetClient_CoopDlgMake)
bool bNCCoopDlgWait = false;	// a choice went to the host
bool bNCCoopDlgEvOn = false;
int iNCCoopDlgK = -1;			// the NPC (the place in the list of the host, net\LandNpc.c)
int iNCCoopDlgAskAt = -100000;
int iNCCoopDlgStepAt = 0;
int iNCCoopDlgPick = -2;
int iNCCoopSoloTickAt = 0;		// s72: NetClient_CoopSoloTick
bool bNCCoopSolo = false;		// s70: we are in a location of our own (NSC_COOP_SOLO), not in the one of the host
bool bNCCoopADoorOn = false;		// s76: NetClient_CoopAutoDoor
int iNCCoopADoorAt = 0;
string sNCCoopADoorLast = "";
string sNCCoopADoorLoc = "";
float fNCCoopDoorSc = 100.0;
bool bNCCoopDoorEntry = false;		// s77: we came in at a door (net\Land.c NetLand_AfterLoad puts us at no spawn point)
int iNCCoopADoorGen = -1;		// s77: the load of the location NetClient_CoopAutoDoor knows
bool bNCCoopItwWnd = false;
bool bNCCoopGameOn = false;		// s78: cards / dice of the host on our machine (NetClient_CoopGamePage)
int iNCCoopGameMoney0 = -1;		// our money before the game (-1: none)
int iNCCoopPopGen = -1;		// s78: the load of our own location whose locators the host has		// s77: the item trade window of the host is open (net\interfaces\CoopItTrade.c)		// s76: the score of the door of NetClient_CoopDoorFind
bool bNCCoopWalk = false;		// s75: we walk the ship of the host while he sails (an own location: his cabin / hold / deck)
string sNCCoopWalkLoc = "";
string sNCCoopSoloLct = "";		// s70: the locator where we come in (net\Land.c NetLand_Load)
object NCCoopSoloNpc;			// s70: the NPC of our own location (n<k>: model, anim, sex, blade, h, g, l)
bool bNCCoopSoloLead = false;		// s73: we lead our own location: our NPC go to the other players there (net\LandNpc.c NetLand_NpcIsHost)
int iNCCoopSoloLeadW = -1;		// s73: its leader (-1: not told yet)
int iNCCoopSoloPeers = 0;		// s73: the other players there (our NPC go to them only)
int iNCCoopDlgChr = -1;
int iNCCoopDlgFrz = -1;			// s90g: the NPC of our own game stopped for the dialog (LAi_Character_StartDialog)			// s73: the character we talk to in an own location
object NCCoopSoloMap;			// s73: s<j> = the character of our slot j that the host knows (NetClient_CoopSoloMapOne)
object NCCoopLoot;				// s73: our things before a box window (NetClient_CoopLootSnap)
bool bNCCoopLootOn = false;
int iNCCoopHostMoney = -1;		// s74: the money / the reputation of the host (NSC_COOP_SOLOLEAD, NSC_COOP_LDLGREQ) for the dialogs in our game
int iNCCoopHostRep = -1;
object NCCoopFx;				// s74: our hero before such a dialog (NetClient_CoopFxStart)
bool bNCCoopFxOn = false;
int iNCCoopFxEndAt = 0;
int iNCCoopLDlgW = -1;			// s74: the player we run a dialog for (we lead an own location)
bool bNCCoopLDlgOut = false;
bool bNCCoopBoxWait = false;	// s74: a box of the host is asked (NetClient_CoopBoxAsk)
int iNCCoopBoxAt = 0;
int iNCCoopBoxLoc = -1;
string sNCCoopBoxName = "";
bool bNCCoopFF = false;		// s49g: the damage between the host and the officers (NSC_COOP_FF)
int iNCCoopLastRecv = 0;	// s49g: the last packet of the host (client\OnNetMessage.c), the watch of a lost host
int iNCCoopWatchAt = 0;
bool bNCCoopWatchOn = false;
object NCCoopIt;			// s50z: the things of our officer for the items window (net\interfaces\CoopItems.c)
bool bNCCoopItWnd = false;	// s50z: the window is open
object NCCoopPg;			// s52: the F2 pages of the host (NSC_COOP_HPAGE): p1 character, p2 ship, p3 journal, p4 nations, p5 towns, p6 prices
bool bNCCoopInfoWnd = false;	// s52: net\interfaces\CoopInfo.c is open
int iNCCoopInfoTab = 1;		// s52: its tab (1..5)
int iNCCoopF2Last = 0;		// s52: F2 opens the last one (0 the items)
int iNCCoopF2Try = 0;
int iNCRainD = 0;			// s52: the rain of the host (NSC_COOP_RAIN)
int iNCRainL = 0;
int iNCRainF = 0;
bool bNCRainHas = false;
string sNCRainKey = "";

string NetClient_CoopNick()
{
	if (CheckAttribute(&NetClient, "NickName")) { return NetClient.NickName; }
	return "Player";
}

void NetClient_CoopLoadProf()
{
	DeleteAttribute(&NCCoopProf, "");
	Net_LoadFile(false, &NCCoopProf, "CoopProfile.nsv");
}

void NetClient_CoopSend(int iSMsg)
{
	NetClient_SendMessage(iSMsg, true);
	NMDelete(iSMsg);
}

int NetClient_CoopNewMsg(int iSub)
{
	int iSMsg = NMCreate();
	NMAddClientID(iSMsg, wClientID);
	NMAddByte(iSMsg, NC_COOP);
	NMAddByte(iSMsg, iSub);
	return iSMsg;
}

// the join: the skin of the net profile, the loadout (it gives the PIRATES of a new officer on the host), the progress
void NetClient_CoopSendJoin()
{
	int i, iSMsg, iVal, iEnd, iLast;
	string sNick = NetClient_CoopNick();
	string sFace = "";
	if (CheckAttribute(&NetClient, "FaceImage")) { sFace = NetClient.FaceImage; }
	string sModel = NetLand_FaceModel(sFace);
	if (sModel == "") { sModel = "Pirate_1"; }
	string sAni = NetLand_ModelAnim(sModel);
	string sSex = NetLand_ModelSex(sModel);
	string sBlade = "";
	string sGun = "";
	iNetLandBudgetOverride = 1000000;		// s49f: no credit of a lobby: the loadout of the profile is not cut down
	NetLand_LoInit();						// s49f: the loadout of the profile (not read yet: the join sent an empty blade)
	if (CheckAttribute(&oNetLandLo, "Blade")) { sBlade = oNetLandLo.Blade; }
	if (CheckAttribute(&oNetLandLo, "Gun")) { sGun = oNetLandLo.Gun; }
	Trace("COOP s49: join as officer: " + sNick + " model " + sModel + " (" + sAni + ", " + sSex + ") blade " + sBlade + " gun " + sGun);

	iSMsg = NetClient_CoopNewMsg(NSC_COOP_JOIN);
	NMAddString(iSMsg, sModel, 24);
	NMAddString(iSMsg, sAni, 16);
	NMAddString(iSMsg, sSex, 8);
	NMAddString(iSMsg, sFace, 12);
	NMAddString(iSMsg, sBlade, 24);
	NMAddString(iSMsg, sGun, 24);
	NetClient_CoopSend(iSMsg);

	NetClient_CoopLoadProf();
	aref arP;
	int iHas = 0;
	if (CheckAttribute(&NCCoopProf, sNick + ".Rank")) { iHas = 1; }
	string sName;
	iSMsg = NetClient_CoopNewMsg(NSC_COOP_PROG);
	NMAddByte(iSMsg, iHas);
	if (iHas)
	{
		makearef(arP, NCCoopProf.(sNick));
		NMAddWord(iSMsg, sti(arP.Rank));
		NMAddWord(iSMsg, sti(arP.HP));
		for (i=1; i<=21; i++)
		{
			sName = GetSkillNameByIdx(i);
			iVal = 1;
			if (CheckAttribute(arP, "Skill." + sName)) { iVal = sti(arP.Skill.(sName)); }
			NMAddByte(iSMsg, iVal);
		}
	}
	else
	{
		NMAddWord(iSMsg, 0);
		NMAddWord(iSMsg, 0);
		for (i=1; i<=21; i++) { NMAddByte(iSMsg, 0); }
	}
	NetClient_CoopSend(iSMsg);

	// the perks in parts of 100 letters
	string sPerks = "";
	if (iHas) { if (CheckAttribute(arP, "Perks")) { sPerks = arP.Perks; } }
	int iLen = strlen(sPerks);
	int iPos = 0;
	while (iPos < iLen)
	{
		iEnd = iPos + 99;
		if (iEnd > iLen - 1) { iEnd = iLen - 1; }
		iSMsg = NetClient_CoopNewMsg(NSC_COOP_PERKS);
		NMAddString(iSMsg, strcut(sPerks, iPos, iEnd), 100);
		iLast = 0;
		if (iEnd >= iLen - 1) { iLast = 1; }
		NMAddByte(iSMsg, iLast);
		NetClient_CoopSend(iSMsg);
		iPos = iEnd + 1;
	}

	// s50u: the things of the officer (the host gives them to an officer new in his save)
	string sIt0 = "";
	string sIt1 = "";
	if (iHas) { if (CheckAttribute(arP, "Items")) { sIt0 = arP.Items; } }
	if (iHas) { if (CheckAttribute(arP, "Equip")) { sIt1 = arP.Equip; } }
	NetClient_CoopSendItemList(0, sIt0);
	NetClient_CoopSendItemList(1, sIt1);

	iSMsg = NetClient_CoopNewMsg(NSC_COOP_JOINDONE);
	NetClient_CoopSend(iSMsg);

	// s49g: the host that is gone (his game was closed and his "bye" lost): after 30 s without a packet we leave
	bNCCoopFF = false;
	bNCCoopDlgOk = false;		// s68
	NetClient_CoopDlgClose();
	bNCCoopSolo = false;		// s70
	bNCCoopWalk = false;		// s75
	sNCCoopSoloLct = "";
	bNCCoopSoloLead = false;		// s73
	iNCCoopSoloLeadW = -1;
	bNCCoopLootOn = false;
	bNCCoopFxOn = false;		// s74
	iNCCoopLDlgW = -1;
	bNCCoopBoxWait = false;
	iNCCoopHostMoney = -1;
	iNCCoopLastRecv = Net_GetTickCount();
	iNCCoopWatchAt = 0;
	if (!bNCCoopWatchOn)
	{
		bNCCoopWatchOn = true;
		SetEventHandler("NetClient_CoopWatch", "NetClient_CoopWatch", 0);
		PostEvent("NetClient_CoopWatch", 1000);
	}
}

// s49g: once a second: no packet of the host (pong, states) for 30 s = he is gone
void NetClient_CoopWatch()
{
	if (!bNCCoop || !bNetClientConnected)
	{
		bNCCoopWatchOn = false;
		DelEventHandler("NetClient_CoopWatch", "NetClient_CoopWatch");
		return;
	}
	int iNow = Net_GetTickCount();
	int iGap = iNow - iNCCoopWatchAt;
	// this machine was busy itself (a location loaded): the packets of that time are still to be read
	if (iNCCoopWatchAt == 0 || iGap > 3000 || iGap < 0) { iNCCoopLastRecv = iNow; }
	iNCCoopWatchAt = iNow;
	int iSilent = iNow - iNCCoopLastRecv;
	if (iSilent > 30000)
	{
		Trace("COOP s49g: no packet of the host for " + iSilent + " ms: the connection is closed");
		bNCCoopWatchOn = false;
		DelEventHandler("NetClient_CoopWatch", "NetClient_CoopWatch");
		Log_SetStringToLog("Кооп: хост не отвечает, соединение закрыто");
		Event("NCEvent_Disconnect");
		return;
	}
	NetClient_CoopKitTick();		// s51
	NetClient_CoopDlgTick();		// s68
	NetClient_CoopSoloTick();		// s72
	NetClient_CoopLootTick();		// s73
	NetClient_CoopFxTick();		// s74
	NetClient_CoopRainTick();		// s52
	if (!bNCCoopADoorOn) { bNCCoopADoorOn = true; SetEventHandler("NetClient_CoopAutoDoor", "NetClient_CoopAutoDoor", 0); PostEvent("NetClient_CoopAutoDoor", 250); }		// s76
	PostEvent("NetClient_CoopWatch", 1000);
}

// s49g: the damage between the host and the officers on / off: the puppets go to the group of the friends / of the others
void NetClient_CoopSetFF(int iOn)
{
	bool bOld = bNCCoopFF;
	bNCCoopFF = false;
	bool bDlgOld = bNCCoopDlgOk;		// s68: + 2 = the players may talk in the name of the host
	bNCCoopDlgOk = false;
	if (iOn >= 2) { bNCCoopDlgOk = true; iOn = iOn - 2; }
	if (bNCCoopDlgOk && !bDlgOld) { Log_SetStringToLog("Кооп: можно говорить с людьми хоста от его имени (ЛКМ рядом с человеком)"); }
	if (iOn != 0) { bNCCoopFF = true; }
	if (bOld != bNCCoopFF)
	{
		if (bNCCoopFF) { Log_SetStringToLog("Кооп: урон от своих включён"); }
		else { Log_SetStringToLog("Кооп: урон от своих выключен"); }
	}
	Trace("COOP s49g: friendly fire " + bNCCoopFF);
	if (!bNetLandActive) { return; }
	for (int w=0; w<NET_MAXPLAYERS; w++)
	{
		if (w == wClientID) { continue; }
		int iChr = NetLand_PupIdx(w);
		if (iChr < 0) { continue; }
		LAi_group_MoveCharacter(&Characters[iChr], NetLand_PuppetGroup(w));
	}
}

// s49g: the host has put on another skin (the switch of his Esc menu): his puppet is made anew with it
void NetClient_CoopHostSkin(string sModel)
{
	NCClients[COOP_HOST_ID].LandModel = sModel;
	if (!bNetLandActive) { return; }
	int iChr = NetLand_PupIdx(COOP_HOST_ID);
	if (iChr < 0) { return; }
	Trace("COOP s49g: the host wears " + sModel + " now: his puppet is made anew");
	NetLand_PuppetHoldOff(&Characters[iChr], false);
	DeleteAttribute(&NCClients[COOP_HOST_ID], "LandChr");
	ChangeCharacterAddressGroup(&Characters[iChr], "none", "", "");
}

// NC_COOP from the host. RULE: every field of a message is read before any return (a packet holds several messages)
void NetClient_OnCoop(int iMsg)
{
	int i, iRank, iHP, iLast, iHour, iMin, iSet, iFF;
	string sName, sPart, sLoc, sHost, sModel, sAni;
	string sNick = NetClient_CoopNick();
	int iSub = NMGetByte(iMsg);
	switch (iSub)
	{
		case NSC_COOP_STATE:
			NCCoopState.Host = NMGetString(iMsg);
			NCCoopState.Location = NMGetString(iMsg);
			NCCoopState.Where = NMGetByte(iMsg);
			NCCoopState.Island = NMGetString(iMsg);
			NCCoopState.Slot = NMGetByte(iMsg);
			NCCoopState.Ship = NMGetString(iMsg);
			NCClients[COOP_HOST_ID].NickName = NCCoopState.Host;		// s49g: the chat lines of the host have this sender
			Trace("COOP s49: host " + NCCoopState.Host + " in " + NCCoopState.Location + " (" + NCCoopState.Where + ", " + NCCoopState.Island + "), slot " + NCCoopState.Slot + " ship <" + NCCoopState.Ship + ">");
			Event("NCEvent_CoopState");
			NetClient_CoopMapState();		// s50p
		break;

		case NSC_COOP_PROGRESS:
			iRank = NMGetWord(iMsg);
			iHP = NMGetWord(iMsg);
			NetClient_CoopLoadProf();
			NCCoopProf.(sNick).Rank = iRank;
			NCCoopProf.(sNick).HP = iHP;
			for (i=1; i<=21; i++)
			{
				sName = GetSkillNameByIdx(i);
				NCCoopProf.(sNick).Skill.(sName) = NMGetByte(iMsg);
			}
			NCCoopState.PerksNew = "";
			Net_SaveFile(false, &NCCoopProf, "CoopProfile.nsv");
			Trace("COOP s49: coop profile of " + sNick + ": rank " + iRank + ", hp " + iHP);
		break;

		case NSC_COOP_HITEMS:		// s50u
			i = NMGetByte(iMsg);
			sPart = NMGetString(iMsg);
			iLast = NMGetByte(iMsg);
			sName = "ItNew" + i;
			if (!CheckAttribute(&NCCoopState, sName)) { NCCoopState.(sName) = ""; }
			NCCoopState.(sName) = NCCoopState.(sName) + sPart;
			if (iLast)
			{
				NetClient_CoopLoadProf();
				if (i == 0) { NCCoopProf.(sNick).Items = NCCoopState.(sName); }
				if (i == 1) { NCCoopProf.(sNick).Equip = NCCoopState.(sName); }
				NCCoopState.(sName) = "";
				Net_SaveFile(false, &NCCoopProf, "CoopProfile.nsv");
				Trace("COOP s50u: the things of the officer are in the coop profile (" + i + ")");
				if (i == 1) { NetClient_CoopLoWear(); }		// s50v: our hero wears them
				if (bNCCoopItWnd) { NetClient_CoopItemsFill(); Event("NetCoopItems_Refresh"); }		// s50z
				Trace("COOP s67: the things (" + i + ") are here, the window " + bNCCoopItWnd);
			}
		break;

		case NSC_COOP_HPERKS:
			sPart = NMGetString(iMsg);
			iLast = NMGetByte(iMsg);
			if (!CheckAttribute(&NCCoopState, "PerksNew")) { NCCoopState.PerksNew = ""; }
			NCCoopState.PerksNew = NCCoopState.PerksNew + sPart;
			if (iLast)
			{
				NetClient_CoopLoadProf();
				NCCoopProf.(sNick).Perks = NCCoopState.PerksNew;
				Net_SaveFile(false, &NCCoopProf, "CoopProfile.nsv");
			}
		break;

		case NSC_COOP_HPAGE:		// s52
			i = NMGetByte(iMsg);
			sPart = NMGetString(iMsg);
			iLast = NMGetByte(iMsg);
			sName = "PgNew" + i;
			if (!CheckAttribute(&NCCoopState, sName)) { NCCoopState.(sName) = ""; }
			if (iLast >= 2) { NCCoopState.(sName) = ""; iLast = iLast - 2; }		// s58: the first part of a page (the parts of an old request go)
			NCCoopState.(sName) = NCCoopState.(sName) + sPart;
			if (iLast)
			{
				NetClient_CoopPgParse(i, NCCoopState.(sName));
				NCCoopState.(sName) = "";
				if (i == 9) { NetClient_CoopDlgPage(); }		// s68: the dialog in the name of the host
				if (i == 10) { NetClient_CoopStorePage(); }		// s69: the store of the host
				if (i == 11) { NetClient_CoopItwPage(); }		// s77: the item trader of the host
				if (i == 12) { NetClient_CoopGamePage(); }		// s78: cards / dice with a sailor
				if (bNCCoopInfoWnd) { Event("NetCoopInfo_Refresh", "l", i); }
			}
		break;

		case NSC_COOP_RAIN:		// s52
			iSet = NMGetWord(iMsg);
			iHour = NMGetByte(iMsg);
			iMin = NMGetByte(iMsg);
			NetClient_CoopRain(iSet, iHour, iMin);
		break;

		case NSC_COOP_LAND:
			sLoc = NMGetString(iMsg);
			iHour = NMGetByte(iMsg);
			iMin = NMGetByte(iMsg);
			sHost = NMGetString(iMsg);
			sModel = NMGetString(iMsg);
			sAni = NMGetString(iMsg);
			iSet = NMGetWord(iMsg);
			NetClient_CoopLand(sLoc, iHour, iMin, sHost, sModel, sAni, iSet);
		break;

		case NSC_COOP_LANDEND:
			NetClient_CoopLandEnd();
		break;

		case NSC_COOP_SOLO:		// s70
			sLoc = NMGetString(iMsg);
			sHost = NMGetString(iMsg);
			iSet = NMGetWord(iMsg);
			NetClient_CoopSolo(sLoc, sHost, iSet);
		break;

		case NSC_COOP_SOLONPC:		// s70
			NetClient_CoopSoloNpc(iMsg);
		break;

		case NSC_COOP_AWAY:		// s70
			i = NMGetClientID(iMsg);
			NetLand_PlayerLeft(i);
		break;

		case NSC_COOP_SOLOLEAD:		// s73
			NetClient_CoopSoloLeadMsg(iMsg);
		break;

		case NSC_COOP_SOLOLOOT:		// s73
			NetClient_CoopSoloLootOf(iMsg);
		break;

		case NSC_COOP_LDLGREQ:		// s74
			NetClient_CoopLDlgReq(iMsg);
		break;

		case NSC_COOP_BOXC:		// s74
			NetClient_CoopBoxIn(iMsg);
		break;

		case NSC_COOP_FF:
			iFF = NMGetByte(iMsg);
			NetClient_CoopSetFF(iFF);
		break;

		case NSC_COOP_SEA:		NetClient_CoopSea(iMsg);		break;		// s50
		case NSC_COOP_SEASHIP:	NetClient_CoopSeaShip(iMsg);	break;
		case NSC_COOP_SEADROP:	NetClient_CoopSeaDrop(iMsg);	break;
		case NSC_COOP_SEAEND:	NetClient_CoopSeaEnd(iMsg);		break;
		case NSC_COOP_MAP:		NetClient_CoopMapPos(iMsg);		break;		// s50p
		case NSC_COOP_MAPENC:	NetClient_CoopMapEnc(iMsg);		break;
		case NSC_COOP_SEAOWN:	NetClient_CoopSeaOwn(iMsg);		break;		// s50s
		case NSC_COOP_SEABORT:	NetClient_CoopSeaBort(iMsg);		break;		// s50v
		case NSC_COOP_SEAHUD:	NetClient_CoopSeaHud(iMsg);		break;		// s50y
		case NSC_COOP_SPYINFO:	NetClient_CoopSpyInfo(iMsg);	break;		// s54
		case NSC_COOP_SEAREL:	NetClient_CoopSeaRelMsg(iMsg);	break;		// s61
		case NSC_COOP_SEAWHR:	NetClient_CoopSeaWhr(iMsg);		break;		// s62
		case NSC_COOP_SEAMAST:	NetClient_CoopSeaMast(iMsg);	break;		// s67
	}
}

// s49f: the host stands in a location: we play there as his officer (the land duel of net\Land.c without the lobby: the
// puppet COOP_HOST_ID is the host, the copies of the NPC are his NPC, the other officers are puppets, all of them friends)
void NetClient_CoopLand(string sLoc, int iHour, int iMin, string sHost, string sModel, string sAni, int iSet)
{
	if (bNCCoopSolo)		// s70: a location of our own: only the clock of the host
	{
		int iDiffS = abs(makeint(GetHour()) - iHour);
		if (iDiffS >= 2 && iDiffS <= 22) { SetCurrentTime(iHour, iMin); }
		return;
	}
	string sOldModel = "";
	if (CheckAttribute(&NCCoopState, "HostModel")) { sOldModel = NCCoopState.HostModel; }
	NCCoopState.HostModel = sModel;
	if (bNCCoopMap) { NetClient_CoopMapStop(); }		// s50p
	NCCoopState.HostAni = sAni;
	NCCoopState.LandSet = iSet;
	NCClients[COOP_HOST_ID].NickName = sHost;
	// s50: the host has come ashore from the sea: the sea goes first, the location comes with one of the next messages (2 s)
	if (NetClient_CoopSeaOn()) { NetClient_CoopSeaStop(); return; }
	if (NetClient_CoopSeaJustStopped()) { return; }
	// s49j: the host sends his location again every 2 s: a known one is nothing new
	bool bLandSame = false;
	if (bNetLandActive) { if (sNetLandLoc == sLoc) { bLandSame = true; } }
	if (!bLandSame) { Trace("COOP s49f: the host " + sHost + " (" + sModel + ") is in " + sLoc + " at " + iHour + ":" + iMin + ", set " + iSet); }
	if (bNetLandActive)
	{
		// the same location (a new set of the host, or his new skin): we stay
		if (sNetLandLoc == sLoc)
		{
			if (sOldModel != sModel) { NetClient_CoopHostSkin(sModel); }
			// s49n: the host has changed the time (his admin menu): our clock goes with his (the weather follows: NET_LANDADM_WEATHER)
			int iDiffH = abs(makeint(GetHour()) - iHour);
			if (iDiffH >= 2 && iDiffH <= 22) { SetCurrentTime(iHour, iMin); Trace("COOP s49n: the clock of the host " + iHour + ":" + iMin); }
			return;
		}
		NetLand_ClientStop();
	}
	SetCurrentTime(iHour, iMin);
	sNetLandWeather = "";
	iNetLandBudgetOverride = 1000000;
	NetLand_NpcReset();
	NetLand_StartLocal(sLoc, 0, 0, 0, 0, 0, 0);
	NCClients[COOP_HOST_ID].LandModel = sModel;
}

// s49f: the host has gone to the sea / the map: the location goes, the window of the coop waits for him (the sea: stage 5)
void NetClient_CoopLandEnd()
{
	if (bNCCoopWalk && bNCCoopSolo) { Trace("COOP s76: LANDEND while we walk the ship of the host: kept"); return; }
	bNCCoopSolo = false;		// s70: the host has gone to the sea / the map: we go with him
	bNCCoopWalk = false;		// s75
	sNCCoopSoloLct = "";
	NetClient_CoopSoloDrop();		// s72
	DeleteAttribute(&NCCoopSoloNpc, "");
	bNCCoopSoloLead = false;		// s73
	iNCCoopSoloLeadW = -1;
	NetClient_CoopFxFlush();		// s74
	iNCCoopLDlgW = -1;
	bNCCoopBoxWait = false;
	if (!bNetLandActive) { return; }		// s49j: the host sends it again while he is not on land
	Trace("COOP s49f: the host has left the location");
	if (bNCCoopItWnd) { Event("NetCoopItems_Close"); }		// s50z: the items window goes first
	if (bNCCoopInfoWnd) { Event("NetCoopItems_Close"); }		// s52: the F2 pages too
	NetLand_ClientStop();
	bNetClientInGame = false;
	SetEventHandler("NetClient_CoopWaitShow", "NetClient_CoopWaitShow", 0);
	PostEvent("NetClient_CoopWaitShow", 300);
}

void NetClient_CoopWaitShow()
{
	if (bNetLandActive || !bNCCoop || !bNetClientConnected) { DelEventHandler("NetClient_CoopWaitShow", "NetClient_CoopWaitShow"); return; }
	if (bNCCoopMap || bNCCoopMapWant) { DelEventHandler("NetClient_CoopWaitShow", "NetClient_CoopWaitShow"); return; }		// s50p: we watch his map
	if (NetClient_CoopSeaOn()) { DelEventHandler("NetClient_CoopWaitShow", "NetClient_CoopWaitShow"); return; }		// s50: we watch the sea
	if (sti(InterfaceStates.Launched)) { PostEvent("NetClient_CoopWaitShow", 500); return; }		// a menu is open: later
	DelEventHandler("NetClient_CoopWaitShow", "NetClient_CoopWaitShow");
	LaunchNetFindGame();		// net\interfaces\FindGame.c shows the window of the coop again (FG_CoopReshow)
}

// the text of the connect window (interfaces\FindGame.c)
string NetClient_CoopStateText()
{
	if (!CheckAttribute(&NCCoopState, "Host")) { return "Подключено к кооп-игре. Ожидание данных хоста..."; }
	string sWhere = "";
	switch (sti(NCCoopState.Where))
	{
		case COOP_WHERE_LAND:	sWhere = NetLand_LocName(NCCoopState.Location); break;
		case COOP_WHERE_SEA:	sWhere = "Море"; if (NCCoopState.Island != "") { sWhere = "Море у острова " + Net_GetIslandName(NCCoopState.Island); } break;
		case COOP_WHERE_MAP:	sWhere = "Карта мира"; break;
	}
	string sRole = "пассажир (ждёт на корабле)";
	if (sti(NCCoopState.Slot) > 0) { sRole = "офицер хоста (рядом с ним на суше)"; }		// s49m: no slot of the boarders
	string sShip = "нет (назначает хост)";
	if (NCCoopState.Ship != "") { sShip = NCCoopState.Ship; }
	string sT = "Хост: " + NCCoopState.Host + "\n";
	sT = sT + "Где: " + sWhere + "\n";
	sT = sT + "Вы: " + sRole + "\n";
	sT = sT + "Ваш корабль: " + sShip + "\n\n";
	if (sti(NCCoopState.Where) == COOP_WHERE_LAND) { sT = sT + "Загрузка локации хоста..."; }
	else { sT = sT + "Хост в море: вы появитесь рядом с ним, когда он сойдёт на берег."; }
	return sT;
}

// ------------------------------------------------------------------------------------------------
// s49l: the coop host loads a save (NSC_CONNECT_RECONNECT, net\client\OnConnect.c): his server starts again after the load.
// The location goes, the client is made again, the window of the connect (net\interfaces\FindGame.c FG_CoopRejoin*) connects
// to the same address again and again for 3 minutes; "Отмена" leaves
// ------------------------------------------------------------------------------------------------
bool bNCCoopRejoin = false;
int iNCCoopRejoinUntil = 0;
object NCCoopRj;

void NetClient_CoopRejoinAsk()
{
	if (bNCCoopRejoin) { return; }		// the host sends it 3 times
	bNCCoopRejoin = true;
	iNCCoopRejoinUntil = Net_GetTickCount() + 180000;
	// not inside the message of the client entity that goes now
	SetEventHandler("NetClient_CoopRejoinStart", "NetClient_CoopRejoinStart", 0);
	PostEvent("NetClient_CoopRejoinStart", 10);
}

void NetClient_CoopRejoinStart()
{
	DelEventHandler("NetClient_CoopRejoinStart", "NetClient_CoopRejoinStart");
	NCCoopRj.Addr = NetClient.ServerAddr;
	NCCoopRj.Port = NetClient.ServerPort;
	NCCoopRj.Nick = NetClient.NickName;
	NCCoopRj.Pass = NetClient.Password;
	NCCoopRj.SPass = NetClient.ServerPassword;
	Trace("COOP s49l: the host loads a save: connect again to " + NCCoopRj.Addr + ":" + NCCoopRj.Port);
	if (bNetLandActive) { NetLand_ClientStop(); }
	// s50v: through the main menu (as the disconnect, client\OnStart.c NetClient_OnDisconnect): a connect straight from the
	// game crashed at the first frame of the sea of the host; the main menu opens the connect window (interface\mainmenu.c)
	Net_DeleteClient();
	if (sti(InterfaceStates.Launched))
	{
		interfaceResultCommand = RC_INTERFACE_DO_NOTHING;
		EndCancelInterface(true);
	}
	Log_SetStringToLog("Кооп: хост загружает сохранение, переподключение...");
	Trace("COOP s50v: the rejoin goes through the main menu");
	SetEventHandler("NetClient_CoopRejoinMenu", "NetClient_CoopRejoinMenu", 0);
	PostEvent("NetClient_CoopRejoinMenu", 1);
}

void NetClient_CoopRejoinMenu()
{
	DelEventHandler("NetClient_CoopRejoinMenu", "NetClient_CoopRejoinMenu");
	Net_ExitToMainMenuAfterDisconnect();
}

void NetClient_CoopRejoinOpen()
{
	if (!bNCCoopRejoin) { DelEventHandler("NetClient_CoopRejoinOpen", "NetClient_CoopRejoinOpen"); return; }
	if (sti(InterfaceStates.Launched)) { PostEvent("NetClient_CoopRejoinOpen", 500); return; }
	DelEventHandler("NetClient_CoopRejoinOpen", "NetClient_CoopRejoinOpen");
	LaunchNetFindGame();		// net\interfaces\FindGame.c: FG_CoopRejoinShow
}
// ================================================================================================
// s50 (stage 5a): the host is at sea: we watch it (net\coop\CoopHostSea.c). The net sea of a game of the server is built
// from NSC_COOP_SEA (client\OnStart.c NetClient_OnStartGame reads its environment: the weather, the island, the time), the ship of
// the host is the slot COOP_HOST_ID, his other ships of the sea (NPC, companions) are the slots of the bots; their places come as
// in a sea game (NSC_SHIP_INFO). The ship camera follows the ship of the host (the camera switch: his deck)
// ================================================================================================
bool bNCCoopSea = false;
int iNCCoopOwn = -1;		// s50s: the slot of our own ship at the sea of the host
int iNCCoopSeaGen = -1;
int iNCCoopSeaStopAt = 0;
int iNCCoopSeaBeats = 0;		// s50b
object NCCoopSeaShip;
bool bNCCoopSeaMaking = false;		// s50h: client\OnStart.c makes the sea of the host now
float fNCCoopSeaH = 200.0;		// s50h: the height of the waves of the host
float fNCCoopRoll = 1.0;		// s50h
string sNCCoopMus = "";		// s50i: the music of the sea of the host

void NetClient_CoopSeaReset()
{
	if (bNCCoopMap) { NetClient_CoopMapStop(); }		// s50p
	bNCCoopMapWant = false;
	bNCCoopSea = false;
	iNCCoopOwn = -1;		// s50s
	iNCCoopSeaGen = -1;
}

bool NetClient_CoopSeaOn()
{
	return bNCCoopSea;
}

// the ship of NSC_COOP_SEA / NSC_COOP_SEASHIP (net\coop\CoopHostSea.c CoopSea_AddShip)
void NetClient_CoopSeaReadShip(int iMsg)
{
	NCCoopSeaShip.Slot = NMGetByte(iMsg);
	NCCoopSeaShip.Name = NMGetString(iMsg);
	NCCoopSeaShip.Type = NMGetWord(iMsg);
	NCCoopSeaShip.MaxHP = NMGetFloat(iMsg);
	NCCoopSeaShip.Hull = NMGetByte(iMsg);
	NCCoopSeaShip.Crew = NMGetWord(iMsg);
	NCCoopSeaShip.X = NMGetFloat(iMsg);
	NCCoopSeaShip.Z = NMGetFloat(iMsg);
	NCCoopSeaShip.Ay = NMGetFloat(iMsg);
	NCCoopSeaShip.Rel = NMGetByte(iMsg);
	NCCoopSeaShip.Roll = NMGetByte(iMsg);		// s50h: the speed of the sails x50
	NCCoopSeaShip.Sail = NMGetByte(iMsg);		// s50x: the sails now (hundredths)
}

// s50h: the sea of the host is made now (client\OnStart.c: the music; client\weather\Sea.c: the waves)
bool NetClient_CoopSeaMaking()
{
	return bNCCoopSeaMaking;
}

float NetClient_CoopSeaH()
{
	return fNCCoopSeaH;
}

// s50h: the music of single player (sound.c SetSchemeForSea), not the battle of a sea game
void NetClient_CoopSeaMusic()
{
	string sM = "music_spokplavanie";
	if (NetClient_WhrIsStorm()) { sM = "music_storm"; }
	if (sNCCoopMus != "") { sM = sNCCoopMus; }		// s50i: the one of the host (the battle too)
	SetMusic(sM);
	Trace("COOP s50h: the music of the sea of the host: " + sM);
}

// s50h: net.dll asks the speed of the sails of a ship (the index of its client) as the sails of single player do: the one of
// the host (the skill, the crew, the morale), else x1
ref NetClient_CoopRollSpeed()
{
	int wR = GetEventData();
	fNCCoopRoll = 1.0;
	if (wR >= 0 && wR < NET_MAXCLIENTS) { if (CheckAttribute(&NCClients[wR], "CoopRoll")) { fNCCoopRoll = stf(NCClients[wR].CoopRoll); } }
	if (wR >= 0 && wR < NET_MAXCLIENTS) { if (CheckAttribute(&NCClients[wR], "CoopRollFast")) { if (Net_GetTickCount() < sti(NCClients[wR].CoopRollFast)) { fNCCoopRoll = 30.0; } } }		// s50x
	return &fNCCoopRoll;
}

void NetClient_CoopSea(int iMsg)
{
	string sIsl = NMGetString(iMsg);
	int iGen = NMGetWord(iMsg);
	int iHour = NMGetByte(iMsg);
	int iMin = NMGetByte(iMsg);
	float fSeaH = NMGetFloat(iMsg);		// s50h
	string sMus = NMGetString(iMsg);		// s50i
	if (bNCCoopWalk)		// s75: we walk his ship: his sea waits (the rest of the message is read: a packet holds more)
	{
		int iWkB = NMGetByte(iMsg);
		string sWkW = NMGetString(iMsg);
		float fWk1 = NMGetFloat(iMsg);
		float fWk2 = NMGetFloat(iMsg);
		float fWk3 = NMGetFloat(iMsg);
		int iWkF = NMGetByte(iMsg);
		int iWkT = NMGetDword(iMsg);
		int iWkL = NMGetDword(iMsg);
		NetClient_CoopSeaReadShip(iMsg);
		return;
	}
	if (bNCCoopSea && iGen == iNCCoopSeaGen)
	{
		if (sMus != "" && sMus != sNCCoopMus)		// s50i: the music of the host has changed (the battle, the storm)
		{
			sNCCoopMus = sMus;
			SetMusic(sMus);
			Trace("COOP s50i: the music of the host: " + sMus);
		}
		// s50h: the height of the waves of the host goes on (the island near)
		float fSeaHD = fSeaH - fNCCoopSeaH;
		if (fSeaHD > 0.05 || fSeaHD < -0.05)
		{
			fNCCoopSeaH = fSeaH;
			if (IsEntity(&NCSea)) { NCSea.MaxSeaHeight = fSeaH; }
			Trace("COOP s50h: the height of the sea of the host " + fSeaH);
		}
		// the same sea again (the host sends it every 3 s): the rest of it is read all the same (a packet holds more messages)
		int iSkB = NMGetByte(iMsg);
		string sSkW = NMGetString(iMsg);
		float fSk1 = NMGetFloat(iMsg);
		float fSk2 = NMGetFloat(iMsg);
		float fSk3 = NMGetFloat(iMsg);
		int iSkF = NMGetByte(iMsg);
		int iSkT = NMGetDword(iMsg);
		int iSkL = NMGetDword(iMsg);
		NetClient_CoopSeaReadShip(iMsg);
		return;
	}
	if (bNCCoopMap) { NetClient_CoopMapStop(); }		// s50p
	if (bNCCoopSea) { NetClient_CoopSeaStop(); }
	if (bNetLandActive) { NetLand_ClientStop(); }
	Trace("COOP s50: the host is at sea (gen " + iGen + ", island <" + sIsl + ">, " + iHour + ":" + iMin + "): we watch his ship");
	NCServer.IslandID = sIsl;
	SetCurrentTime(iHour, iMin);
	// our own ship never comes: the island does not wait for it (client\Island.c COOP_CliShipsSane)
	int iIslWas = iCoopClientIsland;
	if (iCoopClientIsland == 2) { iCoopClientIsland = 1; }
	fNCCoopSeaH = fSeaH;		// s50h
	sNCCoopMus = sMus;		// s50i
	SetEventHandler("evntGetSRollSpeed", "NetClient_CoopRollSpeed", 0);		// s50h
	bNCCoopSeaMaking = true;
	NetClient_OnStartGame(iMsg);		// the byte NSC_STARTGAME_ENVIRONMENT and the environment after it
	bNCCoopSeaMaking = false;
	iCoopClientIsland = iIslWas;
	DeleteAttribute(&NCClients[NET_FORTCLIENT], "SpyGlass");		// s56: the fort of the spyglass comes from the host
	DeleteAttribute(&NCClients[NET_FORTCLIENT], "CoopFort");
	NetClient_CoopFort(sIsl);		// s50v
	NetClient_CoopSeaReadShip(iMsg);
	bNCCoopSea = true;
	iNCCoopSeaGen = iGen;
	NCClients[wClientID].Dead = false;		// client\Cameras.c NetClient_CameraSwitch asks it
	NetClient_CoopSeaMake();
	// the cameras look at the ship of the host before the first frame (net.dll asserts on a missing ship)
	NetClient_CamerasSetNetID(COOP_HOST_ID);
	iNCCoopOwn = -1;		// s50s
	iNCCoopCanFireEng = 0;		// s62
	iNCCoopPerkF = 0;
	sNCCoopWhrKey = "";
	NetClient_SetShipCameraOn();
	NetClient_CoopBIMake();		// s50y: the sea interface on the ship of the host
	// s50b: a line every second for 20 s (the log shows whether the game goes on)
	iNCCoopSeaBeats = 0;
	SetEventHandler("NetClient_CoopSeaBeat", "NetClient_CoopSeaBeat", 0);
	PostEvent("NetClient_CoopSeaBeat", 500, "l", iGen);
	Trace("COOP s50b: the sea of the host is made here, the frames go");
}

void NetClient_CoopSeaShip(int iMsg)
{
	int iGen = NMGetWord(iMsg);
	NetClient_CoopSeaReadShip(iMsg);
	if (!bNCCoopSea) { return; }
	if (iGen != iNCCoopSeaGen) { return; }
	NetClient_CoopSeaMake();
}

void NetClient_CoopSeaDrop(int iMsg)
{
	int iGen = NMGetWord(iMsg);
	int wS = NMGetByte(iMsg);
	if (!bNCCoopSea) { return; }
	if (iGen != iNCCoopSeaGen) { return; }
	if (wS <= COOP_HOST_ID || wS >= NET_MAXCLIENTS) { return; }
	if (wS == iNCCoopOwn) { iNCCoopOwn = -1; NetClient_CamerasSetNetID(COOP_HOST_ID); NetClient_SetShipCameraOn(); NetClient_CoopBIMain(wS); }		// s50s: our ship goes, s50y
	NetClient_ShipEntityDelete(wS, "coop sea", false);
	DeleteAttribute(&NCClients[wS], "Bot");
}

void NetClient_CoopSeaEnd(int iMsg)
{
	int iGen = NMGetWord(iMsg);
	if (!bNCCoopSea) { return; }
	if (iGen != iNCCoopSeaGen) { return; }
	NetClient_CoopSeaStop();
	SetEventHandler("NetClient_CoopWaitShow", "NetClient_CoopWaitShow", 0);
	PostEvent("NetClient_CoopWaitShow", 300);
}

// the ship of NCCoopSeaShip (the fields of client\OnClient.c NetClient_Load)
void NetClient_CoopSeaMake()
{
	int i;
	int wS = sti(NCCoopSeaShip.Slot);
	if (wS < COOP_HOST_ID || wS >= NET_MAXCLIENTS) { return; }
	int iType = sti(NCCoopSeaShip.Type);
	if (iType < 0 || iType >= iNetShipsNum)
	{
		Trace("COOP s50: the sea ship of the slot " + wS + " has no ship of the net game (" + iType + ")");
		return;
	}
	ref rClient = NetClient_GetClient(wS);
	rClient.Use = false;
	if (wS >= NET_BOT_FIRST) { rClient.Bot = 1; }
	rClient.NickName = NCCoopSeaShip.Name;
	rClient.Dead = false;
	rClient.Wrecked = false;
	rClient.ShipState = 0;
	rClient.ShipGone = false;
	rClient.CoopSeaRel = sti(NCCoopSeaShip.Rel);
	rClient.Ship.Type = iType;
	// s63: the battle interface of the engine divides the hit points by the ones of the ship of the net game (NetShips[].HP),
	// not by the ones of single player: a whole ship showed less. The hit points of the host come in the units of the net ship.
	float fCoopNetHP = stf(NetShips[iType].HP);
	float fCoopSpHP = stf(NCCoopSeaShip.MaxHP);
	if (fCoopNetHP < 1.0) { fCoopNetHP = fCoopSpHP; }
	if (fCoopSpHP < 1.0) { fCoopSpHP = fCoopNetHP; }
	if (fCoopSpHP < 1.0) { fCoopSpHP = 1.0; fCoopNetHP = 1.0; }
	rClient.CoopHPK = fCoopNetHP / fCoopSpHP;
	rClient.Ship.HP = fCoopNetHP;
	rClient.Ship.MaxHP = fCoopNetHP;
	// s50f: the byte of the hull has the material and the colour of the sails too (CoopSea_AddShip)
	int iHullB = sti(NCCoopSeaShip.Hull);
	int iHullU = iHullB - (iHullB / 4) * 4;
	if (iHullU < 1) { iHullU = 1; }
	int iSailU = (iHullB / 4) - (iHullB / 16) * 4 + 1;
	if (iSailU < 1 || iSailU > 3) { iSailU = 1; }
	int iSailCol = (iHullB / 16) - 1;
	rClient.Ship.Upgrades.Hull = iHullU;
	rClient.Ship.Upgrades.Sails = iSailU;
	DeleteAttribute(rClient, "Ship.Sails.Color");
	if (iSailCol >= 0 && iSailCol < SAILS_COLOR_QUANTITY) { rClient.Ship.Sails.Color = SailsColors[iSailCol].color; }
	Trace("COOP s50f: the sea ship " + wS + " has the hull " + iHullU + ", the sails " + iSailU + ", the colour " + iSailCol);
	rClient.Ship.Cannons.Type = 0;
	rClient.Ship.Upgrades.Cannons = 1;
	rClient.Ship.Crew.Quantity = sti(NCCoopSeaShip.Crew);
	rClient.Skill.Accuracy = 1;
	rClient.Skill.Cannons = 1;
	rClient.Skill.Sailing = 1;
	rClient.Skill.Defence = 1;
	rClient.Skill.Repair = 1;
	rClient.Skill.Grappling = 1;
	rClient.Ship.Pos.x = stf(NCCoopSeaShip.X);
	rClient.Ship.Pos.y = 0.0;
	rClient.Ship.Pos.z = stf(NCCoopSeaShip.Z);
	rClient.Ship.Ang.y = stf(NCCoopSeaShip.Ay);
	for (i=0; i<iNetGoodsNum; i++)
	{
		ref rGood = Net_GetGoodByIndex(i);
		string sGoodName = rGood.Name;
		rClient.Ship.Goods.(sGoodName) = 0;
	}
	rClient.Ship.SailState = makefloat(sti(NCCoopSeaShip.Sail)) / 100.0;		// s50x: as the host has them
	rClient.CoopRollFast = Net_GetTickCount() + 1000;		// s50x: and they get there at once (NetClient_CoopRollSpeed); s59: 1 s (4 s turned the sails of the host at once too)
	rClient.Ship.Cannons.Charge.Type = 0;
	rClient.SeaPerks = 0;
	rClient.Ship.MaxSpeedZ = 12.0;
	rClient.Ship.MaxSpeedY = 0.6;
	rClient.Ship.SP = 100.0;
	rClient.Ship.Cannons.Borts = "";
	for (i=0; i<4; i++)
	{
		aref arBorts; makearef(arBorts, rClient.Ship.Cannons.Borts);
		string sCurBort = sNetBortNames[i];
		arBorts.(sCurBort).MaxFireDistance = 1.0;
		arBorts.(sCurBort).ChargeRatio = 1.0;
		arBorts.(sCurBort).DamageRatio = 0.0;
	}
	rClient.Ship.Flares = sti(NCSea.Lights);
	rClient.Ship.Lights = sti(NCSea.Lights);
	ref rShip = Net_GetShipByIndex(iType);
	rClient.Model = rShip.Name + "1";
	NetClient_SetTrackSettings(rClient);
	rClient.CoopGame = iCoopGameNo;
	rClient.CoopReady = 0;
	rClient.CoopPolls = 0;
	Trace("COOP s50: the sea ship " + wS + " (" + rShip.Name + ", " + rClient.NickName + ", rel " + rClient.CoopSeaRel + ")");
	rClient.CoopRoll = makefloat(sti(NCCoopSeaShip.Roll)) / 50.0;		// s50h: NetClient_CoopRollSpeed
	NetClient_CoopSeaUserData(rClient);		// s50b: the rigging asks the textures of the gerald and the flag at the first frame
	NetClient_LoadCreateShip(wS);
}

// the sea goes (the host has gone ashore / to the map, a new sea): client\OnStart.c NetClient_OnEndGame without the location and
// the chat (the coop goes on)
void NetClient_CoopSeaStop()
{
	if (!bNCCoopSea) { return; }
	bNCCoopSea = false;
	iNCCoopSeaStopAt = Net_GetTickCount();
	Trace("COOP s50: the sea of the host ends here");
	bNetClientInGame = false;
	DeleteAttribute(&NCPerks, "");
	DelEventHandler("NetClient_PerkNotify", "NetClient_PerkNotify");
	NetClient_BoardTarget = -1;		// s62: the boarding from our own ship
	NetClient_BoardWasAvailable = false;
	iNCCoopPerkF = 0;
	NetClient_SailorsDelete();
	for (int i=0; i<NET_MAXCLIENTS; i++)
	{
		if (!sti(NCClients[i].Use) && !COOP_CliSlotLive(i)) { continue; }
		DeleteClass(&NCClients[i]);
		DeleteAttribute(&NCClients[i], "CoopGame");
	}
	for (int iBotSlot=NET_BOT_FIRST; iBotSlot<NET_MAXCLIENTS; iBotSlot++)
	{
		DeleteAttribute(&NCClients[iBotSlot], "Bot");
		DeleteAttribute(&NCClients[iBotSlot], "BotRemoved");
		DeleteAttribute(&NCClients[iBotSlot], "BotTex");
	}
	NetClient_DeleteWeatherEnvironment();
	NetClient_DeleteIslandEnvironment();
	NetClient_DeleteBallsEnvironment();
	NetClient_DeleteRiggingEnvironment();
	NetClient_DeleteCamerasEnvironment();
	NetClient_DeleteShipEnvironment();
	NetClient_DeleteShipLightsEnvironment();
	NetClient_DeleteFortEnvironment();
	NetClient_DeleteTimeEnvironment();
	NetClient_DeleteBattleInterface();
	NetClient_DeleteInterfaceEnvironment();
	NetClient_DeleteShipFoamEnvironment();
	NetClient_DeleteSeaCreaturesEnvironment();
	DelEventHandler("NetClient_Heartbeat", "NetClient_Heartbeat");
	iNetMusicGen = iNetMusicGen + 1;
	DelEventHandler("NetClient_RestartBattleMusic", "NetClient_RestartBattleMusic");
	DelEventHandler("NetClient_StartupSound", "NetClient_StartupSound");
	DelEventHandler("Control Activation", "NetClient_ControlActivation");
	DelEventHandler("evntGetSRollSpeed", "NetClient_CoopRollSpeed");		// s50h
	Trace("COOP s50: the sea of the host is gone here");
}

// the location of the host may come right after the end of the sea: it waits a little (the next one comes in 2 s)
bool NetClient_CoopSeaJustStopped()
{
	int iAgo = Net_GetTickCount() - iNCCoopSeaStopAt;
	if (iNCCoopSeaStopAt == 0) { return false; }
	if (iAgo >= 0 && iAgo < 500) { return true; }
	return false;
}
// s50b: the textures of a ship of the coop sea (client\OnClient.c makes them for a player at the connect, for a bot at its
// info; the ships of the coop sea have neither: client\Rigging.c read a missed attribute)
void NetClient_CoopSeaUserData(ref rClient)
{
	string sFlag = "";
	string sSail = "";
	if (CheckAttribute(rClient, "UserData.Flag")) { sFlag = rClient.UserData.Flag; }
	if (CheckAttribute(rClient, "UserData.Sail")) { sSail = rClient.UserData.Sail; }
	int iTex = 0;
	if (CheckAttribute(rClient, "UserData.Sail.Texture")) { iTex = sti(rClient.UserData.Sail.Texture); }
	if (iTex == 0)
	{
		if (sSail == "") { sSail = "_emptysail_"; rClient.UserData.Sail = sSail; }
		rClient.UserData.Sail.Texture = NFGetTexture("UserDataImages", sUserSailsPath + sSail + ".tga");
		if (!sti(rClient.UserData.Sail.Texture)) { rClient.UserData.Sail.Texture = NFGetTexture("UserDataImages", sUserSailsPath + "_emptysail_.tga"); }
	}
	iTex = 0;
	if (CheckAttribute(rClient, "UserData.Flag.Texture")) { iTex = sti(rClient.UserData.Flag.Texture); }
	if (iTex == 0)
	{
		if (sFlag == "") { sFlag = "_emptyflag_"; rClient.UserData.Flag = sFlag; }
		rClient.UserData.Flag.Texture = NFGetTexture("UserDataImages", sUserFlagsPath + sFlag + ".tga");
		if (!sti(rClient.UserData.Flag.Texture)) { rClient.UserData.Flag.Texture = NFGetTexture("UserDataImages", sUserFlagsPath + "_emptyflag_.tga"); }
	}
	iTex = 0;
	if (CheckAttribute(rClient, "UserData.Face.Texture")) { iTex = sti(rClient.UserData.Face.Texture); }
	if (iTex == 0)
	{
		if (!CheckAttribute(rClient, "UserData.Face")) { rClient.UserData.Face = "_emptyface_"; }
		rClient.UserData.Face.Texture = NFGetTexture("UserDataImages", sUserFacesPath + "_emptyface_.tga");
	}
	Trace("COOP s50b: the sea ship textures: flag <" + rClient.UserData.Flag + "> " + rClient.UserData.Flag.Texture + ", gerald <" + rClient.UserData.Sail + "> " + rClient.UserData.Sail.Texture);
}

void NetClient_CoopSeaBeat()
{
	int iGen = GetEventData();
	if (!bNCCoopSea) { return; }
	if (iGen != iNCCoopSeaGen) { return; }
	iNCCoopSeaBeats++;
	string sBeat = "COOP s50b: sea beat " + iNCCoopSeaBeats + ", time " + iClientServerTime + ", the ship of the host " + IsEntity(&NCClients[COOP_HOST_ID]);
	if (CheckAttribute(&NCClients[COOP_HOST_ID], "Ship.Pos.x"))
	{
		sBeat = sBeat + " at " + NCClients[COOP_HOST_ID].Ship.Pos.x + ", " + NCClients[COOP_HOST_ID].Ship.Pos.z;
	}
	Trace(sBeat);
	if (iNCCoopSeaBeats < 20) { PostEvent("NetClient_CoopSeaBeat", 1000, "l", iGen); }
}

// ================================================================================================
// s50p: the host is on the world map: we watch it. The map of single player (worldmap\worldmap.c, made at the start of the
// game by wdmInitWorldMap) without its encounters, storms and reloads; WorldMap.dll p61: worldMap.coopShip (ci -1 our ship
// of the map, 0.. the encounters in the order of worldMap.encounter.cur; cx, cz, cay) puts the ships where the host has them
// ================================================================================================
bool bNCCoopMap = false;
bool bNCCoopMapWant = false;
int iNCCoopMapGen = 0;
int iNCCoopMapRecvAt = 0;
int iNCCoopMapEncGen = 0;
float fNCCoopMapX = 0.0;
float fNCCoopMapZ = 0.0;
float fNCCoopMapAy = 0.0;
float fNCCoopMapVX = 0.0;
float fNCCoopMapVZ = 0.0;
bool bNCCoopMapDisp = false;		// s50x: the place we show (it goes to the place of the host smoothly)
float fNCCoopMapDX = 0.0;
float fNCCoopMapDZ = 0.0;
float fNCCoopMapDAy = 0.0;
int iNCCoopMapTickAt = 0;
object NCCoopMapE;		// the encounters of the host: "h" + his id -> cid (our id), seen, x, z

bool NetClient_CoopMapOn()
{
	return bNCCoopMap;
}

void NetClient_CoopMapState()
{
	if (sti(NCCoopState.Where) == COOP_WHERE_MAP)
	{
		if (bNCCoopMap || bNCCoopMapWant) { return; }
		bNCCoopMapWant = true;
		SetEventHandler("NetClient_CoopMapOpen", "NetClient_CoopMapOpen", 0);
		PostEvent("NetClient_CoopMapOpen", 300);
		return;
	}
	bNCCoopMapWant = false;
	if (bNCCoopMap) { NetClient_CoopMapStop(); }
}

// the sea / the location of the host go with their own messages first; the window of the coop closes
void NetClient_CoopMapOpen()
{
	if (!bNCCoopMapWant || !bNCCoop || !bNetClientConnected)
	{
		bNCCoopMapWant = false;
		DelEventHandler("NetClient_CoopMapOpen", "NetClient_CoopMapOpen");
		return;
	}
	if (bNCCoopSea || bNetLandActive) { PostEvent("NetClient_CoopMapOpen", 300); return; }
	if (sti(InterfaceStates.Launched))
	{
		Event("NCEvent_StartGame");		// net\interfaces\FindGame.c FG_CoopStartGame: the window of the coop goes
		PostEvent("NetClient_CoopMapOpen", 300);
		return;
	}
	DelEventHandler("NetClient_CoopMapOpen", "NetClient_CoopMapOpen");
	bNCCoopMapWant = false;
	NetClient_CoopMapStart();
}

void NetClient_CoopMapStart()
{
	if (bNCCoopMap) { return; }
	if (IsEntity(&worldMap)) { DeleteClass(&worldMap); }
	DeleteAttribute(&NCCoopMapE, "");
	DeleteAttribute(&worldMap, "encounters");
	worldMap.encounters = "";
	DeleteAttribute(&worldMap, "addQuestEncounters");
	worldMap.addQuestEncounters = "";
	worldMap.noenc = "true";		// worldmap_events.c: no encounters of our own
	worldMap.playerInStorm = "0";
	worldMap.playerShipX = fNCCoopMapX;
	worldMap.playerShipZ = fNCCoopMapZ;
	worldMap.playerShipAY = fNCCoopMapAy;
	wdmLockReload = true;		// worldmap_reload.c: no way to the sea of our own
	worldMap.date.monthnames.m01 = XI_ConvertString("target_month_1");
	worldMap.date.monthnames.m02 = XI_ConvertString("target_month_2");
	worldMap.date.monthnames.m03 = XI_ConvertString("target_month_3");
	worldMap.date.monthnames.m04 = XI_ConvertString("target_month_4");
	worldMap.date.monthnames.m05 = XI_ConvertString("target_month_5");
	worldMap.date.monthnames.m06 = XI_ConvertString("target_month_6");
	worldMap.date.monthnames.m07 = XI_ConvertString("target_month_7");
	worldMap.date.monthnames.m08 = XI_ConvertString("target_month_8");
	worldMap.date.monthnames.m09 = XI_ConvertString("target_month_9");
	worldMap.date.monthnames.m10 = XI_ConvertString("target_month_10");
	worldMap.date.monthnames.m11 = XI_ConvertString("target_month_11");
	worldMap.date.monthnames.m12 = XI_ConvertString("target_month_12");
	worldMap.date.font = "normal";
	CreateEntity(&worldMap, "worldmap");
	worldMap.isLoaded = "true";
	worldMap.update = "";
	SetSchemeForMap();
	bNCCoopMap = true;
	bNCCoopMapDisp = false;		// s50x
	iNCCoopMapGen++;
	SetEventHandler("Control Activation", "NetClient_CoopMapCtl", 0);
	SetEventHandler("NetClient_CoopMapTick", "NetClient_CoopMapTick", 0);
	PostEvent("NetClient_CoopMapTick", 40, "l", iNCCoopMapGen);
	Trace("COOP s50p: the map of the host is made here at " + fNCCoopMapX + ", " + fNCCoopMapZ + " (WorldMap.dll p61 puts the ships)");
}

void NetClient_CoopMapStop()
{
	if (!bNCCoopMap) { return; }
	bNCCoopMap = false;
	iNCCoopMapGen++;
	DelEventHandler("Control Activation", "NetClient_CoopMapCtl");
	DelEventHandler("NetClient_CoopMapTick", "NetClient_CoopMapTick");
	if (IsEntity(&worldMap)) { DeleteClass(&worldMap); }
	worldMap.isLoaded = "false";
	DeleteAttribute(&worldMap, "encounters");
	worldMap.encounters = "";
	DeleteAttribute(&NCCoopMapE, "");
	ResetSoundScheme();
	Trace("COOP s50p: the map of the host ends here");
}

void NetClient_CoopMapCtl()
{
	string sCtl = GetEventData();
	if (!bNCCoopMap) { return; }
	if (sCtl == "IExit_F2" || sCtl == "toplist" || sCtl == "Interface") { NetClient_CoopF2Key(sCtl); return; }		// s54
	if (sti(InterfaceStates.Launched)) { return; }
	if (sCtl == "Net_Menu" || sCtl == "MainMenu" || sCtl == "WMapCancel") { LaunchNetMenu(); }
}

// our ship of the map goes where the host has his (his speed between his messages)
void NetClient_CoopMapTick()
{
	int iGen = GetEventData();
	if (iGen != iNCCoopMapGen || !bNCCoopMap) { return; }
	if (!bNCCoop || !bNetClientConnected) { NetClient_CoopMapStop(); return; }
	int iDt = Net_GetTickCount() - iNCCoopMapRecvAt;
	if (iDt < 0) { iDt = 0; }
	if (iDt > 300) { iDt = 300; }
	float fT = makefloat(iDt);
	NetClient_CoopMapSmooth(fNCCoopMapX + fNCCoopMapVX * fT, fNCCoopMapZ + fNCCoopMapVZ * fT, fNCCoopMapAy);
	NetClient_CoopMapEncTick();		// s64: the other ships of the map go smoothly too
	PostEvent("NetClient_CoopMapTick", 10, "l", iGen);		// s50x: every frame (was 40 ms)
}

// s50x: the ship of the map goes to the place of the host smoothly (no jump at his messages), its angle too
void NetClient_CoopMapSmooth(float fTX, float fTZ, float fTAy)
{
	int iNow = Net_GetTickCount();
	int iFrm = iNow - iNCCoopMapTickAt;
	iNCCoopMapTickAt = iNow;
	if (iFrm < 1) { iFrm = 1; }
	float fDX = fTX - fNCCoopMapDX;
	float fDZ = fTZ - fNCCoopMapDZ;
	bool bSnap = !bNCCoopMapDisp;
	if (fDX * fDX + fDZ * fDZ > 400.0) { bSnap = true; }
	if (bSnap)
	{
		fNCCoopMapDX = fTX;
		fNCCoopMapDZ = fTZ;
		fNCCoopMapDAy = fTAy;
		bNCCoopMapDisp = true;
	}
	else
	{
		float fK = makefloat(iFrm) / 120.0;
		if (fK > 1.0) { fK = 1.0; }
		fNCCoopMapDX = fNCCoopMapDX + fDX * fK;
		fNCCoopMapDZ = fNCCoopMapDZ + fDZ * fK;
		float fA = fTAy - fNCCoopMapDAy;
		while (fA > PI) { fA = fA - PIm2; }
		while (fA < -PI) { fA = fA + PIm2; }
		fNCCoopMapDAy = fNCCoopMapDAy + fA * fK;
	}
	NetClient_CoopMapPut(-1, fNCCoopMapDX, fNCCoopMapDZ, fNCCoopMapDAy);
}

void NetClient_CoopMapPut(int iCi, float fX, float fZ, float fAy)
{
	if (!IsEntity(&worldMap)) { return; }
	worldMap.coopShip.ci = iCi;
	worldMap.coopShip.cx = fX;
	worldMap.coopShip.cz = fZ;
	worldMap.coopShip.cay = fAy;
	worldMap.coopShip = iCi;		// WorldMap.dll p61 reads the place now
}

void NetClient_CoopMapPos(int iMsg)
{
	float fX = NMGetFloat(iMsg);
	float fZ = NMGetFloat(iMsg);
	float fAy = NMGetFloat(iMsg);
	int iHour = NMGetByte(iMsg);
	int iMin = NMGetByte(iMsg);
	int iDay = NMGetByte(iMsg);
	int iMonth = NMGetByte(iMsg);
	int iYear = NMGetWord(iMsg);
	int iNow = Net_GetTickCount();
	int iDt = iNow - iNCCoopMapRecvAt;
	float fOVX = fNCCoopMapVX;
	float fOVZ = fNCCoopMapVZ;
	fNCCoopMapVX = 0.0;
	fNCCoopMapVZ = 0.0;
	if (iDt >= 20 && iDt <= 1000)
	{
		float fDX = fX - fNCCoopMapX;
		float fDZ = fZ - fNCCoopMapZ;
		if (fDX * fDX + fDZ * fDZ < 400.0)		// no jump of a new map
		{
			fNCCoopMapVX = (fOVX + fDX / makefloat(iDt)) * 0.5;		// s50x: the mean of two (the messages come unevenly)
			fNCCoopMapVZ = (fOVZ + fDZ / makefloat(iDt)) * 0.5;
		}
	}
	fNCCoopMapX = fX;
	fNCCoopMapZ = fZ;
	fNCCoopMapAy = fAy;
	iNCCoopMapRecvAt = iNow;
	if (!bNCCoopMap)
	{
		worldMap.date.hour = iHour;
		worldMap.date.min = iMin;
		worldMap.date.day = iDay;
		worldMap.date.month = iMonth;
		worldMap.date.year = iYear;
		return;
	}
	if (!bNCCoopMapDisp) { NetClient_CoopMapPut(-1, fX, fZ, fAy); }		// s50x: else the tick goes there smoothly
}

// the encounters of the host: ours are made (a merchant on his course) / put to his places / go away (needDelete)
void NetClient_CoopMapEnc(int iMsg)
{
	int i, j;
	string sK, sH, sCid;
	object oIn;
	int iN = NMGetByte(iMsg);
	for (i=0; i<iN; i++)
	{
		sK = "e" + i;
		oIn.(sK).id = NMGetString(iMsg);
		oIn.(sK).m = NMGetString(iMsg);
		oIn.(sK).x = NMGetFloat(iMsg);
		oIn.(sK).z = NMGetFloat(iMsg);
		oIn.(sK).ay = NMGetFloat(iMsg);
	}
	int iNCSt = NMGetByte(iMsg);		// s67: the storms of the host
	float fNCStT = NMGetFloat(iMsg);
	if (!bNCCoopMap) { return; }
	if (!IsEntity(&worldMap)) { return; }
	NetClient_CoopMapStorm(iNCSt, fNCStT);		// s67
	iNCCoopMapEncGen++;
	if (iNCCoopMapEncGen > 30000) { iNCCoopMapEncGen = 1; }
	// our encounters now: their index of worldMap.encounter.cur by our id
	object oCur;
	int iNum = 0;
	if (CheckAttribute(&worldMap, "encounter.num")) { iNum = sti(worldMap.encounter.num); }
	for (j=0; j<iNum; j++)
	{
		worldMap.encounter.cur = j;
		if (sti(worldMap.encounter.cur) != j) { continue; }
		if (!CheckAttribute(&worldMap, "encounter.id")) { continue; }
		sCid = worldMap.encounter.id;
		if (sCid == "") { continue; }
		oCur.(sCid) = j;
	}
	for (i=0; i<iN; i++)
	{
		sK = "e" + i;
		sH = "h" + oIn.(sK).id;
		float fX = stf(oIn.(sK).x);
		float fZ = stf(oIn.(sK).z);
		float fAy = stf(oIn.(sK).ay);
		bool bHave = false;
		if (CheckAttribute(&NCCoopMapE, sH))
		{
			sCid = NCCoopMapE.(sH).cid;
			if (CheckAttribute(&oCur, sCid)) { bHave = true; }
		}
		if (bHave)
		{
			NetClient_CoopMapEncIn(sH, sti(oCur.(sCid)), fX, fZ, fAy);		// s64: smoothly (NetClient_CoopMapEncTick)
			NCCoopMapE.(sH).x = fX;
			NCCoopMapE.(sH).z = fZ;
			NCCoopMapE.(sH).seen = iNCCoopMapEncGen;
			continue;
		}
		// s63: one made a moment ago is not in the list of the map yet: it was made again and again (5 ships for one)
		if (CheckAttribute(&NCCoopMapE, sH + ".made"))
		{
			if (Net_GetTickCount() - sti(NCCoopMapE.(sH).made) < 3000)
			{
				NCCoopMapE.(sH).seen = iNCCoopMapEncGen;
				continue;
			}
			string sOldE = "encounters." + NCCoopMapE.(sH).cid;
			if (CheckAttribute(&worldMap, sOldE)) { worldMap.(sOldE).needDelete = "1"; worldMap.deleteUpdate = ""; }
		}
		// a new one: a merchant from his place along his course (the course comes with his next places)
		float fGX = fX + sin(fAy) * 1000.0;
		float fGZ = fZ + cos(fAy) * 1000.0;
		bool bMade = SendMessage(&worldMap, "lsffffff", MSG_WORLDMAP_CREATEENC_MER_XZ, oIn.(sK).m, fX, fZ, fGX, fGZ, 1.0, 1000000.0);
		if (!bMade) { continue; }
		if (!CheckAttribute(&worldMap, "EncounterID1")) { continue; }
		NCCoopMapE.(sH).cid = worldMap.EncounterID1;
		NCCoopMapE.(sH).made = Net_GetTickCount();		// s63
		NCCoopMapE.(sH).x = fX;
		NCCoopMapE.(sH).z = fZ;
		NCCoopMapE.(sH).seen = iNCCoopMapEncGen;
		Trace("COOP s50p: the encounter " + oIn.(sK).id + " of the host (" + oIn.(sK).m + ") is our " + worldMap.EncounterID1);
	}
	// the ones he has no more
	object oDel;
	int iDel = 0;
	aref aE;
	makearef(aE, NCCoopMapE);
	int iE = GetAttributesNum(aE);
	for (j=0; j<iE; j++)
	{
		aref aOne = GetAttributeN(aE, j);
		if (sti(aOne.seen) == iNCCoopMapEncGen) { continue; }
		sK = "d" + iDel;
		oDel.(sK) = GetAttributeName(aOne);
		iDel++;
	}
	for (j=0; j<iDel; j++)
	{
		sK = "d" + j;
		sH = oDel.(sK);
		sCid = NCCoopMapE.(sH).cid;
		string sNd = "encounters." + sCid;
		if (CheckAttribute(&worldMap, sNd)) { worldMap.(sNd).needDelete = "1"; }
		DeleteAttribute(&NCCoopMapE, sH);
	}
	if (iDel > 0) { worldMap.deleteUpdate = ""; }
}

// s50s (stage 5b): our officer commands a companion ship of the host: the cameras go to it (our helm, sails and fire drive it
// on the host: net\coop\CoopHostSea.c CoopSea_OwnCtl), 255 = none: the ship of the host again
void NetClient_CoopSeaOwn(int iMsg)
{
	int iGen = NMGetWord(iMsg);
	int wS = NMGetByte(iMsg);
	if (!bNCCoopSea) { return; }
	if (iGen != iNCCoopSeaGen) { return; }
	int wOwn = -1;
	if (wS > COOP_HOST_ID && wS < NET_MAXCLIENTS) { wOwn = wS; }
	if (wOwn == iNCCoopOwn) { return; }
	if (wOwn >= 0)
	{
		if (!IsEntity(&NCClients[wOwn])) { return; }		// its ship is not made yet: the next one (every 3 s)
		int wBIOld = NetBI_MainID();		// s50y
		iNCCoopOwn = wOwn;
		NetClient_CoopBIMain(wBIOld);
		NetClient_CamerasSetNetID(wOwn);
		NetClient_SetShipCameraOn();
		Log_Info("Кооп: вы капитан своего корабля (руль, паруса и огонь ваши)");
		Trace("COOP s50s: our ship is the slot " + wOwn);
		return;
	}
	int wBIWas = NetBI_MainID();		// s50y
	iNCCoopOwn = -1;
	NetClient_CoopBIMain(wBIWas);
	NetClient_CamerasSetNetID(COOP_HOST_ID);
	NetClient_SetShipCameraOn();
	Log_Info("Кооп: вы снова на корабле хоста");
	Trace("COOP s50s: no ship of ours, the cameras are on the host");
}

// s50u: a list of the things in parts of 100 letters (only when there is one)
void NetClient_CoopSendItemList(int iKind, string sL)
{
	int iLen = strlen(sL);
	int iPos = 0;
	while (iPos < iLen)
	{
		int iEnd = iPos + 99;
		if (iEnd > iLen - 1) { iEnd = iLen - 1; }
		int iSMsg = NetClient_CoopNewMsg(NSC_COOP_ITEMS);
		NMAddByte(iSMsg, iKind);
		NMAddString(iSMsg, strcut(sL, iPos, iEnd), 100);
		int iLast = 0;
		if (iEnd >= iLen - 1) { iLast = 1; }
		NMAddByte(iSMsg, iLast);
		NetClient_CoopSend(iSMsg);
		iPos = iEnd + 1;
	}
}

// ================================================================================================
// s50v: a bort of the ship we watch is loaded (net\coop\CoopHostSea.c CoopSea_OnBort)
void NetClient_CoopSeaBort(int iMsg)
{
	int iGen = NMGetWord(iMsg);
	int iB = NMGetByte(iMsg);
	if (!bNCCoopSea) { return; }
	if (iGen != iNCCoopSeaGen) { return; }
	if (iB == 0) { PlaySound("interface\_GunReadyL.wav"); Log_Info("Левый борт заряжен"); }
	if (iB == 1) { PlaySound("interface\_GunReadyR.wav"); Log_Info("Правый борт заряжен"); }
}

// s50v: the fort of the island of the host (the host sends no fort: the balls and the cannons of it are his). Its model as
// single player makes it (sea_ai\AIFort.c Fort_Login), in the island as the light of the lighthouse (client\Island.c)
void NetClient_CoopFort(string sIsl)
{
	DeleteAttribute(&NCCoopFortPts, "");		// s63
	NCCoopFortPts.n = 0;
	if (!IsEntity(&NCIsland)) { return; }
	int iI = FindIsland(sIsl);
	if (iI < 0) { return; }
	aref arR;
	makearef(arR, Islands[iI].reload);
	int n = GetAttributesNum(arR);
	for (int k=0; k<n; k++)
	{
		aref arL = GetAttributeN(arR, k);
		if (!CheckAttribute(arL, "fort.model")) { continue; }
		if (arL.fort.model == "") { continue; }
		string sPath = Islands[iI].filespath.models + "\" + arL.fort.model;
		if (IsEntity(&NCFortModel)) { DeleteClass(&NCFortModel); }
		CreateEntity(&NCFortModel, "MODELR");
		NCFortModel.CoopPath = sPath;
		SetTexturePath(0, Islands[iI].filespath.models + "\");
		SendMessage(&NCFortModel, "ls", MSG_MODEL_SET_LIGHT_PATH, NetClient_WhrGetLightingPath());
		SendMessage(&NCFortModel, "ls", MSG_MODEL_LOAD_GEO, sPath);
		SendMessage(&NCIsland, "li", MSG_ISLAND_ADD_FORT, &NCFortModel);
		LayerAddObject("fort_cannon_trace", &NCFortModel, 1);
		SetTexturePath(0, "");
		Trace("COOP s50v: the fort of " + sIsl + " is seen: " + sPath);
		NetClient_CoopFortPtsSet(sIsl);		// s63
		return;
	}
}

// s50v: the value of a key of a list "key=value,key=value" (the things of the coop profile)
string NetClient_CoopListGet(string sL, string sKey)
{
	string sF = "," + sL + ",";
	string sP = "," + sKey + "=";
	int iAt = findSubStr(sF, sP, 0);
	if (iAt < 0) { return ""; }
	int iFrom = iAt + strlen(sP);
	int iEnd = findSubStr(sF, ",", iFrom);
	if (iEnd <= iFrom) { return ""; }
	return strcut(sF, iFrom, iEnd - 1);
}

// s50v: in a coop game the blade and the gun of our hero are the ones of the officer in the save of the host (the coop
// profile, NSC_COOP_HITEMS), not of the net profile: the loadout takes them (net\Land.c NetLand_LoInit / NetLand_LoApply)
// and keeps the net ones to give them back after the coop game (CoopKeepB / CoopKeepG); the net profile is not saved meanwhile
bool NetClient_CoopLoFromProf()
{
	if (!bNCCoop) { return false; }
	string sNick = NetClient_CoopNick();
	NetClient_CoopLoadProf();
	if (!CheckAttribute(&NCCoopProf, sNick + ".Equip")) { return false; }
	string sEq = NCCoopProf.(sNick).Equip;
	string sB = NetClient_CoopListGet(sEq, "blade");
	string sG = NetClient_CoopListGet(sEq, "gun");
	if (sB != "") { if (GetItemIndex(sB) < 0) { sB = ""; } }
	if (sG != "") { if (GetItemIndex(sG) < 0) { sG = ""; } }
	if (!CheckAttribute(&oNetLandLo, "CoopLo"))
	{
		oNetLandLo.CoopLo = 1;
		oNetLandLo.CoopKeepB = "";
		oNetLandLo.CoopKeepG = "";
		if (CheckAttribute(&oNetLandLo, "Blade")) { oNetLandLo.CoopKeepB = oNetLandLo.Blade; }
		if (CheckAttribute(&oNetLandLo, "Gun")) { oNetLandLo.CoopKeepG = oNetLandLo.Gun; }
		oNetLandLo.CoopKeepA = "";		// s50z
		if (CheckAttribute(&oNetLandLo, "Armor")) { oNetLandLo.CoopKeepA = oNetLandLo.Armor; }
	}
	if (sB == "") { sB = "unarmed"; }		// s50x: no blade on the officer of the host = the fists (not the blade of the net profile)
	oNetLandLo.Blade = sB;
	oNetLandLo.Gun = sG;
	string sA = NetClient_CoopListGet(sEq, "cirass");		// s50z: the cuirass of the officer (its model, its damage)
	if (sA != "") { if (GetItemIndex(sA) < 0) { sA = ""; } }
	oNetLandLo.Armor = sA;
	return true;
}

// the net loadout again after a coop game (net\Land.c NetLand_LoInit)
void NetClient_CoopLoBack()
{
	if (!CheckAttribute(&oNetLandLo, "CoopLo")) { return; }
	if (bNCCoop) { return; }
	oNetLandLo.Blade = oNetLandLo.CoopKeepB;
	oNetLandLo.Gun = oNetLandLo.CoopKeepG;
	if (CheckAttribute(&oNetLandLo, "CoopKeepA")) { oNetLandLo.Armor = oNetLandLo.CoopKeepA; }		// s50z
	DeleteAttribute(&oNetLandLo, "CoopLo");
	DeleteAttribute(&oNetLandLo, "CoopKeepB");
	DeleteAttribute(&oNetLandLo, "CoopKeepG");
	DeleteAttribute(&oNetLandLo, "CoopKeepA");
	Trace("COOP s50v: the net loadout is back after the coop game");
}

// the things of the officer have changed on the host: our hero in the location wears them (as net\Land.c NetLand_LoApply,
// without the price of the net loadout) and the host gets the loadout again
void NetClient_CoopLoWear()
{
	if (!NetClient_CoopLoFromProf()) { return; }
	Trace("COOP s50v: our hero wears the things of the officer: blade <" + oNetLandLo.Blade + "> gun <" + oNetLandLo.Gun + ">");
	if (!bNetLandActive) { return; }
	if (bNetLandDead) { return; }
	ref mc = GetMainCharacter();
	DeleteAttribute(&NCClients[wClientID], "LandModel");
	string sNewModel = NetLand_ModelFor(wClientID);
	// s87: the host sends the things again when only the bullets / the potions changed (a shot): the same blade, gun, cuirass
	// and skin take the kit only (the gun put on anew had its full charge again 1.5 s later: no reload of the musket)
	string sWearKey = oNetLandLo.Blade + "|" + oNetLandLo.Gun + "|" + oNetLandLo.Armor + "|" + sNewModel;
	if (CheckAttribute(mc, "CoopWearKey"))
	{
		if (mc.CoopWearKey == sWearKey && NetLand_SkinOf(mc) == sNewModel)
		{
			NetClient_CoopKitSync(mc);
			return;
		}
	}
	mc.CoopWearKey = sWearKey;
	if (NetLand_SkinOf(mc) != sNewModel)
	{
		mc.model = sNewModel;
		mc.model.animation = NetLand_ModelAnim(sNewModel);
		mc.model.height = NetLand_ModelHeight(sNewModel);
		mc.sex = NetLand_ModelSex(sNewModel);
		Characters_RefreshModel(mc);
	}
	aref lo;
	makearef(lo, oNetLandLo);
	NetLand_ApplyLo(mc, lo, true, false);
	NetLand_SendLoadout();
	PostEvent("NetClient_CoopBeltFix", 300);		// s87: no musket now: the sabre and the pistol to the belt (out of the fight)
	PostEvent("NetClient_CoopBeltFix", 1600);
}

// s87: the kit counts of the officer on the host (no new equipment): the used potions go first
void NetClient_CoopKitSync(ref chr)
{
	NetClient_CoopKitTick();
	string sNick = NetClient_CoopNick();
	if (!CheckAttribute(&NCCoopProf, sNick + ".Items")) { return; }
	object oL;
	aref arL;
	makearef(arL, oL);
	NetClient_CoopParseList(NCCoopProf.(sNick).Items, arL);
	aref arK;
	makearef(arK, NCCoopKit);
	int iKn = GetAttributesNum(arK);
	int i;
	string sId;
	for (i=0; i<iKn; i++)
	{
		sId = GetAttributeName(GetAttributeN(arK, i));
		if (!CheckAttribute(arL, sId)) { TakeNItems(chr, sId, -GetCharacterItem(chr, sId)); NCCoopKit.(sId) = 0; }
	}
	int iN = GetAttributesNum(arL);
	aref arI;
	int iQ;
	for (i=0; i<iN; i++)
	{
		arI = GetAttributeN(arL, i);
		sId = GetAttributeName(arI);
		if (!NetClient_CoopKitItem(sId)) { continue; }
		if (GetItemIndex(sId) < 0) { continue; }
		iQ = sti(GetAttributeValue(arI));
		if (iQ < 0) { iQ = 0; }
		TakeNItems(chr, sId, iQ - GetCharacterItem(chr, sId));
		NCCoopKit.(sId) = GetCharacterItem(chr, sId);
	}
}

// s87: after a new loadout without the musket the new model showed the sabre / the pistol in the hand (out of the fight)
void NetClient_CoopBeltFix()
{
	if (!bNetLandActive || bNetLandDead) { return; }
	ref mc = GetMainCharacter();
	if (!IsEntity(mc)) { return; }
	if (CheckAttribute(mc, "model.animation")) { if (mc.model.animation == "mushketer") { return; } }
	if (SendMessage(mc, "ls", MSG_CHARACTER_EX_MSG, "IsFightMode") != 0) { return; }
	SendMessage(mc, "lsl", MSG_CHARACTER_EX_MSG, "GunBelt", 100);
	SendMessage(mc, "lsl", MSG_CHARACTER_EX_MSG, "GunBelt", 1);
}

// ================================================================================================
// s50y: the sea interface at the sea of the host (net\interfaces\battleinterface\BattleInterface.c: NetBI_MainID is the ship
// of the host or our own one). The net game makes it when our own ship loads (client\OnClient.c NetClient_Load): it never
// loads here. The host sends the borts, the charge and the ammunition of the main ship (NSC_COOP_SEAHUD)
// ================================================================================================
void NetClient_CoopBIMake()
{
	NetClient_CreateBattleInterface();
	TelescopeInitParameters(&Telescope);		// s51: the spyglass of the officer (bNCCoopSea is on now)
	for (int i=COOP_HOST_ID; i<NET_MAXCLIENTS; i++)
	{
		if (!IsEntity(&NCClients[i])) { continue; }
		NetBI_CreateShipPrivate(i);
	}
	RefreshBattleInterface();
	Trace("COOP s50y: the sea interface of the host's sea is made (main ship " + NetBI_MainID() + ")");
}

// our ship of the interface has changed (net\interfaces\battleinterface\BattleInterface.c NetBI_CoopMain)
void NetClient_CoopBIMain(int wOld)
{
	NetBI_CoopMain(wOld);
}

// the main ship of the sea interface (NetBI_MainID): our own one of 5b, else the ship of the host
int NetClient_CoopBIShip()
{
	if (iNCCoopOwn >= 0) { return iNCCoopOwn; }
	return COOP_HOST_ID;
}

bool NetClient_CoopOwnOn()
{
	return iNCCoopOwn >= 0;
}

int iNCCoopHudLog = 0;

void NetClient_CoopSeaHud(int iMsg)
{
	int iGen = NMGetWord(iMsg);
	int wS = NMGetByte(iMsg);
	int iCh = NMGetByte(iMsg);
	int iD0 = NMGetWord(iMsg);
	int iC0 = NMGetByte(iMsg);
	int iM0 = NMGetByte(iMsg);
	int iD1 = NMGetWord(iMsg);
	int iC1 = NMGetByte(iMsg);
	int iM1 = NMGetByte(iMsg);
	int iD2 = NMGetWord(iMsg);
	int iC2 = NMGetByte(iMsg);
	int iM2 = NMGetByte(iMsg);
	int iD3 = NMGetWord(iMsg);
	int iC3 = NMGetByte(iMsg);
	int iM3 = NMGetByte(iMsg);
	int iBalls = NMGetWord(iMsg);
	int iGrapes = NMGetWord(iMsg);
	int iKnip = NMGetWord(iMsg);
	int iBombs = NMGetWord(iMsg);
	int iWindS = NMGetWord(iMsg);		// s51: the wind of the host (hundredths, angle in 1/10000 rad)
	int iWindA = NMGetWord(iMsg);
	int iPerkF = NMGetByte(iMsg);		// s62: the active perks of our own ship ready on the host
	int iBortM = NMGetByte(iMsg);		// s63: the borts with cannons of the ship we fire from
	if (bNCCoopSea) { iNCCoopPerkF = iPerkF; iNCCoopBortM = iBortM; }
	if (!bNCCoopSea) { return; }
	NetClient_CoopWind(makefloat(iWindS) / 100.0, makefloat(iWindA) / 10000.0);
	if (iGen != iNCCoopSeaGen) { return; }
	if (wS < COOP_HOST_ID || wS >= NET_MAXCLIENTS) { return; }
	ref rC = NetClient_GetClient(wS);
	rC.Ship.Cannons.Charge.Type = iCh;
	rC.Ship.Cannons.Borts.cannonl.MaxFireDistance = iD0;
	rC.Ship.Cannons.Borts.cannonl.ChargeRatio = makefloat(iC0) / 255.0;
	rC.Ship.Cannons.Borts.cannonl.DamageRatio = makefloat(iM0) / 255.0;
	rC.Ship.Cannons.Borts.cannonr.MaxFireDistance = iD1;
	rC.Ship.Cannons.Borts.cannonr.ChargeRatio = makefloat(iC1) / 255.0;
	rC.Ship.Cannons.Borts.cannonr.DamageRatio = makefloat(iM1) / 255.0;
	rC.Ship.Cannons.Borts.cannonf.MaxFireDistance = iD2;
	rC.Ship.Cannons.Borts.cannonf.ChargeRatio = makefloat(iC2) / 255.0;
	rC.Ship.Cannons.Borts.cannonf.DamageRatio = makefloat(iM2) / 255.0;
	rC.Ship.Cannons.Borts.cannonb.MaxFireDistance = iD3;
	rC.Ship.Cannons.Borts.cannonb.ChargeRatio = makefloat(iC3) / 255.0;
	rC.Ship.Cannons.Borts.cannonb.DamageRatio = makefloat(iM3) / 255.0;
	rC.Ship.Goods.Balls = iBalls;
	rC.Ship.Goods.Grapes = iGrapes;
	rC.Ship.Goods.Knippels = iKnip;
	rC.Ship.Goods.Bombs = iBombs;
	if (iNCCoopHudLog < 3)
	{
		iNCCoopHudLog++;
		Trace("COOP s50y: the sea interface data of the slot " + wS + ": charge " + iCh + ", borts " + iC0 + "/" + iC1 + "/" + iC2 + "/" + iC3 + ", balls " + iBalls);
	}
}

// s51: the wind of the sea of the host (it changes there; it came once at the start of the sea before)
void NetClient_CoopWind(float fS, float fA)
{
	fClientWeatherSpeed = fS;
	fClientWeatherAngle = fA;
	NCWeather.WindSpeed = fS;
	NCWeather.WindAngle = fA;
	Weather.Wind.Speed = fS;
	Weather.Wind.Angle = fA;
}

// ================================================================================================
// s51: the kit of our hero in a coop game: the bullets, the powder and the potions of the officer of the host (the items list
// of the coop profile; net\Land.c NetLand_ApplyLo). A potion used here (the key, a revive) is taken from the officer on the host
// (NSC_COOP_ITEMACT 4); NCCoopKit keeps what our hero had of each potion
// ================================================================================================
object NCCoopKit;

bool NetClient_CoopKitItem(string sId)
{
	if (sId == "bullet") { return true; }
	if (sId == "GunPowder") { return true; }
	if (findSubStr(sId, "potion", 0) == 0) { return true; }
	return false;
}

void NetClient_CoopHeroKit(ref chr)
{
	DeleteAttribute(&NCCoopKit, "");
	string sNick = NetClient_CoopNick();
	if (!CheckAttribute(&NCCoopProf, sNick + ".Items")) { return; }
	object oL;
	aref arL;
	makearef(arL, oL);
	NetClient_CoopParseList(NCCoopProf.(sNick).Items, arL);
	int iN = GetAttributesNum(arL);
	string sGot = "";
	aref arI;
	string sId;
	int iQ;
	for (int i=0; i<iN; i++)
	{
		arI = GetAttributeN(arL, i);
		sId = GetAttributeName(arI);
		if (!NetClient_CoopKitItem(sId)) { continue; }
		if (GetItemIndex(sId) < 0) { continue; }
		iQ = sti(GetAttributeValue(arI));
		if (iQ < 1) { continue; }
		TakeNItems(chr, sId, iQ);
		NCCoopKit.(sId) = GetCharacterItem(chr, sId);
		sGot = sGot + " " + sId + "=" + iQ;
	}
	Trace("COOP s51: our hero has the kit of the officer:" + sGot);
}

// once a second: the potions our hero has used go to the host
void NetClient_CoopKitTick()
{
	if (!bNetLandActive) { return; }
	if (bNetLandDead) { return; }
	ref mc = GetMainCharacter();
	aref arK;
	makearef(arK, NCCoopKit);
	int iN = GetAttributesNum(arK);
	aref arI;
	string sId;
	int iWas, iNow;
	for (int i=0; i<iN; i++)
	{
		arI = GetAttributeN(arK, i);
		sId = GetAttributeName(arI);
		if (findSubStr(sId, "potion", 0) != 0) { continue; }
		iWas = sti(GetAttributeValue(arI));
		iNow = GetCharacterItem(mc, sId);
		if (iNow < iWas) { NetClient_CoopItemAct(4, sId, iWas - iNow); }
		NCCoopKit.(sId) = iNow;
	}
}

// s51: the spyglass of our officer at the sea of the host (battle_interface\ispyglass.c, sea_ai\Telescope.c, the net
// interfaces\battleinterface\BattleInterface.c Net_SpyGlassShow): its zoom and its data as in single player, none = no telescope
bool NetClient_CoopSpyOn()
{
	if (!bNCCoop) { return false; }
	return bNCCoopSea;
}

string NetClient_CoopSpyId()
{
	string sNick = NetClient_CoopNick();
	if (!CheckAttribute(&NCCoopProf, sNick + ".Equip")) { return ""; }
	string sS = NetClient_CoopListGet(NCCoopProf.(sNick).Equip, "spyglass");
	if (sS == "") { return ""; }
	if (GetItemIndex(sS) < 0) { return ""; }
	return sS;
}

// ================================================================================================
// s50z: the items of our officer (F2 at the location of the host: net\Land.c NetLand_OpenLoadoutKey). The window
// net\interfaces\CoopItems.c shows NCCoopIt, the things of the coop profile (the host sends them: NSC_COOP_HITEMS)
// ================================================================================================
void NetClient_CoopItemsOpen()
{
	if (!bNCCoop) { return; }
	if (sti(InterfaceStates.Launched)) { return; }
	if (bNetLandDead) { return; }
	NetClient_CoopItemsFill();
	NetClient_CoopF2Reg();		// s52: its top buttons open the other pages
	iNCCoopF2Last = 0;
	Interfaces[INTERFACE_NET_DUMP].SectionName = "GPK\net\interfaces\CoopItems.c";
	Interfaces[INTERFACE_NET_DUMP].IniFile = "RESOURCE\INI\INTERFACES\Net\CoopItems.ini";
	if (procInterfacePrepare(INTERFACE_NET_DUMP))
	{
		nPrevInterface = -1;
		CurrentInterface = INTERFACE_NET_DUMP;
		InitInterface(Interfaces[CurrentInterface].IniFile);
		NetLand_KeepSceneBehind();
	}
	Trace("COOP s50z: the items window of the officer is open");
}

void NetClient_CoopItemsShown(bool bOn)
{
	bNCCoopItWnd = bOn;
}

// a list "a=b,c=d" into the attributes of an object (as net\coop\CoopHost.c CoopHost_ParseList)
void NetClient_CoopParseList(string sL, aref arTo)
{
	int iLen = strlen(sL);
	int iPos = 0;
	while (iPos < iLen)
	{
		int iC = findSubStr(sL, ",", iPos);
		if (iC < 0) { iC = iLen; }
		if (iC > iPos)
		{
			string sT = strcut(sL, iPos, iC - 1);
			int iE = findSubStr(sT, "=", 0);
			int iTL = strlen(sT);
			if (iE > 0)
			{
				if (iE < iTL - 1)
				{
					string sK = strcut(sT, 0, iE - 1);
					arTo.(sK) = strcut(sT, iE + 1, iTL - 1);
				}
			}
		}
		iPos = iC + 1;
	}
}

void NetClient_CoopItemsFill()
{
	string sNick = NetClient_CoopNick();
	NetClient_CoopLoadProf();
	DeleteAttribute(&NCCoopIt, "");
	NCCoopIt.items = "";
	NCCoopIt.equip = "";
	NCCoopIt.money = 0;
	NCCoopIt.name = sNick;
	string sIt = "";
	string sEq = "";
	if (CheckAttribute(&NCCoopProf, sNick + ".Items")) { sIt = NCCoopProf.(sNick).Items; }
	if (CheckAttribute(&NCCoopProf, sNick + ".Equip")) { sEq = NCCoopProf.(sNick).Equip; }
	object oL;
	object oE;
	aref arL;
	aref arE;
	aref arA;
	makearef(arL, oL);
	makearef(arE, oE);
	NetClient_CoopParseList(sIt, arL);
	NetClient_CoopParseList(sEq, arE);
	int i, q;
	string sK, sV;
	int n = GetAttributesNum(arL);
	for (i=0; i<n; i++)
	{
		arA = GetAttributeN(arL, i);
		sK = GetAttributeName(arA);
		q = sti(GetAttributeValue(arA));
		if (sK == "$") { NCCoopIt.money = q; continue; }
		if (q <= 0) { continue; }
		if (GetItemIndex(sK) < 0) { continue; }
		NCCoopIt.items.(sK) = q;
	}
	n = GetAttributesNum(arE);
	for (i=0; i<n; i++)
	{
		arA = GetAttributeN(arE, i);
		sK = GetAttributeName(arA);
		sV = GetAttributeValue(arA);
		if (!CheckAttribute(&NCCoopIt, "items." + sV)) { continue; }
		NCCoopIt.equip.(sK) = sV;
	}
}

float NetClient_CoopItemsWeight()
{
	float fW = 0.0;
	aref arI;
	aref arA;
	makearef(arI, NCCoopIt.items);
	int n = GetAttributesNum(arI);
	for (int i=0; i<n; i++)
	{
		arA = GetAttributeN(arI, i);
		int k = GetItemIndex(GetAttributeName(arA));
		if (k < 0) { continue; }
		if (!CheckAttribute(&Items[k], "Weight")) { continue; }
		fW = fW + stf(Items[k].Weight) * sti(GetAttributeValue(arA));
	}
	return fW;
}

// the window asks the host: 1 wear, 2 take off, 3 give him iQ of them
void NetClient_CoopItemAct(int iAct, string sId, int iQ)
{
	if (!bNCCoop || !bNetClientConnected) { return; }
	int iSMsg = NetClient_CoopNewMsg(NSC_COOP_ITEMACT);
	NMAddByte(iSMsg, iAct);
	NMAddString(iSMsg, sId, 24);
	NMAddWord(iSMsg, iQ);
	NetClient_CoopSend(iSMsg);
	Trace("COOP s50z: the item act " + iAct + " of " + sId + " x" + iQ + " goes to the host");
}

// ================================================================================================
// s52: the F2 pages of the officer (net\interfaces\CoopInfo.c): the character with his perks, the ship, the journal, the
// nations, the trade book. The host writes a page as records "path=value~" (net\coop\CoopHost.c CoopPg_*): NCCoopPg.p<page>
// ================================================================================================
void NetClient_CoopF2Open()
{
	if (iNCCoopF2Last >= 1) { NetClient_CoopInfoOpen(iNCCoopF2Last); return; }
	NetClient_CoopItemsOpen();
}

// s54: the F2 key of a coop officer (land, sea, world map): the key comes as two controls at once (IExit_F2 + toplist)
int iNCCoopF2KeyAt = 0;
void NetClient_CoopF2Key(string sCtl)
{
	int iNow = Net_GetTickCount();
	if (iNow - iNCCoopF2KeyAt < 400 && iNow >= iNCCoopF2KeyAt) { return; }
	iNCCoopF2KeyAt = iNow;
	int iLaunched = sti(InterfaceStates.Launched);
	int iDead = 0;
	if (bNetLandDead) { iDead = 1; }
	Trace("COOP s54: F2 (" + sCtl + "), launched " + iLaunched + ", dead " + iDead + ", sea " + bNCCoopSea + ", map " + bNCCoopMap);
	if (iLaunched) { return; }
	NetClient_CoopF2Open();
}

// s54: the ship of the coop sea along the deck camera (no server of the net game says it there): -1 = none. fSide = how far
// from the view ray (+1% of the distance), fMax = how far at most
int NetClient_CoopShipAlong(float fSide, float fMax)
{
	if (!bNCCoopSea) { return -1; }
	if (!CheckAttribute(&NCDeckCamera, "Pos.x") || !CheckAttribute(&NCDeckCamera, "Dir.x")) { return -1; }
	float fDX = stf(NCDeckCamera.Dir.x);
	float fDZ = stf(NCDeckCamera.Dir.z);
	float fDL = sqrt(fDX * fDX + fDZ * fDZ);
	if (fDL < 0.01) { return -1; }
	float fSlope = stf(NCDeckCamera.Dir.y) / fDL;		// s58: the view ray goes up / down by this along a metre
	fDX = fDX / fDL;
	fDZ = fDZ / fDL;
	float fPX = stf(NCDeckCamera.Pos.x);
	float fPY = stf(NCDeckCamera.Pos.y);
	float fPZ = stf(NCDeckCamera.Pos.z);
	float fRayY, fHD;
	int wMain = NetBI_MainID();
	int wBest = -1;
	float fBest = fMax;
	int i;
	float fTX, fTZ, fAlong, fAside;
	ref rT;
	for (i=COOP_HOST_ID; i<NET_MAXCLIENTS; i++)
	{
		if (i == wMain) { continue; }
		if (!COOP_CliSlotLive(i)) { continue; }
		rT = NetClient_GetClient(i);
		if (CheckAttribute(rT, "ShipGone")) { if (sti(rT.ShipGone)) { continue; } }
		if (!CheckAttribute(rT, "Ship.Pos.x")) { continue; }
		fTX = stf(rT.Ship.Pos.x) - fPX;
		fTZ = stf(rT.Ship.Pos.z) - fPZ;
		fHD = sqrt(fTX * fTX + fTZ * fTZ);
		if (fHD < 35.0) { continue; }		// s58: the ship we stand on (the deck of the host when our own ship is the main one)
		fAlong = fTX * fDX + fTZ * fDZ;
		if (fAlong < 10.0 || fAlong > fBest) { continue; }
		fAside = fTX * fDZ - fTZ * fDX;
		if (fAside < 0.0) { fAside = 0.0 - fAside; }
		if (fAside > fSide + 0.01 * fAlong) { continue; }
		fRayY = fPY + fSlope * fAlong;		// s58: the height of the view ray at the ship: the ship is seen, not the sea or the sky by it
		if (fRayY < -12.0 || fRayY > 45.0) { continue; }
		wBest = i;
		fBest = fAlong;
	}
	return wBest;
}

// s54: NSC_COOP_SPYINFO: the captain of a ship of the coop sea (the spyglass), or the date of the host (slot 255)
string sNCCoopHudDate = "";
void NetClient_CoopSpyInfo(int iMsg)
{
	int iGen = NMGetWord(iMsg);
	int wS = NMGetByte(iMsg);
	if (wS == 255)
	{
		sNCCoopHudDate = NMGetString(iMsg);
		if (bNCCoopSea) { if (IsEntity(&NetBInterface)) { NetBInterface.textinfo.Date.text = XI_convertString("Date:") + sNCCoopHudDate; } }
		return;
	}
	if (wS == 254)		// s56: the fort nearest to the host (net\coop\CoopHostSea.c CoopSea_FortSpy)
	{
		NetClient_CoopSpyFort(iMsg);
		return;
	}
	string sShip = NMGetString(iMsg);
	string sCap = NMGetString(iMsg);
	string sFace = NMGetString(iMsg);
	int iS0 = NMGetByte(iMsg);
	int iS1 = NMGetByte(iMsg);
	int iS2 = NMGetByte(iMsg);
	int iS3 = NMGetByte(iMsg);
	int iS4 = NMGetByte(iMsg);
	int iS5 = NMGetByte(iMsg);
	string sCal = NMGetString(iMsg);
	int iCh = NMGetByte(iMsg);
	int iCrew = NMGetWord(iMsg);
	int iCan = NMGetWord(iMsg);
	int iCanMax = NMGetWord(iMsg);
	int iMush = NMGetByte(iMsg);		// s61: the captain has the musket volley
	if (!bNCCoopSea) { return; }
	if (wS < COOP_HOST_ID || wS >= NET_MAXCLIENTS) { return; }
	ref rC = NetClient_GetClient(wS);
	rC.CoopSpy.Ship = sShip;
	rC.CoopSpy.Cap = sCap;
	rC.CoopSpy.Face = sFace;
	rC.CoopSpy.S0 = iS0;
	rC.CoopSpy.S1 = iS1;
	rC.CoopSpy.S2 = iS2;
	rC.CoopSpy.S3 = iS3;
	rC.CoopSpy.S4 = iS4;
	rC.CoopSpy.S5 = iS5;
	rC.CoopSpy.Cal = sCal;
	rC.CoopSpy.Ch = iCh;
	rC.CoopSpy.Crew = iCrew;
	rC.CoopSpy.C = iCan;
	rC.CoopSpy.CMax = iCanMax;
	rC.CoopSpy.Mush = iMush;
}

string NetClient_CoopHudDateStr()
{
	return sNCCoopHudDate;
}

void NetClient_CoopF2Last(int iT)
{
	iNCCoopF2Last = iT;
}

void NetClient_CoopF2Reg()
{
	DelEventHandler("NetCoopF2_Go", "NetClient_CoopF2Go");
	SetEventHandler("NetCoopF2_Go", "NetClient_CoopF2Go", 0);
}

// a top button of a coop window: the window has gone, the other one opens when the interface is free again
void NetClient_CoopF2Go()
{
	int iT = GetEventData();
	if (sti(InterfaceStates.Launched))
	{
		iNCCoopF2Try++;
		if (iNCCoopF2Try < 20) { PostEvent("NetCoopF2_Go", 100, "l", iT); }
		return;
	}
	iNCCoopF2Try = 0;
	if (iT == 6)
	{
		iNCCoopF2Last = 0;
		NetClient_CoopItemsOpen();
		return;
	}
	NetClient_CoopInfoOpen(iT);
}

void NetClient_CoopInfoOpen(int iTab)
{
	if (!bNCCoop) { return; }
	if (sti(InterfaceStates.Launched)) { return; }
	if (bNetLandDead) { return; }
	if (iTab < 1 || iTab > 5) { iTab = 1; }
	NetClient_CoopF2Reg();
	iNCCoopInfoTab = iTab;
	iNCCoopF2Last = iTab;
	if (iTab == 1) { NetClient_CoopCharOpen(); return; }		// s56: the window of single player
	if (iTab == 2) { NetClient_CoopShipOpen(); return; }		// s57: the ship window of single player
	Interfaces[INTERFACE_NET_DUMP].SectionName = "GPK\net\interfaces\CoopInfo.c";
	Interfaces[INTERFACE_NET_DUMP].IniFile = "RESOURCE\INI\INTERFACES\Net\CoopInfo.ini";
	if (procInterfacePrepare(INTERFACE_NET_DUMP))
	{
		nPrevInterface = -1;
		CurrentInterface = INTERFACE_NET_DUMP;
		InitInterface(Interfaces[CurrentInterface].IniFile);
		NetLand_KeepSceneBehind();
	}
	Trace("COOP s52: the F2 page " + iTab + " of the officer is open");
}

// the journal of the host is shown with the quest controls of the game: the user data of a record is read from
// pchar.QuestInfo (quests\quests.c GetQuestUserData), so it is the journal of the host while the window is open
void NetClient_CoopInfoShown(bool bOn)
{
	ref mc = GetMainCharacter();
	aref arB, arQ;
	bNCCoopInfoWnd = bOn;
	if (bOn)
	{
		DeleteAttribute(&NCCoopPg, "qbak");
		DeleteAttribute(&NCCoopPg, "qbakHas");
		if (CheckAttribute(mc, "QuestInfo"))
		{
			NCCoopPg.qbak = "";
			NCCoopPg.qbakHas = 1;
			makearef(arB, NCCoopPg.qbak);
			makearef(arQ, mc.QuestInfo);
			CopyAttributes(arB, arQ);
		}
		return;
	}
	DeleteAttribute(mc, "QuestInfo");
	if (CheckAttribute(&NCCoopPg, "qbakHas"))
	{
		mc.QuestInfo = "";
		makearef(arQ, mc.QuestInfo);
		makearef(arB, NCCoopPg.qbak);
		CopyAttributes(arQ, arB);
	}
	DeleteAttribute(&NCCoopPg, "qbak");
	DeleteAttribute(&NCCoopPg, "qbakHas");
}

void NetClient_CoopQuestUse()
{
	ref mc = GetMainCharacter();
	aref arD, arS;
	DeleteAttribute(mc, "QuestInfo");
	mc.QuestInfo = "";
	if (!CheckAttribute(&NCCoopPg, "p3.q")) { return; }
	makearef(arD, mc.QuestInfo);
	makearef(arS, NCCoopPg.p3.q);
	CopyAttributes(arD, arS);
}

// the records of a page into NCCoopPg.p<page>
void NetClient_CoopPgParse(int iPg, string sL)
{
	string sP = "p" + iPg;
	DeleteAttribute(&NCCoopPg, sP);
	NCCoopPg.(sP) = "";
	aref arR;
	makearef(arR, NCCoopPg.(sP));
	int iLen = strlen(sL);
	int iPos = 0;
	int n = 0;
	int iE, iQ, iTL;
	string sT, sK, sV;
	while (iPos < iLen)
	{
		iE = findSubStr(sL, "~", iPos);
		if (iE < 0) { iE = iLen; }
		if (iE > iPos)
		{
			sT = strcut(sL, iPos, iE - 1);
			iQ = findSubStr(sT, "=", 0);
			if (iQ > 0)
			{
				sK = strcut(sT, 0, iQ - 1);
				sV = "";
				iTL = strlen(sT);
				if (iQ < iTL - 1) { sV = strcut(sT, iQ + 1, iTL - 1); }
				NetClient_CoopPgSet(arR, sK, sV);
				n++;
			}
		}
		iPos = iE + 1;
	}
	Trace("COOP s52: the F2 page " + iPg + " of the host: " + n + " records, " + iLen + " letters");
}

// "a.b.c" = v (6 levels at most)
void NetClient_CoopPgSet(aref arR, string sK, string sV)
{
	string s1 = "";
	string s2 = "";
	string s3 = "";
	string s4 = "";
	string s5 = "";
	string s6 = "";
	int iD = 0;
	int iFrom = 0;
	int iL = strlen(sK);
	int iE;
	string sS;
	while (iFrom < iL)
	{
		iE = findSubStr(sK, ".", iFrom);
		if (iE < 0) { iE = iL; }
		if (iE > iFrom)
		{
			sS = strcut(sK, iFrom, iE - 1);
			iD++;
			if (iD == 1) { s1 = sS; }
			if (iD == 2) { s2 = sS; }
			if (iD == 3) { s3 = sS; }
			if (iD == 4) { s4 = sS; }
			if (iD == 5) { s5 = sS; }
			if (iD == 6) { s6 = sS; }
		}
		iFrom = iE + 1;
	}
	if (iD == 1) { arR.(s1) = sV; return; }
	if (iD == 2) { arR.(s1).(s2) = sV; return; }
	if (iD == 3) { arR.(s1).(s2).(s3) = sV; return; }
	if (iD == 4) { arR.(s1).(s2).(s3).(s4) = sV; return; }
	if (iD == 5) { arR.(s1).(s2).(s3).(s4).(s5) = sV; return; }
	if (iD == 6) { arR.(s1).(s2).(s3).(s4).(s5).(s6) = sV; return; }
}

// ================================================================================================
// s52: the rain of the host (NSC_COOP_RAIN): the generator of single player of this machine stays off, the weathers of
// now get the drops of the host (weather\WhrWeather.c makes the same fog for a rain)
// ================================================================================================
void NetClient_CoopRain(int iD, int iL, int iFl)
{
	iNCRainD = iD;
	iNCRainL = iL;
	iNCRainF = iFl;
	bNCRainHas = true;
	NetClient_CoopRainTick();
}

bool NetClient_CoopBit(int iV, int iBit)
{
	int k = iV / iBit;
	if (k - (k / 2) * 2 == 1) { return true; }
	return false;
}

void NetClient_CoopRainTick()
{
	if (!bNCCoop) { return; }
	if (!bNCRainHas) { return; }
	if (!bNetLandActive) { return; }
	if (!bNetLandLocReady) { return; }
	if (!isEntity(&Weather)) { return; }
	if (iCurWeatherNum < 0) { return; }
	string sKey = "" + iNCRainD + "|" + iNCRainL + "|" + iNCRainF + "|" + iCurWeatherNum + "|" + iBlendWeatherNum + "|" + sNetLandLoc + "|" + iNetLandGen;
	if (sKey == sNCRainKey) { return; }
	sNCRainKey = sKey;
	WeatherParams.Rain = false;
	WeatherParams.Rain.ThisDay = true;
	WeatherParams.Rain.StartTime = 99;
	WeatherParams.Rain.Duration = 0;
	NetClient_CoopRainW(iCurWeatherNum);
	NetClient_CoopRainW(iBlendWeatherNum);
	FillWeatherData(iCurWeatherNum, iBlendWeatherNum);
	Weather.isDone = "";
	if (Whr_isRainEnable())
	{
		if (isEntity(&Rain))
		{
			FillRainData(iCurWeatherNum, iBlendWeatherNum);
			Rain.isDone = "";
		}
	}
	bool bSnd = NetClient_CoopBit(iNCRainF, 1);
	if (iNCRainD <= 0) { bSnd = false; }
	bool bNight = false;
	if (CheckAttribute(&Weathers[iCurWeatherNum], "Night")) { if (sti(Weathers[iCurWeatherNum].Night)) { bNight = true; } }
	Whr_SetRainSound(bSnd, bNight);
	Trace("COOP s52: the rain of the host: " + iNCRainD + " drops, length " + iNCRainL + ", flags " + iNCRainF + " (weather " + iCurWeatherNum + ")");
}

void NetClient_CoopRainW(int iW)
{
	if (iW < 0 || iW >= MAX_WEATHERS) { return; }
	if (iNCRainD > 0)
	{
		Weathers[iW].Rain.NumDrops = iNCRainD;
		Weathers[iW].Rain.DropLength = iNCRainL;
		Weathers[iW].Rain.Color = argb(0,23,23,23);
		if (!CheckAttribute(&Weathers[iW], "Bak"))
		{
			Weathers[iW].Bak.Fog.Color = Weathers[iW].Fog.Color;
			Weathers[iW].Bak.Fog.Height = Weathers[iW].Fog.Height;
			Weathers[iW].Bak.Fog.Density = Weathers[iW].Fog.Density;
			Weathers[iW].Bak.Fog.SeaDensity = Weathers[iW].Fog.SeaDensity;
			Weathers[iW].Bak.Fog.IslandDensity = Weathers[iW].Fog.IslandDensity;
			Weathers[iW].Bak.Sun.Glow.Enable = Weathers[iW].Sun.Glow.Enable;
			Weathers[iW].Bak.Sun.Overflow.Enable = Weathers[iW].Sun.Overflow.Enable;
		}
		Weathers[iW].Fog.Color = argb(0,50,60,65);
		Weathers[iW].Fog.Height = 1000;
		Weathers[iW].Fog.Density = 0.003;
		Weathers[iW].Fog.SeaDensity = 0.0022;
		Weathers[iW].Fog.IslandDensity = 0.0015;
		Weathers[iW].Sun.Glow.Enable = false;
		Weathers[iW].Sun.Overflow.Enable = false;
	}
	else
	{
		Weathers[iW].Rain.NumDrops = 0;
		if (CheckAttribute(&Weathers[iW], "Bak"))
		{
			Weathers[iW].Fog.Color = Weathers[iW].Bak.Fog.Color;
			Weathers[iW].Fog.Height = Weathers[iW].Bak.Fog.Height;
			Weathers[iW].Fog.Density = Weathers[iW].Bak.Fog.Density;
			Weathers[iW].Fog.SeaDensity = Weathers[iW].Bak.Fog.SeaDensity;
			Weathers[iW].Fog.IslandDensity = Weathers[iW].Bak.Fog.IslandDensity;
			Weathers[iW].Sun.Glow.Enable = Weathers[iW].Bak.Sun.Glow.Enable;
			Weathers[iW].Sun.Overflow.Enable = Weathers[iW].Bak.Sun.Overflow.Enable;
			DeleteAttribute(&Weathers[iW], "Bak");
		}
	}
	Weathers[iW].Rainbow.Enable = NetClient_CoopBit(iNCRainF, 2);
	Weathers[iW].Lightning.Enable = NetClient_CoopBit(iNCRainF, 4);
}

// ------------------------------------------------------------------------------------------------
// s56: the fort of the spyglass (NSC_COOP_SPYINFO 254): NCClients[NET_FORTCLIENT].SpyGlass as the fort of the net game has it
// (client\Fort.c), the captain, the skills, the side as the host sees them in CoopFort
// ------------------------------------------------------------------------------------------------
void NetClient_CoopSpyFort(int iMsg)
{
	string sFN = NMGetString(iMsg);
	float fFX = NMGetFloat(iMsg);
	float fFZ = NMGetFloat(iMsg);
	int iFC = NMGetWord(iMsg);
	int iFM = NMGetWord(iMsg);
	int iFCr = NMGetWord(iMsg);
	int iFH = NMGetByte(iMsg);
	string sFCap = NMGetString(iMsg);
	string sFFace = NMGetString(iMsg);
	int iS0 = NMGetByte(iMsg);
	int iS1 = NMGetByte(iMsg);
	int iS2 = NMGetByte(iMsg);
	int iS3 = NMGetByte(iMsg);
	int iS4 = NMGetByte(iMsg);
	int iS5 = NMGetByte(iMsg);
	int iFCh = NMGetByte(iMsg);
	int iFRel = NMGetByte(iMsg);
	float fFBY = NMGetFloat(iMsg);		// s61: the place and the size of the cannons of the fort
	float fFRX = NMGetFloat(iMsg);
	float fFRY = NMGetFloat(iMsg);
	float fFRZ = NMGetFloat(iMsg);
	if (!bNCCoopSea) { return; }
	ref rF = NetClient_GetClient(NET_FORTCLIENT);
	if (!CheckAttribute(rF, "CoopFort.Cap")) { Trace("COOP s56: the fort of the spyglass <" + sFN + "> at " + fFX + ", " + fFZ + ", rel " + iFRel); }
	rF.SpyGlass.Name = sFN;
	rF.SpyGlass.x = fFX;
	rF.SpyGlass.z = fFZ;
	rF.SpyGlass.CannonsTotal = iFM;
	rF.SpyGlass.CannonsDamaged = iFM - iFC;
	rF.SpyGlass.Crew = iFCr;
	rF.CoopFort.Cap = sFCap;
	rF.CoopFort.Face = sFFace;
	rF.CoopFort.Hull = iFH;
	rF.CoopFort.S0 = iS0;
	rF.CoopFort.S1 = iS1;
	rF.CoopFort.S2 = iS2;
	rF.CoopFort.S3 = iS3;
	rF.CoopFort.S4 = iS4;
	rF.CoopFort.S5 = iS5;
	rF.CoopFort.Ch = iFCh;
	rF.CoopFort.Rel = iFRel;
	rF.CoopFort.BY = fFBY;
	rF.CoopFort.RX = fFRX;
	rF.CoopFort.RY = fFRY;
	rF.CoopFort.RZ = fFRZ;
}

// s61: NSC_COOP_SEAREL: a ship of the coop sea has another relation now (an ally attacked by the host): the icon, the crosshair
void NetClient_CoopSeaRelMsg(int iMsg)
{
	int iGen = NMGetWord(iMsg);
	int wS = NMGetByte(iMsg);
	int iRel = NMGetByte(iMsg);
	if (!bNCCoopSea) { return; }
	if (iGen != iNCCoopSeaGen) { return; }
	if (wS <= COOP_HOST_ID || wS >= NET_MAXCLIENTS) { return; }
	ref rC = NetClient_GetClient(wS);
	rC.CoopSeaRel = iRel;
	Trace("COOP s61: the relation of the sea ship " + wS + " is " + iRel + " now");
	if (!IsEntity(&NetBInterface)) { return; }
	if (!IsEntity(&NCClients[wS])) { return; }
	SendMessage(&NetBInterface, "ll", BI_IN_DELETE_SHIP, wS);
	NetBI_CreateShipPrivate(wS);
}

// s56: F2 "character": the window of single player with the team of the host (net\interfaces\CoopChar.c)
void NetClient_CoopCharOpen()
{
	Interfaces[INTERFACE_NET_DUMP].SectionName = "GPK\net\interfaces\CoopChar.c";
	Interfaces[INTERFACE_NET_DUMP].IniFile = "RESOURCE\INI\INTERFACES\LSCchar_all.ini";
	if (procInterfacePrepare(INTERFACE_NET_DUMP))
	{
		nPrevInterface = -1;
		CurrentInterface = INTERFACE_NET_DUMP;
		InitInterface(Interfaces[CurrentInterface].IniFile);
		NetLand_KeepSceneBehind();
	}
	Trace("COOP s56: the F2 window of the character (single player) is open");
}

// s57: F2 "ship": the window of single player with the squadron of the host (net\interfaces\CoopShip.c)
void NetClient_CoopShipOpen()
{
	Interfaces[INTERFACE_NET_DUMP].SectionName = "GPK\net\interfaces\CoopShip.c";
	Interfaces[INTERFACE_NET_DUMP].IniFile = "RESOURCE\INI\INTERFACES\ship.ini";
	if (procInterfacePrepare(INTERFACE_NET_DUMP))
	{
		nPrevInterface = -1;
		CurrentInterface = INTERFACE_NET_DUMP;
		InitInterface(Interfaces[CurrentInterface].IniFile);
		NetLand_KeepSceneBehind();
	}
	Trace("COOP s57: the F2 window of the ship (single player) is open");
}

// s59: the reach of the cannons of our main ship of the coop sea (NSC_COOP_SEAHUD), 0 = unknown
float NetClient_CoopFireRange()
{
	int wM = NetBI_MainID();
	if (wM < 0 || wM >= NET_MAXCLIENTS) { return 0.0; }
	ref rM = NetClient_GetClient(wM);
	float fM = 0.0;
	float fB;
	if (CheckAttribute(rM, "Ship.Cannons.Borts.cannonl.MaxFireDistance")) { fB = stf(rM.Ship.Cannons.Borts.cannonl.MaxFireDistance); if (fB > fM) { fM = fB; } }
	if (CheckAttribute(rM, "Ship.Cannons.Borts.cannonr.MaxFireDistance")) { fB = stf(rM.Ship.Cannons.Borts.cannonr.MaxFireDistance); if (fB > fM) { fM = fB; } }
	if (CheckAttribute(rM, "Ship.Cannons.Borts.cannonf.MaxFireDistance")) { fB = stf(rM.Ship.Cannons.Borts.cannonf.MaxFireDistance); if (fB > fM) { fM = fB; } }
	if (CheckAttribute(rM, "Ship.Cannons.Borts.cannonb.MaxFireDistance")) { fB = stf(rM.Ship.Cannons.Borts.cannonb.MaxFireDistance); if (fB > fM) { fM = fB; } }
	if (fM < 50.0) { return 0.0; }
	return fM;
}

// s59: the height of the ball of the deck fire at the distance fD (v cos a = fVC, v sin a = fVS, from the height fH, g 9.81)
float NetClient_CoopBallY(float fD, float fVC, float fVS, float fH)
{
	float fT = fD / fVC;
	return fH + fVS * fT - 4.905 * fT * fT;
}

// s59: the ship of the coop sea the balls of the deck fire would hit now (-1 none). The deck fire of single player (sea_ai.dll
// 0x10009b30, the officer's camera by p62) takes the elevation of the camera, the cannons fire at the point where a ball of
// that elevation falls; the cannons of single player have FireAngMax 0.6 / FireAngMin -0.35 and the speed
// v = sqrt(range * g / sin(2 * 0.6)) (cannons\cannons_init.c). A ship is hit when the ball goes through its hull: at the
// distance of the ship -6..+6 m the ball is between -1.5 and 10 m. The azimuth as before: the ship is within fSide + 1%.
int NetClient_CoopShipAim(float fSide)
{
	if (!bNCCoopSea) { return -1; }
	if (!CheckAttribute(&NCDeckCamera, "Pos.x") || !CheckAttribute(&NCDeckCamera, "Dir.x")) { return -1; }
	float fDX = stf(NCDeckCamera.Dir.x);
	float fDY = stf(NCDeckCamera.Dir.y);
	float fDZ = stf(NCDeckCamera.Dir.z);
	float fPX = stf(NCDeckCamera.Pos.x);
	float fPY = stf(NCDeckCamera.Pos.y);
	float fPZ = stf(NCDeckCamera.Pos.z);
	if (!COOP_CliFloatOk(fDX) || !COOP_CliFloatOk(fDY) || !COOP_CliFloatOk(fDZ)) { return -1; }
	if (!COOP_CliFloatOk(fPX) || !COOP_CliFloatOk(fPY) || !COOP_CliFloatOk(fPZ)) { return -1; }
	float fDL = sqrt(fDX * fDX + fDZ * fDZ);
	if (fDL < 0.01) { return -1; }
	fDX = fDX / fDL;
	fDZ = fDZ / fDL;
	float fA = atan2(fDY, fDL);
	if (fA > 0.6) { fA = 0.6; }
	if (fA < -0.35) { fA = -0.35; }
	float fR = NetClient_CoopFireRange();
	if (fR <= 0.0) { fR = 600.0; }
	float fV = sqrt(fR * 9.81 / sin(1.2));
	float fVC = fV * cos(fA);
	float fVS = fV * sin(fA);
	if (fVC < 1.0) { return -1; }
	float fH = fPY - 1.0;
	if (fH < 1.0) { fH = 1.0; }
	int wMain = NetBI_MainID();
	int wBest = -1;
	float fBest = fR * 1.05;
	int i;
	float fTX, fTZ, fHD, fAlong, fAside, fY0, fY1, fY2, fYLo, fYHi;
	ref rT;
	for (i=COOP_HOST_ID; i<NET_MAXCLIENTS; i++)
	{
		if (i == wMain) { continue; }
		if (!COOP_CliSlotLive(i)) { continue; }
		rT = NetClient_GetClient(i);
		if (CheckAttribute(rT, "ShipGone")) { if (sti(rT.ShipGone)) { continue; } }
		if (!CheckAttribute(rT, "Ship.Pos.x")) { continue; }
		fTX = stf(rT.Ship.Pos.x) - fPX;
		fTZ = stf(rT.Ship.Pos.z) - fPZ;
		fHD = sqrt(fTX * fTX + fTZ * fTZ);
		if (fHD < 35.0) { continue; }		// the ship we stand on
		fAlong = fTX * fDX + fTZ * fDZ;
		if (fAlong < 10.0 || fAlong > fBest) { continue; }
		fAside = fTX * fDZ - fTZ * fDX;
		if (fAside < 0.0) { fAside = 0.0 - fAside; }
		if (fAside > fSide + 0.01 * fAlong) { continue; }
		fY0 = NetClient_CoopBallY(fAlong - 6.0, fVC, fVS, fH);
		fY1 = NetClient_CoopBallY(fAlong, fVC, fVS, fH);
		fY2 = NetClient_CoopBallY(fAlong + 6.0, fVC, fVS, fH);
		fYLo = fY0; if (fY1 < fYLo) { fYLo = fY1; } if (fY2 < fYLo) { fYLo = fY2; }
		fYHi = fY0; if (fY1 > fYHi) { fYHi = fY1; } if (fY2 > fYHi) { fYHi = fY2; }
		if (fYHi < -1.5 || fYLo > 10.0) { continue; }
		wBest = i;
		fBest = fAlong;
	}
	return wBest;
}

// ================================================================================================
// s62: the active perks of our own ship (the host runs them: net\coop\CoopHostSea.c CoopSea_OwnPerk), the weather of the sea of
// the host, the fort under the crosshair by the fall of the ball, the crosshair hidden where no bort of our ship can fire
// ================================================================================================
int iNCCoopPerkF = 0;			// the bits of NET_APERK_* ready on the host (NSC_COOP_SEAHUD)
int iNCCoopBortM = 15;			// s63: the borts with cannons (1 left, 2 right, 4 front, 8 back) of the ship we fire from
object NCCoopFortPts;			// s63: the groups of the cannons of the fort of the island (n, p<k>.x / y / z / r)
int iNCCoopCanFireEng = 0;		// 1 = net.dll has answered IsCanFire = 1 on this sea (it knows the borts of the ship)
string sNCCoopWhrKey = "";
int iNCCoopWhrLog = 0;

int NetClient_CoopPerkFlags()
{
	return iNCCoopPerkF;
}

bool NetClient_CoopPerkBit(int iFlg, int iBit)
{
	int iD = 1;
	int i;
	for (i=0; i<iBit; i++) { iD = iD * 2; }
	int iQ = iFlg / iD;
	if (iQ - (iQ / 2) * 2 == 1) { return true; }
	return false;
}

void NetClient_CoopPerkUse(int iPerk)
{
	if (!NetClient_CoopOwnOn()) { return; }
	int iSMsg = NMCreate();
	NMAddClientID(iSMsg, wClientID);
	NMAddByte(iSMsg, NC_SHIP);
	NMAddByte(iSMsg, NSC_SHIP_PERK_USE);
	NMAddByte(iSMsg, iPerk);
	NetClient_SendMessage(iSMsg, true);
	NMDelete(iSMsg);
	iNCCoopPerkF = 0;		// the next NSC_COOP_SEAHUD tells the rest
}

int NetClient_CoopWhrIdx(string sW)
{
	for (int i=0; i<iTotalNumWeathers; i++)
	{
		if (!CheckAttribute(&Weathers[i], "id")) { continue; }
		if (Weathers[i].id == sW) { return i; }
	}
	return -1;
}

// the weather of the host has changed (the time of day goes at sea, the storm): as the admin change of the net game
// (client\Admin.c NetClient_OnSetWeather), the sea and the weather entities stay
void NetClient_CoopSeaWhrSet(string sW, string sOur)
{
	NetClient_WhrDeleteRainEnvironment();
	NetClient_WhrDeleteSkyEnvironment();
	NetClient_WhrDeleteSunGlowEnvironment();
	NetClient_WhrDeleteLightningEnvironment();
	NetClient_WhrDeleteAstronomyEnvironment();
	DelEventHandler("NetClient_WhrOnCalcFogColor", "NetClient_WhrOnCalcFogColor");
	DelEventHandler("WhrCalcFogColor", "NetClient_WhrOnCalcFogColor");
	DelEventHandler("frame", "NetClient_WhrOnWindChange");
	DelEventHandler("frame", "NetClient_UpdateSky");
	bNCCoopSeaMaking = true;		// client\weather\Sea.c: the height of the host
	NetClient_CreateWeatherEnvironmentId(sW, fClientWeatherAngle, fClientWeatherSpeed);
	bNCCoopSeaMaking = false;
	Trace("COOP s62: the weather of the sea of the host " + sW + " (ours was " + sOur + ")");
}

void NetClient_CoopSeaWhr(int iMsg)
{
	int iGen = NMGetWord(iMsg);
	string sW = NMGetString(iMsg);
	float fH = NMGetFloat(iMsg);
	float fA1 = NMGetFloat(iMsg);
	float fN1 = NMGetFloat(iMsg);
	float fS1 = NMGetFloat(iMsg);
	float fA2 = NMGetFloat(iMsg);
	float fN2 = NMGetFloat(iMsg);
	float fS2 = NMGetFloat(iMsg);
	float fPS = NMGetFloat(iMsg);
	float fBS = NMGetFloat(iMsg);
	string sM1 = NMGetString(iMsg);
	string sM2 = NMGetString(iMsg);
	if (!bNCCoopSea || bNCCoopSeaMaking) { return; }
	if (iGen != iNCCoopSeaGen) { return; }
	if (!bWeatherLoaded) { return; }
	string sKey = sW + "|" + fH + "|" + fA1 + "|" + fN1 + "|" + fS1 + "|" + fA2 + "|" + fN2 + "|" + fS2 + "|" + fPS + "|" + fBS + "|" + sM1 + "|" + sM2;
	if (sKey == sNCCoopWhrKey) { return; }
	sNCCoopWhrKey = sKey;
	if (sW != "")
	{
		string sOur = "";
		if (iClientCurWeatherNum >= 0 && iClientCurWeatherNum < iTotalNumWeathers) { sOur = Weathers[iClientCurWeatherNum].id; }
		if (sW != sOur)
		{
			if (NetClient_CoopWhrIdx(sW) >= 0) { NetClient_CoopSeaWhrSet(sW, sOur); }
		}
	}
	if (!IsEntity(&NCSea)) { return; }
	if (fH > 0.0) { fNCCoopSeaH = fH; NCSea.MaxSeaHeight = fH; }
	if (fA1 >= 0.0) { NCSea.Sea2.Amp1 = fA1; }
	if (fN1 >= 0.0) { NCSea.Sea2.AnimSpeed1 = fN1; }
	if (fS1 >= 0.0) { NCSea.Sea2.Scale1 = fS1; }
	if (fA2 >= 0.0) { NCSea.Sea2.Amp2 = fA2; }
	if (fN2 >= 0.0) { NCSea.Sea2.AnimSpeed2 = fN2; }
	if (fS2 >= 0.0) { NCSea.Sea2.Scale2 = fS2; }
	if (fPS >= 0.0) { NCSea.Sea2.PosShift = fPS; }
	if (fBS >= 0.0) { NCSea.Sea2.BumpScale = fBS; }
	if (sM1 != "") { NCSea.Sea2.MoveSpeed1 = sM1; }
	if (sM2 != "") { NCSea.Sea2.MoveSpeed2 = sM2; }
	if (iNCCoopWhrLog < 60)
	{
		iNCCoopWhrLog++;
		Trace("COOP s62: the sea of the host: " + sKey);
	}
}

// the fort of the coop sea under the crosshair: the ball of this elevation (as NetClient_CoopShipAim) goes through the box of
// its cannons (the host sends it with the spyglass data: CoopFort.BY / RX / RY / RZ)
bool NetClient_CoopFortAim()
{
	if (!bNCCoopSea) { return false; }
	ref rF = NetClient_GetClient(NET_FORTCLIENT);
	if (!CheckAttribute(rF, "SpyGlass.x") || !CheckAttribute(rF, "SpyGlass.z")) { return false; }
	if (!CheckAttribute(&NCDeckCamera, "Pos.x") || !CheckAttribute(&NCDeckCamera, "Dir.x")) { return false; }
	float fDX = stf(NCDeckCamera.Dir.x);
	float fDY = stf(NCDeckCamera.Dir.y);
	float fDZ = stf(NCDeckCamera.Dir.z);
	float fPX = stf(NCDeckCamera.Pos.x);
	float fPY = stf(NCDeckCamera.Pos.y);
	float fPZ = stf(NCDeckCamera.Pos.z);
	if (!COOP_CliFloatOk(fDX) || !COOP_CliFloatOk(fDY) || !COOP_CliFloatOk(fDZ)) { return false; }
	if (!COOP_CliFloatOk(fPX) || !COOP_CliFloatOk(fPY) || !COOP_CliFloatOk(fPZ)) { return false; }
	float fDL = sqrt(fDX * fDX + fDZ * fDZ);
	if (fDL < 0.01) { return false; }
	fDX = fDX / fDL;
	fDZ = fDZ / fDL;
	float fA = atan2(fDY, fDL);
	if (fA > 0.6) { fA = 0.6; }
	if (fA < -0.35) { fA = -0.35; }
	float fR = NetClient_CoopFireRange();
	if (fR <= 0.0) { fR = 600.0; }
	float fV = sqrt(fR * 9.81 / sin(1.2));
	float fVC = fV * cos(fA);
	float fVS = fV * sin(fA);
	if (fVC < 1.0) { return false; }
	float fH = fPY - 1.0;
	if (fH < 1.0) { fH = 1.0; }
	float fBY = 25.0;
	float fRX = 80.0;
	float fRY = 20.0;
	float fRZ = 80.0;
	if (CheckAttribute(rF, "CoopFort.RX"))
	{
		fBY = stf(rF.CoopFort.BY);
		fRX = stf(rF.CoopFort.RX);
		fRY = stf(rF.CoopFort.RY);
		fRZ = stf(rF.CoopFort.RZ);
	}
	// s63: the groups of the cannons of the fort (they stand on a hill: the box of all of them was green at any elevation)
	int iFP = 0;
	if (CheckAttribute(&NCCoopFortPts, "n")) { iFP = sti(NCCoopFortPts.n); }
	if (iFP > 0)
	{
		int kF;
		string sFP;
		float fCX, fCZ, fCY, fCR, fAl, fAs, fYa, fYb, fYc, fYLo, fYHi;
		for (kF=0; kF<iFP; kF++)
		{
			sFP = "p" + kF;
			fCX = stf(NCCoopFortPts.(sFP).x) - fPX;
			fCZ = stf(NCCoopFortPts.(sFP).z) - fPZ;
			fCY = stf(NCCoopFortPts.(sFP).y);
			fCR = stf(NCCoopFortPts.(sFP).r);
			fAl = fCX * fDX + fCZ * fDZ;
			if (fAl < 30.0 || fAl > fR * 1.05) { continue; }
			fAs = fCX * fDZ - fCZ * fDX;
			if (fAs < 0.0) { fAs = 0.0 - fAs; }
			if (fAs > fCR + 3.0 + 0.004 * fAl) { continue; }
			fYa = NetClient_CoopBallY(fAl - fCR, fVC, fVS, fH);
			fYb = NetClient_CoopBallY(fAl, fVC, fVS, fH);
			fYc = NetClient_CoopBallY(fAl + fCR, fVC, fVS, fH);
			fYLo = fYa; if (fYb < fYLo) { fYLo = fYb; } if (fYc < fYLo) { fYLo = fYc; }
			fYHi = fYa; if (fYb > fYHi) { fYHi = fYb; } if (fYc > fYHi) { fYHi = fYc; }
			if (fYHi < fCY - 25.0) { continue; }		// in the hill / the sea before the cannons
			if (fYLo > fCY + 6.0) { continue; }		// over them
			return true;
		}
		return false;
	}
	float vx = stf(rF.SpyGlass.x) - fPX;
	float vz = stf(rF.SpyGlass.z) - fPZ;
	float fDist = sqrt(vx * vx + vz * vz);
	float fM = 6.0 + 0.005 * fDist;
	float fX0 = vx - fRX - fM;
	float fX1 = vx + fRX + fM;
	float fZ0 = vz - fRZ - fM;
	float fZ1 = vz + fRZ + fM;
	float t0 = 10.0;
	float t1 = 100000.0;
	float ta, tb, tc;
	if (fDX > -0.0001 && fDX < 0.0001)
	{
		if (fX0 > 0.0 || fX1 < 0.0) { return false; }
	}
	else
	{
		ta = fX0 / fDX;
		tb = fX1 / fDX;
		if (ta > tb) { tc = ta; ta = tb; tb = tc; }
		if (ta > t0) { t0 = ta; }
		if (tb < t1) { t1 = tb; }
	}
	if (fDZ > -0.0001 && fDZ < 0.0001)
	{
		if (fZ0 > 0.0 || fZ1 < 0.0) { return false; }
	}
	else
	{
		ta = fZ0 / fDZ;
		tb = fZ1 / fDZ;
		if (ta > tb) { tc = ta; ta = tb; tb = tc; }
		if (ta > t0) { t0 = ta; }
		if (tb < t1) { t1 = tb; }
	}
	if (t0 > t1) { return false; }
	if (t0 > fR * 1.05) { return false; }
	float fY0 = NetClient_CoopBallY(t0, fVC, fVS, fH);
	float fY1 = NetClient_CoopBallY(t1, fVC, fVS, fH);
	if (fY0 < -1.5) { return false; }		// the ball is in the water before the fort
	float fLo = fY0;
	if (fY1 < fLo) { fLo = fY1; }
	if (fLo > fBY + fRY + 6.0) { return false; }		// over the fort
	return true;
}

// s63: the crosshair of the deck camera on the coop sea is hidden where no bort of the ship we fire from can fire: the fire
// zones of single player (ships\ships_init.c Cannons.Borts: the front 0 deg and the back 180 deg 30 deg wide, the right 90 deg
// and the left 270 deg 80 deg wide) of the borts with cannons (NSC_COOP_SEAHUD). net.dll gave no IsCanFire on the client.
bool NetClient_CoopBortIn(float fRel, float fDirDeg, float fHalfDeg, int iBit)
{
	int iQ = iNCCoopBortM / iBit;
	if (iQ - (iQ / 2) * 2 != 1) { return false; }
	float fD = fRel - fDirDeg * PI / 180.0;
	while (fD > PI) { fD = fD - PIm2; }
	while (fD < 0.0 - PI) { fD = fD + PIm2; }
	if (fD < 0.0) { fD = 0.0 - fD; }
	if (fD <= fHalfDeg * PI / 180.0) { return true; }
	return false;
}

int NetClient_CoopCanFire()
{
	if (!sti(NCDeckCamera.On)) { return 1; }
	if (!CheckAttribute(&NCDeckCamera, "Dir.x")) { return 1; }
	int wM = NetBI_MainID();
	if (wM < COOP_HOST_ID || wM >= NET_MAXCLIENTS) { return 1; }
	ref rM = NetClient_GetClient(wM);
	if (!CheckAttribute(rM, "Ship.Ang.y")) { return 1; }
	float fDX = stf(NCDeckCamera.Dir.x);
	float fDZ = stf(NCDeckCamera.Dir.z);
	if (!COOP_CliFloatOk(fDX) || !COOP_CliFloatOk(fDZ)) { return 1; }
	if (fDX * fDX + fDZ * fDZ < 0.0001) { return 1; }
	float fRel = atan2(fDX, fDZ) - stf(rM.Ship.Ang.y);
	while (fRel < 0.0) { fRel = fRel + PIm2; }
	while (fRel >= PIm2) { fRel = fRel - PIm2; }
	if (NetClient_CoopBortIn(fRel, 0.0, 15.0, 4)) { return 1; }
	if (NetClient_CoopBortIn(fRel, 90.0, 40.0, 2)) { return 1; }
	if (NetClient_CoopBortIn(fRel, 180.0, 15.0, 8)) { return 1; }
	if (NetClient_CoopBortIn(fRel, 270.0, 40.0, 1)) { return 1; }
	if (iNCCoopCanFireEng == 0) { iNCCoopCanFireEng = 1; Trace("COOP s63: the crosshair hides in a dead angle of the ship " + wM + " (borts " + iNCCoopBortM + ")"); }
	return 0;
}


// s63: the groups of the cannons of the forts (Versions\_tools\fort_clusters.py: the labels of <island>_fort1_locators.gm
// within 30 m, x / y / z of the middle, r the reach): the targets of the crosshair of the deck (NetClient_CoopFortAim)
void NetClient_CoopFP(float fX, float fY, float fZ, float fR)
{
	int n = sti(NCCoopFortPts.n);
	string s = "p" + n;
	NCCoopFortPts.(s).x = fX;
	NCCoopFortPts.(s).y = fY;
	NCCoopFortPts.(s).z = fZ;
	NCCoopFortPts.(s).r = fR;
	NCCoopFortPts.n = n + 1;
}

void NetClient_CoopFortPtsSet(string sI)
{
	switch (sI)
	{
		case "Barbados":
			NetClient_CoopFP(-914.6, 24.9, -1607.9, 27.4);
			NetClient_CoopFP(-928.6, 19.3, -1652.0, 26.4);
			NetClient_CoopFP(-881.8, 23.9, -1665.9, 28.2);
			NetClient_CoopFP(-895.8, 37.4, -1643.6, 20.1);
		break;
		case "Jamaica":
			NetClient_CoopFP(2219.1, 48.5, -1542.9, 32.5);
			NetClient_CoopFP(2191.3, 49.0, -1517.4, 25.0);
			NetClient_CoopFP(2223.3, 48.5, -1591.2, 31.3);
			NetClient_CoopFP(2196.5, 48.7, -1618.6, 33.7);
			NetClient_CoopFP(2218.8, 63.3, -1573.2, 25.5);
			NetClient_CoopFP(2152.8, 50.9, -1545.3, 25.9);
			NetClient_CoopFP(2146.2, 52.7, -1591.7, 33.3);
			NetClient_CoopFP(2135.1, 59.3, -1570.4, 20.9);
			NetClient_CoopFP(2022.5, 83.7, -1501.1, 6.0);
			NetClient_CoopFP(2966.1, 41.7, -1663.0, 27.2);
			NetClient_CoopFP(2769.0, 15.8, -249.4, 7.9);
			NetClient_CoopFP(2661.0, 18.8, -260.6, 8.9);
		break;
		case "PuertoRico":
			NetClient_CoopFP(1564.6, 130.1, 1337.6, 6.0);
			NetClient_CoopFP(1497.1, 83.1, 1293.6, 26.2);
			NetClient_CoopFP(1486.2, 82.1, 1344.1, 30.2);
			NetClient_CoopFP(1510.4, 82.3, 1393.8, 30.2);
			NetClient_CoopFP(1560.9, 82.1, 1416.3, 30.0);
			NetClient_CoopFP(1612.1, 80.7, 1403.1, 33.1);
			NetClient_CoopFP(1634.2, 63.5, 1386.8, 14.7);
			NetClient_CoopFP(1493.0, 63.8, 1298.4, 20.6);
			NetClient_CoopFP(1486.0, 63.9, 1354.6, 20.6);
			NetClient_CoopFP(1517.0, 63.8, 1401.8, 20.5);
			NetClient_CoopFP(1571.1, 64.3, 1418.0, 20.5);
			NetClient_CoopFP(1605.2, 64.0, 1410.9, 6.0);
		break;
		case "Cuba1":
			NetClient_CoopFP(860.9, 29.8, -801.7, 32.4);
			NetClient_CoopFP(862.1, 29.5, -849.8, 24.2);
			NetClient_CoopFP(895.6, 29.6, -762.8, 31.7);
			NetClient_CoopFP(934.6, 35.2, -744.3, 12.0);
			NetClient_CoopFP(932.6, 55.6, -749.5, 21.9);
			NetClient_CoopFP(973.6, 55.6, -845.3, 21.8);
			NetClient_CoopFP(967.7, 31.8, -851.4, 23.7);
			NetClient_CoopFP(921.7, 44.5, -797.9, 24.9);
			NetClient_CoopFP(937.6, 44.5, -826.9, 15.9);
			NetClient_CoopFP(932.4, 29.7, -866.0, 28.3);
			NetClient_CoopFP(888.7, 29.8, -870.6, 24.0);
		break;
		case "Cuba2":
			NetClient_CoopFP(-592.6, 28.7, 774.2, 27.8);
			NetClient_CoopFP(-635.4, 25.2, 747.8, 28.1);
			NetClient_CoopFP(-625.2, 28.6, 710.9, 20.8);
			NetClient_CoopFP(-597.4, 28.8, 695.1, 19.4);
			NetClient_CoopFP(-599.9, 45.4, 737.9, 26.4);
		break;
		case "Curacao":
			NetClient_CoopFP(814.0, 107.5, -1844.9, 24.8);
			NetClient_CoopFP(797.3, 107.6, -1884.0, 24.8);
			NetClient_CoopFP(841.9, 61.9, -1907.7, 29.7);
			NetClient_CoopFP(906.1, 59.2, -1781.1, 15.3);
			NetClient_CoopFP(866.1, 59.2, -1874.6, 15.3);
			NetClient_CoopFP(916.9, 59.2, -1755.8, 15.4);
			NetClient_CoopFP(889.9, 59.2, -1819.0, 15.2);
			NetClient_CoopFP(880.8, 59.2, -1840.1, 10.8);
			NetClient_CoopFP(773.3, 107.7, -1845.9, 20.5);
			NetClient_CoopFP(755.5, 68.3, -1871.7, 37.0);
			NetClient_CoopFP(752.7, 74.9, -1822.6, 30.2);
			NetClient_CoopFP(787.8, 76.1, -1739.5, 23.7);
			NetClient_CoopFP(807.5, 72.0, -1697.5, 25.6);
			NetClient_CoopFP(789.8, 65.4, -1907.4, 29.8);
			NetClient_CoopFP(772.2, 64.5, -1782.1, 26.9);
			NetClient_CoopFP(798.6, 59.0, -1720.1, 6.0);
		break;
		case "Tortuga":
			NetClient_CoopFP(857.0, 52.7, -1209.7, 27.4);
			NetClient_CoopFP(917.8, 58.0, -1243.8, 32.2);
			NetClient_CoopFP(965.8, 57.8, -1219.8, 25.2);
			NetClient_CoopFP(886.8, 59.0, -1235.1, 11.1);
			NetClient_CoopFP(912.3, 68.0, -1183.2, 13.6);
		break;
		case "SentMartin":
			NetClient_CoopFP(-1017.8, 70.9, -1021.0, 23.7);
			NetClient_CoopFP(-968.7, 50.8, -1082.7, 26.1);
			NetClient_CoopFP(-953.2, 64.1, -1015.8, 16.8);
			NetClient_CoopFP(-921.3, 64.1, -1006.3, 6.0);
			NetClient_CoopFP(-982.9, 46.3, -985.6, 34.5);
			NetClient_CoopFP(-931.8, 46.3, -966.9, 34.0);
			NetClient_CoopFP(-884.0, 44.1, -959.5, 28.0);
			NetClient_CoopFP(-1006.5, 55.4, -1082.6, 17.1);
			NetClient_CoopFP(-1016.5, 45.6, -1051.3, 33.2);
			NetClient_CoopFP(-1010.1, 36.0, -1081.7, 16.5);
			NetClient_CoopFP(-1019.1, 41.1, -1012.0, 24.5);
			NetClient_CoopFP(-913.3, 14.8, -543.6, 8.1);
			NetClient_CoopFP(-978.0, 18.1, -504.3, 8.1);
		break;
		case "Trinidad":
			NetClient_CoopFP(-2677.6, 43.2, -2002.7, 22.7);
			NetClient_CoopFP(-2607.7, 58.2, -2048.1, 30.9);
			NetClient_CoopFP(-2574.8, 49.7, -2084.9, 27.2);
			NetClient_CoopFP(-2558.8, 52.3, -2113.3, 16.9);
			NetClient_CoopFP(-2530.8, 54.4, -2127.0, 19.9);
			NetClient_CoopFP(-2497.4, 52.4, -2123.3, 20.4);
			NetClient_CoopFP(-2458.5, 57.4, -2075.2, 27.6);
			NetClient_CoopFP(-2433.2, 62.6, -2043.0, 29.4);
			NetClient_CoopFP(-2397.1, 44.0, -1993.7, 27.9);
			NetClient_CoopFP(-2705.9, 55.8, -1990.5, 13.1);
			NetClient_CoopFP(-2642.3, 75.1, -2029.3, 20.9);
			NetClient_CoopFP(-2581.7, 64.9, -2065.2, 6.0);
			NetClient_CoopFP(-2565.3, 82.1, -2084.5, 25.4);
			NetClient_CoopFP(-2529.9, 72.3, -2116.8, 28.6);
			NetClient_CoopFP(-2487.6, 77.5, -2108.7, 20.7);
			NetClient_CoopFP(-2476.8, 93.7, -2105.3, 14.9);
			NetClient_CoopFP(-2372.7, 57.2, -1969.9, 15.7);
		break;
		case "Nevis":
			NetClient_CoopFP(-1072.7, 38.7, -650.6, 31.4);
			NetClient_CoopFP(-1080.6, 28.3, -678.3, 33.8);
			NetClient_CoopFP(-1057.5, 28.7, -618.4, 34.2);
			NetClient_CoopFP(-1096.4, 30.3, -631.2, 26.8);
			NetClient_CoopFP(-1005.4, 23.1, -634.8, 32.2);
		break;
		case "Antigua":
			NetClient_CoopFP(-1733.3, 45.5, 939.3, 6.0);
			NetClient_CoopFP(-1689.2, 45.6, 917.1, 25.9);
			NetClient_CoopFP(-1629.4, 45.6, 919.9, 25.6);
			NetClient_CoopFP(-1578.9, 45.6, 922.2, 16.3);
			NetClient_CoopFP(-1538.7, 45.6, 924.0, 15.7);
			NetClient_CoopFP(-1508.3, 45.6, 925.3, 6.0);
			NetClient_CoopFP(-1471.3, 45.6, 943.0, 15.7);
			NetClient_CoopFP(-1448.8, 45.6, 963.4, 6.0);
			NetClient_CoopFP(-1745.7, 45.6, 989.3, 15.9);
			NetClient_CoopFP(-1700.4, 81.1, 1083.5, 26.3);
			NetClient_CoopFP(-1713.2, 66.2, 1033.9, 20.6);
			NetClient_CoopFP(-1711.9, 67.1, 1001.1, 17.4);
			NetClient_CoopFP(-1703.0, 94.6, 969.0, 29.2);
			NetClient_CoopFP(-1646.9, 67.1, 960.5, 31.9);
			NetClient_CoopFP(-1588.4, 66.9, 963.1, 22.2);
			NetClient_CoopFP(-1553.4, 66.2, 964.5, 15.1);
			NetClient_CoopFP(-1496.2, 67.7, 967.7, 15.0);
			NetClient_CoopFP(-1468.1, 66.2, 968.7, 16.6);
			NetClient_CoopFP(-1525.9, 84.5, 963.9, 14.2);
			NetClient_CoopFP(-1437.2, 77.5, 969.4, 16.1);
			NetClient_CoopFP(-1647.1, 84.9, 1002.3, 6.0);
			NetClient_CoopFP(-1647.9, 84.9, 1048.7, 6.0);
			NetClient_CoopFP(-1650.5, 70.6, 1089.1, 26.2);
			NetClient_CoopFP(-1585.1, 70.6, 1091.8, 31.0);
			NetClient_CoopFP(-1709.0, 97.6, 1082.0, 27.0);
			NetClient_CoopFP(-1701.1, 97.6, 1057.9, 19.0);
		break;
		case "Guadeloupe":
			NetClient_CoopFP(-2715.5, 64.7, -2414.1, 29.1);
			NetClient_CoopFP(-2723.0, 63.5, -2459.7, 25.1);
			NetClient_CoopFP(-2710.5, 63.5, -2504.0, 26.7);
			NetClient_CoopFP(-2687.1, 65.6, -2370.2, 25.1);
			NetClient_CoopFP(-2648.4, 65.6, -2349.7, 22.2);
			NetClient_CoopFP(-2569.9, 65.5, -2308.3, 24.1);
			NetClient_CoopFP(-2542.8, 64.3, -2294.0, 7.9);
			NetClient_CoopFP(-2607.3, 74.0, -2325.1, 15.7);
			NetClient_CoopFP(-2609.2, 107.8, -2331.5, 26.1);
			NetClient_CoopFP(-2533.3, 106.2, -2481.4, 29.8);
			NetClient_CoopFP(-2523.3, 74.0, -2484.8, 6.0);
			NetClient_CoopFP(-2622.4, 89.0, -2387.3, 11.2);
			NetClient_CoopFP(-2613.5, 89.0, -2438.3, 23.0);
			NetClient_CoopFP(-2577.2, 89.0, -2463.5, 6.0);
			NetClient_CoopFP(-2602.7, 65.3, -2524.6, 31.4);
			NetClient_CoopFP(-2560.4, 64.5, -2502.3, 18.9);
			NetClient_CoopFP(-2477.6, 67.3, -2441.9, 23.1);
			NetClient_CoopFP(-2451.1, 65.5, -2413.2, 23.1);
			NetClient_CoopFP(-2497.5, 64.3, -2463.4, 9.0);
			NetClient_CoopFP(-2658.9, 62.7, -2534.9, 26.2);
			NetClient_CoopFP(-2696.2, 66.3, -2526.1, 15.7);
		break;
		case "Martinique":
			NetClient_CoopFP(-315.3, 96.2, -315.1, 26.5);
			NetClient_CoopFP(-263.2, 95.3, -439.2, 29.0);
			NetClient_CoopFP(-267.0, 77.0, -435.6, 22.3);
			NetClient_CoopFP(-264.3, 43.3, -438.1, 24.3);
			NetClient_CoopFP(-276.9, 65.9, -392.2, 16.8);
			NetClient_CoopFP(-328.6, 72.6, -355.7, 30.1);
			NetClient_CoopFP(-350.7, 73.5, -313.4, 29.7);
			NetClient_CoopFP(-335.5, 70.7, -279.1, 21.3);
			NetClient_CoopFP(-301.7, 65.7, -235.3, 27.8);
			NetClient_CoopFP(-300.1, 71.4, -189.5, 19.1);
			NetClient_CoopFP(-302.6, 95.5, -176.5, 20.1);
			NetClient_CoopFP(-296.2, 65.7, -132.1, 27.8);
			NetClient_CoopFP(-289.3, 71.4, -87.2, 19.1);
			NetClient_CoopFP(-290.7, 95.4, -74.3, 20.2);
			NetClient_CoopFP(-301.7, 43.5, -233.1, 26.3);
			NetClient_CoopFP(-300.7, 43.5, -188.2, 17.6);
			NetClient_CoopFP(-294.4, 43.3, -125.0, 26.3);
			NetClient_CoopFP(-290.9, 43.7, -74.4, 13.0);
			NetClient_CoopFP(-277.6, 43.5, -388.4, 19.6);
			NetClient_CoopFP(-335.1, 43.9, -348.9, 26.2);
			NetClient_CoopFP(-342.2, 43.5, -292.8, 26.3);
		break;
		case "Hispaniola1":
			NetClient_CoopFP(-1421.1, 53.7, -2968.1, 32.2);
			NetClient_CoopFP(-1396.2, 53.7, -2992.1, 9.0);
			NetClient_CoopFP(-1262.8, 86.5, -3017.8, 14.7);
			NetClient_CoopFP(-1239.1, 84.1, -3009.4, 24.4);
			NetClient_CoopFP(-1377.7, 70.8, -3012.5, 19.2);
			NetClient_CoopFP(-1245.6, 69.8, -3017.4, 29.1);
			NetClient_CoopFP(-1232.4, 70.1, -2915.2, 18.0);
			NetClient_CoopFP(-1231.0, 97.0, -2816.6, 23.3);
			NetClient_CoopFP(-1232.3, 76.0, -2816.5, 18.4);
			NetClient_CoopFP(-1235.6, 52.4, -2847.9, 41.4);
			NetClient_CoopFP(-1329.8, 53.4, -3010.4, 32.0);
			NetClient_CoopFP(-1277.4, 50.6, -3026.6, 31.9);
			NetClient_CoopFP(-1237.1, 53.7, -2888.2, 14.7);
			NetClient_CoopFP(-1238.1, 52.8, -2957.6, 28.8);
			NetClient_CoopFP(-1221.0, 50.2, -2996.0, 18.2);
			NetClient_CoopFP(-1232.3, 49.9, -3031.6, 23.3);
		break;
		case "Hispaniola2":
			NetClient_CoopFP(1599.4, 52.5, -1607.1, 35.2);
			NetClient_CoopFP(1530.2, 47.0, -1598.9, 19.5);
			NetClient_CoopFP(1665.0, 47.0, -1659.7, 30.7);
			NetClient_CoopFP(1659.5, 52.2, -1734.5, 33.2);
			NetClient_CoopFP(1657.2, 55.3, -1681.9, 34.8);
			NetClient_CoopFP(1643.1, 47.2, -1619.5, 21.9);
			NetClient_CoopFP(1548.8, 54.5, -1611.6, 34.0);
			NetClient_CoopFP(1521.0, 62.3, -1598.7, 7.5);
			NetClient_CoopFP(1638.9, 78.5, -1657.0, 32.2);
			NetClient_CoopFP(1630.1, 73.3, -1630.3, 15.1);
			NetClient_CoopFP(1520.7, 55.9, -1686.5, 31.8);
			NetClient_CoopFP(1528.3, 69.0, -1727.7, 27.4);
			NetClient_CoopFP(1521.7, 55.9, -1652.9, 8.5);
			NetClient_CoopFP(1587.8, 53.8, -1748.0, 31.8);
			NetClient_CoopFP(1551.7, 53.8, -1747.1, 11.2);
			NetClient_CoopFP(1522.6, 70.1, -1752.2, 26.6);
		break;
		case "PortoBello":
			NetClient_CoopFP(624.3, 53.2, -345.9, 21.3);
			NetClient_CoopFP(590.4, 52.1, -367.0, 24.4);
			NetClient_CoopFP(584.9, 54.9, -394.0, 16.1);
			NetClient_CoopFP(682.5, 53.1, -344.3, 21.8);
			NetClient_CoopFP(727.8, 53.0, -349.0, 21.6);
			NetClient_CoopFP(760.2, 53.1, -369.0, 13.8);
			NetClient_CoopFP(803.3, 54.0, -398.3, 30.6);
			NetClient_CoopFP(613.2, 80.2, -373.4, 30.1);
			NetClient_CoopFP(649.7, 79.7, -367.5, 22.1);
			NetClient_CoopFP(691.7, 72.2, -400.0, 31.3);
			NetClient_CoopFP(735.6, 75.5, -410.4, 28.2);
			NetClient_CoopFP(784.2, 80.0, -407.6, 36.6);
		break;
		case "Cartahena":
			NetClient_CoopFP(-7.8, 47.6, -508.6, 26.6);
			NetClient_CoopFP(40.3, 44.1, -534.6, 23.8);
			NetClient_CoopFP(-49.3, 43.1, -517.4, 45.5);
			NetClient_CoopFP(32.2, 42.1, -501.8, 22.0);
			NetClient_CoopFP(-52.6, 41.4, -550.3, 15.9);
			NetClient_CoopFP(-11.7, 47.0, -534.8, 20.2);
		break;
		case "Maracaibo":
			NetClient_CoopFP(-773.8, 39.6, -624.2, 24.3);
			NetClient_CoopFP(-778.4, 42.4, -597.1, 16.1);
			NetClient_CoopFP(-781.3, 40.5, -679.0, 21.8);
			NetClient_CoopFP(-792.9, 40.3, -723.0, 21.6);
			NetClient_CoopFP(-817.7, 40.4, -752.0, 13.8);
			NetClient_CoopFP(-853.5, 41.5, -789.8, 30.8);
			NetClient_CoopFP(-794.7, 67.6, -623.6, 27.0);
			NetClient_CoopFP(-837.8, 59.6, -679.6, 31.3);
			NetClient_CoopFP(-854.8, 62.9, -721.3, 28.2);
			NetClient_CoopFP(-859.6, 67.3, -769.8, 36.8);
			NetClient_CoopFP(-792.4, 65.7, -657.7, 6.0);
		break;
		case "Caracas":
			NetClient_CoopFP(141.4, 38.3, 533.7, 32.4);
			NetClient_CoopFP(125.3, 38.0, 579.0, 24.2);
			NetClient_CoopFP(120.7, 38.1, 485.9, 31.7);
			NetClient_CoopFP(67.8, 38.9, 439.0, 33.5);
			NetClient_CoopFP(93.8, 43.7, 460.1, 6.0);
			NetClient_CoopFP(89.7, 64.1, 461.7, 21.9);
			NetClient_CoopFP(20.8, 64.1, 539.9, 21.8);
			NetClient_CoopFP(24.5, 40.3, 547.6, 23.7);
			NetClient_CoopFP(84.9, 53.0, 511.0, 24.9);
			NetClient_CoopFP(60.7, 53.0, 533.7, 15.9);
			NetClient_CoopFP(53.5, 38.2, 572.5, 28.3);
			NetClient_CoopFP(-6.9, 38.3, 506.2, 32.6);
			NetClient_CoopFP(-20.7, 36.4, 481.4, 10.7);
			NetClient_CoopFP(93.6, 38.3, 590.5, 24.0);
		break;
		case "Cumana":
			NetClient_CoopFP(-1260.3, 50.7, 1064.2, 28.5);
			NetClient_CoopFP(-1303.6, 47.3, 1037.8, 28.4);
			NetClient_CoopFP(-1296.1, 52.5, 1001.5, 11.5);
			NetClient_CoopFP(-1264.7, 52.2, 983.4, 11.9);
			NetClient_CoopFP(-1268.5, 66.8, 1029.0, 28.3);
		break;
		case "SantaCatalina":
			NetClient_CoopFP(9.5, 32.2, -115.6, 32.4);
			NetClient_CoopFP(55.8, 32.0, -128.6, 24.2);
			NetClient_CoopFP(-17.6, 32.1, -71.1, 31.7);
			NetClient_CoopFP(-25.3, 32.9, -0.9, 33.5);
			NetClient_CoopFP(-23.1, 37.7, -34.3, 6.0);
			NetClient_CoopFP(-19.4, 58.1, -31.8, 21.9);
			NetClient_CoopFP(84.2, 58.1, -20.7, 21.8);
			NetClient_CoopFP(88.3, 34.3, -28.2, 23.7);
			NetClient_CoopFP(23.6, 47.0, -56.4, 24.9);
			NetClient_CoopFP(56.1, 47.0, -49.7, 15.9);
			NetClient_CoopFP(91.9, 32.2, -66.2, 28.3);
			NetClient_CoopFP(72.7, 32.2, 21.4, 32.6);
			NetClient_CoopFP(60.4, 30.4, 46.9, 10.7);
			NetClient_CoopFP(83.5, 32.3, -109.3, 24.0);
		break;
		case "Beliz":
			NetClient_CoopFP(-1704.5, 47.1, -2276.8, 28.5);
			NetClient_CoopFP(-1686.7, 43.6, -2229.3, 28.4);
			NetClient_CoopFP(-1715.0, 48.8, -2205.4, 11.5);
			NetClient_CoopFP(-1750.9, 48.5, -2210.5, 11.9);
			NetClient_CoopFP(-1719.7, 63.1, -2244.0, 28.3);
		break;
	}
	Trace("COOP s63: the fort of " + sI + " has " + NCCoopFortPts.n + " groups of cannons for the crosshair");
}

// ------------------------------------------------------------------------------------------------
// s64: the encounters of the host on our map move smoothly (they jumped at every message, 4 a second): the place of the
// message is the target, the speed is the mean of two, every frame the shown place goes there (as the ship of the host)
// ------------------------------------------------------------------------------------------------
int iNCCoopMapEncTickAt = 0;

void NetClient_CoopMapEncIn(string sH, int j, float fX, float fZ, float fAy)
{
	int iNowI = Net_GetTickCount();
	if (CheckAttribute(&NCCoopMapE, sH + ".rat"))
	{
		int iDtI = iNowI - sti(NCCoopMapE.(sH).rat);
		float fVX = 0.0;
		float fVZ = 0.0;
		if (iDtI >= 20 && iDtI <= 1500)
		{
			float fDXI = fX - stf(NCCoopMapE.(sH).tx);
			float fDZI = fZ - stf(NCCoopMapE.(sH).tz);
			if (fDXI * fDXI + fDZI * fDZI < 400.0)
			{
				fVX = (stf(NCCoopMapE.(sH).vx) + fDXI / makefloat(iDtI)) * 0.5;
				fVZ = (stf(NCCoopMapE.(sH).vz) + fDZI / makefloat(iDtI)) * 0.5;
			}
		}
		NCCoopMapE.(sH).vx = fVX;
		NCCoopMapE.(sH).vz = fVZ;
	}
	else
	{
		NCCoopMapE.(sH).vx = 0.0;
		NCCoopMapE.(sH).vz = 0.0;
		NCCoopMapE.(sH).dx = fX;
		NCCoopMapE.(sH).dz = fZ;
		NCCoopMapE.(sH).day = fAy;
		NetClient_CoopMapPut(j, fX, fZ, fAy);
	}
	NCCoopMapE.(sH).tx = fX;
	NCCoopMapE.(sH).tz = fZ;
	NCCoopMapE.(sH).tay = fAy;
	NCCoopMapE.(sH).rat = iNowI;
	NCCoopMapE.(sH).j = j;
}

void NetClient_CoopMapEncTick()
{
	if (!IsEntity(&worldMap)) { return; }
	int iNowE = Net_GetTickCount();
	int iFrmE = iNowE - iNCCoopMapEncTickAt;
	iNCCoopMapEncTickAt = iNowE;
	if (iFrmE < 1) { iFrmE = 1; }
	if (iFrmE > 200) { iFrmE = 200; }
	float fKE = makefloat(iFrmE) / 120.0;
	if (fKE > 1.0) { fKE = 1.0; }
	aref aE, aO;
	makearef(aE, NCCoopMapE);
	int iE = GetAttributesNum(aE);
	int iJ, iDtE;
	float fTX, fTZ, fDX, fDZ, fA, fNX, fNZ, fNA;
	for (int k=0; k<iE; k++)
	{
		aO = GetAttributeN(aE, k);
		if (!CheckAttribute(aO, "rat")) { continue; }
		if (!CheckAttribute(aO, "j")) { continue; }
		if (!CheckAttribute(aO, "cid")) { continue; }
		iJ = sti(aO.j);
		worldMap.encounter.cur = iJ;
		if (sti(worldMap.encounter.cur) != iJ) { continue; }
		if (!CheckAttribute(&worldMap, "encounter.id")) { continue; }
		if (worldMap.encounter.id != aO.cid) { continue; }
		iDtE = iNowE - sti(aO.rat);
		if (iDtE < 0) { iDtE = 0; }
		if (iDtE > 400) { iDtE = 400; }
		fTX = stf(aO.tx) + stf(aO.vx) * makefloat(iDtE);
		fTZ = stf(aO.tz) + stf(aO.vz) * makefloat(iDtE);
		fDX = fTX - stf(aO.dx);
		fDZ = fTZ - stf(aO.dz);
		if (fDX * fDX + fDZ * fDZ > 400.0)
		{
			fNX = fTX;
			fNZ = fTZ;
			fNA = stf(aO.tay);
		}
		else
		{
			fNX = stf(aO.dx) + fDX * fKE;
			fNZ = stf(aO.dz) + fDZ * fKE;
			fA = stf(aO.tay) - stf(aO.day);
			while (fA > PI) { fA = fA - PIm2; }
			while (fA < -PI) { fA = fA + PIm2; }
			fNA = stf(aO.day) + fA * fKE;
		}
		aO.dx = fNX;
		aO.dz = fNZ;
		aO.day = fNA;
		NetClient_CoopMapPut(iJ, fNX, fNZ, fNA);
	}
}

// s67: a mast of a ship of the sea of the host falls (net\coop\CoopHostSea.c CoopSea_MastEv): the net ship drops it (MastFall, as
// client\OnShip.c NetClient_OnShipMastFall)
void NetClient_CoopSeaMast(int iMsg)
{
	int iGen = NMGetWord(iMsg);
	int j = NMGetByte(iMsg);
	int iMast = NMGetByte(iMsg);
	if (!bNCCoopSea) { return; }
	if (iGen != iNCCoopSeaGen) { return; }
	int wID = COOP_HOST_ID + j;
	if (wID >= NET_MAXCLIENTS) { return; }
	if (!IsEntity(&NCClients[wID])) { return; }
	NCClients[wID].MastFall = iMast;
	if (CheckAttribute(&NCClients[wID], "Ship.Pos.x")) { Play3DSound("mast_fall", stf(NCClients[wID].Ship.Pos.x), stf(NCClients[wID].Ship.Pos.y), stf(NCClients[wID].Ship.Pos.z)); }
	Trace("COOP s67: the mast " + iMast + " of the slot " + j + " falls");
}

// s67: the storms of the map of the host: as many here (their places are of this map, the time the longest of his)
int iNCCoopStormAt = 0;
void NetClient_CoopMapStorm(int iN, float fT)
{
	int iHave = 0;
	if (CheckAttribute(&worldMap, "storm.num")) { iHave = sti(worldMap.storm.num); }
	if (iN <= iHave) { return; }
	int iNow = Net_GetTickCount();
	if (iNow - iNCCoopStormAt < 5000 && iNow >= iNCCoopStormAt) { return; }
	iNCCoopStormAt = iNow;
	if (fT < 10.0) { fT = 60.0; }
	SendMessage(&worldMap, "llf", MSG_WORLDMAP_CREATESTORM_TIME, 1, fT);
	Trace("COOP s67: a storm of the host on the map (" + iN + " of his, " + iHave + " here, " + fT + " s)");
}

// ================================================================================================
// s68: the dialogs in the name of the host (his server switch "Игроки говорят за хоста"): LMB at the copy of an NPC of the host
// (net\Land.c NetLand_CtrlOn ChrAction) asks the host; dialog.c of the host runs the dialog, its texts come as the page 9
// (NCCoopPg.p9: text, head, sex, name, l0..l15 or end + why). They are shown with the window of single player (the entity
// "dialog" with Text / Links), a link chosen goes to the host by its number. A new text makes the window again (the entity
// reads the texts when it starts). The extra link "[Прервать разговор]" ends it here.
// ================================================================================================

void NetClient_CoopDlgSend(int iAct, int iArg)
{
	if (!bNCCoop || !bNetClientConnected) { return; }
	int iGen = 0;
	if (CheckAttribute(&oNetNpcs, "gen")) { iGen = sti(oNetNpcs.gen); }
	if (bNCCoopSolo) { if (CheckAttribute(&NCCoopState, "LandSet")) { iGen = sti(NCCoopState.LandSet); } }		// s73: the set of our own location
	int iSMsg = NetClient_CoopNewMsg(NSC_COOP_DLG);
	NMAddByte(iSMsg, iAct);
	NMAddWord(iSMsg, iGen);
	NMAddByte(iSMsg, iArg);
	NetClient_CoopSend(iSMsg);
	Trace("COOP s68: dialog act " + iAct + " arg " + iArg + " to the host");
}

// LMB (ChrAction) on land, not in the fight mode: the nearest copy of an NPC of the host (2.5 m)
void NetClient_CoopDlgKey()
{
	if (!bNCCoop || !bNetClientConnected || !bNetLandActive) { return; }
	if (!bNCCoopDlgOk && !bNCCoopWalk) { return; }
	if (bNCCoopDlg || bNCCoopDlgWant) { return; }
	if (!bNCCoopDlgOk)		// s76: no dialogs for the host, the doors of his ship only
	{
		int iNowW = Net_GetTickCount();
		int iAgoW = iNowW - iNCCoopDlgAskAt;
		if (iAgoW >= 0 && iAgoW < 1500) { return; }
		ref mcW = GetMainCharacter();
		if (!IsEntity(mcW)) { return; }
		float fXw = 0.0;
		float fYw = 0.0;
		float fZw = 0.0;
		if (GetCharacterPos(mcW, &fXw, &fYw, &fZw)) { NetClient_CoopDoorKey(iNowW, fXw, fZw); }
		return;
	}
	int iNow = Net_GetTickCount();
	int iAgo = iNow - iNCCoopDlgAskAt;
	if (iAgo >= 0 && iAgo < 1500) { return; }
	ref mc = GetMainCharacter();
	if (!IsEntity(mc)) { return; }
	if (SendMessage(mc, "ls", MSG_CHARACTER_EX_MSG, "IsFightMode") != 0) { return; }
	float fX, fY, fZ, fX2, fY2, fZ2, fD;
	if (!GetCharacterPos(mc, &fX, &fY, &fZ)) { return; }
	if (bNCCoopSolo) { NetClient_CoopSoloDlgKey(iNow, fX, fZ); return; }		// s73
	float fAyMe = 0.0;
	GetCharacterAy(mc, &fAyMe);
	float fSc = 0.0;
	float fBest = 100.0;
	int kBest = -1;
	int k, iC;
	for (k=0; k<NET_NPC_MAX; k++)
	{
		if (bNCCoopSolo) { iC = NetClient_CoopSoloChr(k); }		// s72: the NPC of our own location are characters of ours
		else { iC = NetLand_NpcPupChr(k); }
		if (iC < 0) { continue; }
		if (bNCCoopSolo)
		{
			if (LAi_IsDead(&Characters[iC])) { continue; }
			if (SendMessage(&Characters[iC], "ls", MSG_CHARACTER_EX_MSG, "IsFightMode") != 0) { continue; }
		}
		if (CheckAttribute(&Characters[iC], "NetLandNpcDead")) { continue; }
		if (NetLand_NpcAngry(&Characters[iC])) { continue; }
		if (!GetCharacterPos(&Characters[iC], &fX2, &fY2, &fZ2)) { continue; }
		fSc = NetClient_CoopFaceScore(fX, fZ, fAyMe, fX2, fZ2, 2.5);		// s76: in front of us, near
		if (fSc < 0.0) { continue; }
		if (fSc < fBest) { fBest = fSc; kBest = k; }
	}
	if (NetClient_CoopDoorFind(fX, fZ, fAyMe) != "") { if (kBest < 0 || fNCCoopDoorSc < fBest) { NetClient_CoopDoorKey(iNow, fX, fZ); return; } }		// s76
	if (kBest < 0) { NetClient_CoopDoorKey(iNow, fX, fZ); return; }		// s69: no one here: a door?
	iNCCoopDlgAskAt = iNow;
	iNCCoopDlgK = kBest;
	iNCCoopDlgStepAt = iNow;
	bNCCoopDlgWait = true;
	NetClient_CoopDlgSend(1, kBest);
}

// the page 9 is here
void NetClient_CoopDlgPage()
{
	if (!CheckAttribute(&NCCoopPg, "p9")) { return; }
	aref arP;
	makearef(arP, NCCoopPg.p9);
	bNCCoopDlgWait = false;
	if (CheckAttribute(arP, "end"))
	{
		string sWhy = "";
		if (CheckAttribute(arP, "why")) { sWhy = arP.why; }
		NetClient_CoopDlgClose();
		if (sWhy != "" && sWhy != "-") { Log_SetStringToLog(sWhy); }
		return;
	}
	if (!bNetLandActive) { NetClient_CoopDlgSend(3, 0); NetClient_CoopDlgClose(); return; }
	if (bNCCoopDlg) { DeleteClass(&Dialog); }		// the window again with the new texts (the next frame)
	bNCCoopDlgWant = true;
	SetEventHandler("NetClient_CoopDlgMake", "NetClient_CoopDlgMake", 0);
	PostEvent("NetClient_CoopDlgMake", 1);
}

void NetClient_CoopDlgMake()
{
	if (!bNCCoopDlgWant) { return; }
	bNCCoopDlgWant = false;
	if (!CheckAttribute(&NCCoopPg, "p9.text")) { return; }
	aref arP;
	makearef(arP, NCCoopPg.p9);
	ref mc = GetMainCharacter();
	int iC = NetClient_CoopDlgChr();		// s73
	if (iC < 0 || !IsEntity(mc) || !bNetLandActive)
	{
		NetClient_CoopDlgSend(3, 0);
		NetClient_CoopDlgClose();
		return;
	}
	string sHead = "";
	if (CheckAttribute(arP, "head")) { sHead = arP.head; }
	if (sHead == "") { if (CheckAttribute(&Characters[iC], "headModel")) { sHead = Characters[iC].headModel; } }
	string sSex = "man";
	if (CheckAttribute(arP, "sex")) { sSex = arP.sex; }
	if (CheckAttribute(arP, "name")) { if (arP.name != "") { Characters[iC].name = arP.name; Characters[iC].lastname = ""; } }		// s76: the window shows it
	if (CheckAttribute(&NetClient, "NickName")) { if (!CheckAttribute(mc, "name") || mc.name == "") { mc.name = NetClient.NickName; mc.lastname = ""; } }
	if (dialogRun)		// s90g: a dialog of our own game is open: no second window over it
	{
		Trace("COOP s90g: a host dialog page while an own dialog runs: refused");
		NetClient_CoopDlgSend(3, 0);
		NetClient_CoopDlgClose();
		return;
	}
	if (IsEntity(&Dialog)) { DeleteClass(&Dialog); Trace("COOP s90g: an old dialog window deleted before the new one"); }
	CreateEntity(&Dialog, "dialog");
	DeleteAttribute(&Dialog, "Links");
	DeleteAttribute(&Dialog, "Text");
	Dialog.headModel = sHead;
	Dialog.gender = sSex;
	object oDcMe = GetCharacterModel(mc);
	SendMessage(&Dialog, "lii", 0, mc, &oDcMe);
	object oDcHim = GetCharacterModel(Characters[iC]);
	SendMessage(&Dialog, "lii", 1, &Characters[iC], &oDcHim);
	LayerCreate("realize", 1);
	LayerSetRealize("realize", 1);
	LayerAddObject("realize", Dialog, -256);
	Dialog.Text = arP.text;
	int i;
	string sL;
	for (i=0; i<16; i++)
	{
		sL = "l" + i;
		if (!CheckAttribute(arP, sL)) { continue; }
		Dialog.Links.(sL) = arP.(sL);
		Dialog.Links.(sL).go = "coop" + i;
	}
	Dialog.Links.lx = "[Прервать разговор]";
	Dialog.Links.lx.go = "coopx";
	Dialog.CurrentNode = "coop";
	if (!bNCCoopDlg) { SendMessage(mc, "lsl", MSG_CHARACTER_EX_MSG, "InDialog", 1); }
	if (!bNCCoopDlgEvOn)
	{
		bNCCoopDlgEvOn = true;
		DelEventHandler("DialogEvent", "ProcessDialogEvent");		// a single player dialog of this game before leaves them
		DelEventHandler("DialogEvent", "Dialog_CoopEv");
		SetEventHandler("DialogEvent", "NetClient_CoopDlgEv", 0);
		SetEventHandler("NetClient_CoopDlgLater", "NetClient_CoopDlgLater", 0);
	}
	bNCCoopDlg = true;
	iNCCoopDlgStepAt = Net_GetTickCount();
	NetClient_CoopDlgFreeze(mc, iC);
}

// s90g: in an own location (the host is away) the NPC is of our game and walks on: it stands like in a single player dialog
void NetClient_CoopDlgFreeze(ref mc, int iC)
{
	if (!bNCCoopSolo || !bNCCoopSoloLead) { return; }
	if (iNCCoopDlgFrz == iC) { return; }
	if (iNCCoopDlgFrz >= 0) { NetClient_CoopDlgUnfreeze(); }
	if (!CheckAttribute(&Characters[iC], "chr_ai.type")) { return; }
	if (Characters[iC].chr_ai.type == "") { return; }
	LAi_Character_StartDialog(mc, &Characters[iC]);
	iNCCoopDlgFrz = iC;
}

void NetClient_CoopDlgUnfreeze()
{
	int iFzC = iNCCoopDlgFrz;
	iNCCoopDlgFrz = -1;
	if (iFzC < 0 || iFzC >= TOTAL_CHARACTERS) { return; }
	if (!IsEntity(&Characters[iFzC])) { return; }
	ref mc = GetMainCharacter();
	if (!IsEntity(mc)) { return; }
	if (!CheckAttribute(&Characters[iFzC], "chr_ai.type")) { return; }
	LAi_Character_EndDialog(mc, &Characters[iFzC]);
}

// the engine has set CurrentNode = the go of the link and sends the event: the answer goes later (not inside the engine call)
void NetClient_CoopDlgEv()
{
	if (!bNCCoopDlg) { return; }
	string sN = "";
	if (CheckAttribute(&Dialog, "CurrentNode")) { sN = Dialog.CurrentNode; }
	iNCCoopDlgPick = -2;
	if (sN == "coopx") { iNCCoopDlgPick = -1; }
	else
	{
		int iLen = strlen(sN);
		if (iLen > 4) { if (strcut(sN, 0, 3) == "coop") { iNCCoopDlgPick = sti(strcut(sN, 4, iLen - 1)); } }
	}
	Dialog.CurrentNode = "coop";
	PostEvent("NetClient_CoopDlgLater", 1);
}

void NetClient_CoopDlgLater()
{
	if (!bNCCoopDlg) { return; }
	int k = iNCCoopDlgPick;
	iNCCoopDlgPick = -2;
	if (k == -2) { return; }
	if (k == -1) { NetClient_CoopDlgSend(3, 0); NetClient_CoopDlgClose(); return; }
	if (bNCCoopDlgWait) { return; }		// one answer at a time
	bNCCoopDlgWait = true;
	iNCCoopDlgStepAt = Net_GetTickCount();
	NetClient_CoopDlgSend(2, k);
}

void NetClient_CoopDlgClose()
{
	bNCCoopDlgWant = false;
	bNCCoopDlgWait = false;
	NetClient_CoopDlgUnfreeze();		// s90g
	if (!bNCCoopDlg) { return; }
	bNCCoopDlg = false;
	DeleteClass(&Dialog);
	ref mc = GetMainCharacter();
	if (IsEntity(mc)) { SendMessage(mc, "lsl", MSG_CHARACTER_EX_MSG, "InDialog", 0); }
	if (bNCCoopDlgEvOn)
	{
		bNCCoopDlgEvOn = false;
		DelEventHandler("DialogEvent", "NetClient_CoopDlgEv");
	}
	Trace("COOP s68: the dialog window is closed");
}

// once a second (NetClient_CoopWatch): the window goes when we leave, fight or the host does not answer
void NetClient_CoopDlgTick()
{
	int iNow = Net_GetTickCount();
	ref mc0 = GetMainCharacter();
	if (bNCCoopDlgWait && !bNCCoopDlg)		// the first answer of the host does not come
	{
		int iA0 = iNow - iNCCoopDlgStepAt;
		if (iA0 > 10000 || iA0 < 0) { bNCCoopDlgWait = false; Log_SetStringToLog("Хост не ответил на разговор"); }
		return;
	}
	if (!bNCCoopDlg)
	{
		bool bStray = IsEntity(&Dialog);
		if (bNCCoopDlgWant || dialogRun) { bStray = false; }
		if (bStray)		// s90g: a window of no dialog (two windows with Jackman: one stayed till the sea)
		{
			DeleteClass(&Dialog);
			if (IsEntity(mc0)) { SendMessage(mc0, "lsl", MSG_CHARACTER_EX_MSG, "InDialog", 0); }
			Trace("COOP s90g: a stray dialog window deleted");
		}
		if (iNCCoopDlgFrz >= 0) { NetClient_CoopDlgUnfreeze(); }
		return;
	}
	string sWhy = "";
	ref mc = GetMainCharacter();
	if (!bNetLandActive || !IsEntity(mc)) { sWhy = "-"; }
	int iC = NetClient_CoopDlgChr();		// s73
	if (iC < 0) { sWhy = "Собеседник ушёл"; }
	if (sWhy == "")
	{
		if (SendMessage(mc, "ls", MSG_CHARACTER_EX_MSG, "IsFightMode") != 0) { sWhy = "-"; }
		float fX, fY, fZ, fX2, fY2, fZ2;
		if (GetCharacterPos(mc, &fX, &fY, &fZ) && GetCharacterPos(&Characters[iC], &fX2, &fY2, &fZ2))
		{
			if (GetDistance2D(fX, fZ, fX2, fZ2) > 6.0) { sWhy = "Вы отошли от собеседника"; }
		}
	}
	if (bNCCoopDlgWait)
	{
		int iA = iNow - iNCCoopDlgStepAt;
		if (iA > 10000 || iA < 0) { sWhy = "Хост не отвечает"; }
	}
	if (sWhy == "") { return; }
	NetClient_CoopDlgSend(3, 0);
	NetClient_CoopDlgClose();
	if (sWhy != "-") { Log_SetStringToLog(sWhy); }
}

// ================================================================================================
// s69: the store window of the host (page 10, net\interfaces\CoopStore.c), the doors (LMB at a reload locator)
// ================================================================================================
void NetClient_CoopRemoteSend(int iKind, int iOp, int iArg, int iQ, string sS)
{
	if (!bNCCoop || !bNetClientConnected) { return; }
	int iSMsg = NetClient_CoopNewMsg(NSC_COOP_REMOTE);
	NMAddByte(iSMsg, iKind);
	NMAddByte(iSMsg, iOp);
	NMAddWord(iSMsg, iArg);
	NMAddDword(iSMsg, iQ);
	NMAddString(iSMsg, sS, 48);
	NetClient_CoopSend(iSMsg);
	Trace("COOP s69: remote " + iKind + " op " + iOp + " arg " + iArg + " q " + iQ + " <" + sS + ">");
}

void NetClient_CoopStoreShown(bool bOn)
{
	bNCCoopStoreWnd = bOn;
}

void NetClient_CoopStorePage()
{
	NetClient_CoopDlgClose();		// the dialog with the trader has ended (its end page was replaced by this one)
	if (bNCCoopStoreWnd) { Event("NetCoopStore_Refresh"); return; }
	if (CheckAttribute(&NCCoopPg, "p10.end"))
	{
		if (CheckAttribute(&NCCoopPg, "p10.msg")) { if (NCCoopPg.p10.msg != "") { Log_SetStringToLog(NCCoopPg.p10.msg); } }
		return;
	}
	if (!bNetLandActive) { NetClient_CoopRemoteSend(1, 3, 0, 0, ""); return; }
	bool bL = false;
	if (CheckAttribute(&InterfaceStates, "Launched")) { bL = sti(InterfaceStates.Launched); }
	if (bL)
	{
		NetClient_CoopRemoteSend(1, 3, 0, 0, "");
		Log_SetStringToLog("Магазин хоста: закройте окно и поговорите с торговцем снова");
		return;
	}
	Interfaces[INTERFACE_NET_DUMP].SectionName = "GPK\net\interfaces\CoopStore.c";
	Interfaces[INTERFACE_NET_DUMP].IniFile = "RESOURCE\INI\INTERFACES\store.ini";
	if (procInterfacePrepare(INTERFACE_NET_DUMP))
	{
		nPrevInterface = -1;
		CurrentInterface = INTERFACE_NET_DUMP;
		NetClient_CoopStoreShown(true);
		InitInterface(Interfaces[CurrentInterface].IniFile);
		NetLand_KeepSceneBehind();
	}
}

// the nearest reload locator (2 m) of our location: the host goes through it with everybody
void NetClient_CoopDoorKey(int iNow, float fX, float fZ)
{
	float fAyMe = 0.0;		// s76: the door in front of us
	if (IsEntity(GetMainCharacter())) { GetCharacterAy(GetMainCharacter(), &fAyMe); }
	string sBest = NetClient_CoopDoorFind(fX, fZ, fAyMe);
	if (sBest == "") { return; }
	string sLoc = "";
	if (CheckAttribute(loadedLocation, "id")) { sLoc = loadedLocation.id; }
	iNCCoopDlgAskAt = iNow;
	NetClient_CoopRemoteSend(2, 1, 0, 0, sLoc + "|" + sBest);
	Log_SetStringToLog("Просим хоста пройти через " + sBest);
}

// ================================================================================================
// s70: a location of our own (the host has one location loaded; net\coop\CoopHost.c CoopSolo_*). We load it ourselves at
// the door we went through; the host sends the NPC that live there (NSC_COOP_SOLONPC) as copies at their locators, the
// dialogs with them go to the host as the ones with his NPC. sLoc "" = back to the host (his location comes with
// NSC_COOP_LAND; sLct: the door where we come in, "" = where we stand / at the host)
// ================================================================================================
void NetClient_CoopSolo(string sLoc, string sLct, int iGen)
{
	if (!bNCCoop) { return; }
	NetClient_CoopSoloDrop();		// s72: the NPC of the last own location (characters of ours)
	DeleteAttribute(&NCCoopSoloNpc, "");
	bNCCoopSoloLead = false;		// s73: NSC_COOP_SOLOLEAD comes after NSC_COOP_SOLO
	iNCCoopSoloLeadW = -1;
	iNCCoopSoloPeers = 0;
	DeleteAttribute(&NCCoopSoloMap, "");
	NetClient_CoopFxFlush();		// s74
	iNCCoopLDlgW = -1;
	bNCCoopBoxWait = false;
	sNCCoopSoloLct = sLct;
	if (bNCCoopDlg || bNCCoopDlgWait) { NetClient_CoopDlgClose(); }
	if (sLoc == "")
	{
		if (!bNCCoopSolo) { return; }
		bNCCoopSolo = false;
		bNCCoopWalk = false;		// s75: his sea comes again (NSC_COOP_SEA every 3 s)
		Trace("COOP s70: back to the location of the host (door " + sLct + ")");
		Log_SetStringToLog("Вы снова в локации хоста");
		return;
	}
	if (sLct == "#stay")		// s90: the host has gone on (the checkbox): this location is our own now, no load
	{
		sNCCoopSoloLct = "";
		sLct = "";
		bool bStayHere = false;
		if (bNetLandActive) { if (sNetLandLoc == sLoc) { bStayHere = true; } }
		if (bStayHere)
		{
			bNCCoopSolo = true;
			NCCoopState.LandSet = iGen;
			NetLand_PlayerLeft(COOP_HOST_ID);
			NetLand_NpcReset();
			Trace("COOP s90: we stay in " + sLoc + " (the host has gone on), set " + iGen);
			Log_SetStringToLog("Хост ушёл в другую локацию, вы остались здесь. Идите к нему сами или /host в чате");
			return;
		}
	}
	bNCCoopSolo = true;
	NCCoopState.LandSet = iGen;
	Trace("COOP s70: a location of our own: " + sLoc + " at " + sLct + ", set " + iGen);
	if (NetClient_CoopSeaOn())		// s75: down into the ship of the host while he sails: the sea goes, the location a moment later
	{
		NetClient_CoopSeaStop();
		bNCCoopWalk = true;
		sNCCoopWalkLoc = sLoc;
		SetEventHandler("NetClient_CoopWalkGo", "NetClient_CoopWalkGo", 0);
		PostEvent("NetClient_CoopWalkGo", 800);
		Log_SetStringToLog("Вы спускаетесь в каюту, хост у руля. Назад в море: Enter - выйти на палубу (или /host)");
		return;
	}
	if (bNCCoopItWnd) { Event("NetCoopItems_Close"); }
	if (bNCCoopInfoWnd) { Event("NetCoopItems_Close"); }
	if (bNetLandActive) { NetLand_ClientStop(); }
	sNetLandWeather = "";
	iNetLandBudgetOverride = 1000000;
	NetLand_NpcReset();
	NetLand_StartLocal(sLoc, 0, 0, 0, 0, 0, 0);
	Log_SetStringToLog("Вы ушли один (хост остался). Назад к хосту: дверь в его локацию или /host в чате");
}

void NetClient_CoopSoloNpc(int iMsg)
{
	int iGen = NMGetWord(iMsg);
	int iCnt = NMGetByte(iMsg);
	bool bUse = bNCCoopSolo;
	if (bUse)
	{
		if (!CheckAttribute(&NCCoopState, "LandSet")) { bUse = false; }
		else { if (sti(NCCoopState.LandSet) != iGen) { bUse = false; } }
	}
	int i, k, iHp, iHpM, iRank, iNat;
	string sN, sModel, sAni, sSex, sBlade, sG, sL, sType, sGrp, sName;
	float fH;
	int iNow = Net_GetTickCount();
	for (i=0; i<iCnt; i++)
	{
		k = NMGetByte(iMsg);
		sModel = NMGetString(iMsg);
		sAni = NMGetString(iMsg);
		sSex = NMGetString(iMsg);
		sBlade = NMGetString(iMsg);
		fH = NMGetFloat(iMsg);
		sG = NMGetString(iMsg);
		sL = NMGetString(iMsg);
		sType = NMGetString(iMsg);		// s72
		sGrp = NMGetString(iMsg);
		sName = NMGetString(iMsg);
		iHp = NMGetWord(iMsg);
		iHpM = NMGetWord(iMsg);
		iRank = NMGetByte(iMsg);
		iNat = NMGetByte(iMsg);
		if (!bUse) { continue; }
		sN = "n" + k;
		if (CheckAttribute(&NCCoopSoloNpc, sN + ".model"))
		{
			if (NCCoopSoloNpc.(sN).model != sModel) { NetClient_CoopSoloDropK(k); }		// another NPC in this place of the list
		}
		NCCoopSoloNpc.(sN).model = sModel;
		NCCoopSoloNpc.(sN).anim = sAni;
		NCCoopSoloNpc.(sN).sex = sSex;
		NCCoopSoloNpc.(sN).blade = sBlade;
		NCCoopSoloNpc.(sN).h = fH;
		NCCoopSoloNpc.(sN).g = sG;
		NCCoopSoloNpc.(sN).l = sL;
		NCCoopSoloNpc.(sN).type = sType;
		NCCoopSoloNpc.(sN).grp = sGrp;
		NCCoopSoloNpc.(sN).name = sName;
		NCCoopSoloNpc.(sN).hp = iHp;
		NCCoopSoloNpc.(sN).hpm = iHpM;
		NCCoopSoloNpc.(sN).rank = iRank;
		NCCoopSoloNpc.(sN).nat = iNat;
		NCCoopSoloNpc.(sN).lt = iNow;
		DeleteAttribute(&NCCoopSoloNpc, sN + ".gone");
	}
	if (bUse) { NetClient_CoopSoloPut(); }
}

// s72: the NPC of the host in our own location are characters of ours with the AI of their type at their locators: they walk,
// sit, stand behind the counter, fight back (the single player of our machine). A dialog with one asks the host
// (NetClient_CoopDlgKey), its death goes to him (NetClient_CoopSoloTick). The townsfolk, the soldiers and the encounters there
// are the ones our own game makes (net\LandNpc.c NetLand_NpcSoloKeep)
void NetClient_CoopSoloPut()
{
	if (!bNCCoopSolo || !bNetLandActive || !bNetLandLocReady) { return; }
	if (!bNCCoopSoloLead) { return; }		// s73: the leader makes them, we see his copies
	int iGen = sti(NCCoopState.LandSet);
	bool bNew = true;
	if (CheckAttribute(&oNetNpcs, "gen")) { if (sti(oNetNpcs.gen) == iGen) { bNew = false; } }
	if (bNew)
	{
		NetLand_NpcNewGen(iGen);		// the copies of the location of the host go; the set of the dialogs
		NetLand_NpcHideOwn();		// the persistent characters of our game go (the host sends his own)
	}
	aref aL, aE;
	makearef(aL, NCCoopSoloNpc);
	int n = GetAttributesNum(aL);
	int i, k;
	string sN, sG, sL;
	for (i=0; i<n; i++)
	{
		aE = GetAttributeN(aL, i);
		sN = GetAttributeName(aE);
		if (strlen(sN) < 2) { continue; }
		if (!CheckAttribute(aE, "model")) { continue; }
		k = sti(strcut(sN, 1, strlen(sN) - 1));
		if (CheckAttribute(aE, "dead")) { continue; }
		if (CheckAttribute(aE, "gone")) { continue; }
		if (NetClient_CoopSoloChr(k) >= 0) { continue; }
		sG = aE.g;
		sL = aE.l;
		if (!CheckAttribute(loadedLocation, "locators." + sG + "." + sL + ".x"))
		{
			if (!CheckAttribute(aE, "nolog")) { aE.nolog = 1; Trace("COOP s70: no locator " + sG + "." + sL + " here for the NPC " + k + " (" + aE.model + ")"); }
			continue;
		}
		NetClient_CoopSoloMake(k, aE);
	}
}

int NetClient_CoopSoloChr(int k)
{
	string sN = "n" + k;
	if (!CheckAttribute(&NCCoopSoloNpc, sN + ".chr")) { return -1; }
	int iC = sti(NCCoopSoloNpc.(sN).chr);
	if (iC < 0 || iC >= TOTAL_CHARACTERS) { return -1; }
	if (!IsEntity(&Characters[iC])) { return -1; }
	if (!CheckAttribute(&Characters[iC], "CoopSoloK")) { return -1; }
	if (sti(Characters[iC].CoopSoloK) != k) { return -1; }
	return iC;
}

int NetClient_CoopSoloMake(int k, aref aE)
{
	if (LAi_numloginedcharacters >= NET_LAND_CHARS_MAX) { return -1; }
	string sId = "CoopSoloN_" + k;
	int iOld = GetCharacterIndex(sId);
	if (iOld >= 0) { NetClient_CoopSoloDropChr(iOld); }
	int iNat = sti(aE.nat);
	if (iNat < 0 || iNat >= MAX_NATIONS) { iNat = PIRATE; }
	int iRank = sti(aE.rank);
	if (iRank < 1) { iRank = 1; }
	int iChr = NPC_GenerateCharacter(sId, aE.model, aE.sex, aE.anim, iRank, iNat, 0, false);
	if (iChr < 0) { return -1; }
	ref ch = &Characters[iChr];
	ch.CoopSoloK = k;
	ch.model.height = stf(aE.h);
	DeleteAttribute(ch, "model.animfile");
	ch.name = aE.name;
	ch.lastname = "";
	float fM = stf(aE.hpm);
	if (fM < 1.0) { fM = 100.0; }
	float fC = stf(aE.hp);
	if (fC < 1.0 || fC > fM) { fC = fM; }
	LAi_SetHP(ch, fC, fM);
	string sBl = aE.blade;
	if (sBl != "")
	{
		if (GetItemIndex(sBl) >= 0)
		{
			GiveItem2Character(ch, sBl);
			EquipCharacterByItem(ch, sBl);
		}
	}
	NetClient_CoopSoloType(ch, aE.type);
	string sGrp = aE.grp;
	if (sGrp != "") { LAi_group_MoveCharacter(ch, sGrp); }
	LAi_CharacterDisableDialog(ch);		// the dialog goes to the host (NetClient_CoopDlgKey)
	ChangeCharacterAddressGroup(ch, sNetLandLoc, aE.g, aE.l);
	if (!IsEntity(ch))
	{
		NetClient_CoopSoloDropChr(iChr);
		Trace("COOP s72: the NPC " + k + " (" + aE.model + ") is not made: " + LAi_numloginedcharacters + " characters here");
		return -1;
	}
	if (aE.anim == "mushketer") { ch.CoopSoloMushAt = Net_GetTickCount() + 500; }		// the musket when it has a body
	aE.chr = iChr;
	return iChr;
}

// the AI of the type of the host (Loc_ai\LAi_types.c); the ones driven by quests (actor, officer...) stand
void NetClient_CoopSoloType(ref ch, string sT)
{
	if (sT == "citizen") { LAi_SetCitizenTypeNoGroup(ch); return; }
	if (sT == "guardian") { LAi_SetGuardianTypeNoGroup(ch); return; }
	if (sT == "patrol") { LAi_SetPatrolTypeNoGroup(ch); return; }
	if (sT == "warrior") { LAi_SetWarriorTypeNoGroup(ch); return; }
	if (sT == "merchant") { LAi_SetMerchantTypeNoGroup(ch); return; }
	if (sT == "sit") { LAi_SetSitTypeNoGroup(ch); return; }
	if (sT == "barman") { LAi_SetBarmanTypeNoGroup(ch); return; }
	if (sT == "waitress") { LAi_SetWaitressTypeNoGroup(ch); return; }
	if (sT == "poor") { LAi_SetPoorTypeNoGroup(ch); return; }
	if (sT == "huber") { LAi_SetHuberTypeNoGroup(ch); return; }
	if (sT == "huberstay") { LAi_SetHuberStayTypeNoGroup(ch); return; }
	if (sT == "priest") { LAi_SetPriestTypeNoGroup(ch); return; }
	if (sT == "owner") { LAi_SetOwnerTypeNoGroup(ch); return; }
	if (sT == "groundSit") { LAi_SetGroundSitTypeNoGroup(ch); return; }
	LAi_SetStayTypeNoGroup(ch);
}

void NetClient_CoopSoloDropChr(int iChr)
{
	if (iChr < 0 || iChr >= TOTAL_CHARACTERS) { return; }
	ref ch = &Characters[iChr];
	if (!CheckAttribute(ch, "CoopSoloK")) { return; }
	ChangeCharacterAddressGroup(ch, "none", "", "");
	if (IsEntity(ch)) { DeleteCharacter(ch); }
	DeleteAttribute(ch, "");
	ch.id = "0";
	ch.index = iChr;
}

void NetClient_CoopSoloDropK(int k)
{
	int iC = GetCharacterIndex("CoopSoloN_" + k);
	if (iC >= 0) { NetClient_CoopSoloDropChr(iC); }
	DeleteAttribute(&NCCoopSoloNpc, "n" + k);
}

// every NPC of our own location goes (we leave it)
void NetClient_CoopSoloDrop()
{
	int n = 0;
	int iC;
	for (int k=0; k<64; k++)
	{
		iC = GetCharacterIndex("CoopSoloN_" + k);
		if (iC < 0) { continue; }
		NetClient_CoopSoloDropChr(iC);
		n++;
	}
	if (n > 0) { Trace("COOP s72: " + n + " NPC of our own location have gone"); }
}

void NetClient_CoopSoloEv(int iKind, int k)
{
	if (!bNCCoop || !bNetClientConnected) { return; }
	int iGen = 0;
	if (CheckAttribute(&NCCoopState, "LandSet")) { iGen = sti(NCCoopState.LandSet); }
	int iSMsg = NetClient_CoopNewMsg(NSC_COOP_SOLOEV);
	NMAddByte(iSMsg, iKind);
	NMAddWord(iSMsg, iGen);
	NMAddByte(iSMsg, k);
	NetClient_CoopSend(iSMsg);
	Trace("COOP s72: the NPC " + k + " of our own location: event " + iKind + " to the host");
}

// every 250 ms in our own location: a dead NPC of the host goes to him, the ones he lists no more go, the musketeers take
// the musket when they have a body (net\LandNpc.c NetLand_NpcMushTick)
void NetClient_CoopSoloTick()
{
	if (!bNCCoopSolo || !bNCCoopSoloLead) { return; }		// s73: the leader keeps the NPC
	int iNow = Net_GetTickCount();
	int iAgo = iNow - iNCCoopSoloTickAt;
	if (iAgo >= 0 && iAgo < 250) { return; }
	iNCCoopSoloTickAt = iNow;
	if (!bNetLandActive || !bNetLandLocReady) { return; }
	NetClient_CoopPopSend();		// s78: the host makes the people of a tavern / a fort
	NetClient_CoopSoloDlgOff();		// s73
	aref aL, aE;
	makearef(aL, NCCoopSoloNpc);
	int n = GetAttributesNum(aL);
	int i, k, iC, iLt, iLeft;
	string sN, sG;
	ref ch;
	for (i=0; i<n; i++)
	{
		aE = GetAttributeN(aL, i);
		sN = GetAttributeName(aE);
		if (strlen(sN) < 2) { continue; }
		if (!CheckAttribute(aE, "model")) { continue; }
		k = sti(strcut(sN, 1, strlen(sN) - 1));
		if (CheckAttribute(aE, "dead")) { continue; }
		iC = NetClient_CoopSoloChr(k);
		if (iC >= 0)
		{
			makeref(ch, Characters[iC]);
			if (LAi_IsDead(ch))
			{
				aE.dead = 1;
				NetClient_CoopSoloEv(1, k);
				continue;
			}
			if (CheckAttribute(ch, "CoopSoloMushAt"))
			{
				iLeft = sti(ch.CoopSoloMushAt) - iNow;
				if (iLeft <= 0 || iLeft > 5000)
				{
					DeleteAttribute(ch, "CoopSoloMushAt");
					sG = "mushket";
					if (ch.model == "MusketeerEnglish_2") { sG = "mushket2x2"; }
					if (GetItemIndex(sG) >= 0)
					{
						if (GetItemIndex("unarmed") >= 0)
						{
							if (!CheckCharacterItem(ch, "unarmed")) { GiveItem2Character(ch, "unarmed"); }
							RemoveCharacterEquip(ch, BLADE_ITEM_TYPE);
							EquipCharacterByItem(ch, "unarmed");
						}
						if (!CheckCharacterItem(ch, sG)) { GiveItem2Character(ch, sG); }
						RemoveCharacterEquip(ch, GUN_ITEM_TYPE);
						EquipCharacterByItem(ch, sG);
						ch.isMusketer = true;
						ch.isMusketer.weapon = true;
					}
				}
			}
		}
		iLt = 0;
		if (CheckAttribute(aE, "lt")) { iLt = sti(aE.lt); }
		iAgo = iNow - iLt;
		if (iAgo > 12000 || iAgo < 0)		// the host lists it no more (the time of the day, a quest has taken it away)
		{
			if (!CheckAttribute(aE, "gone"))
			{
				aE.gone = 1;
				if (iC >= 0) { NetClient_CoopSoloDropChr(iC); }
				aE.chr = -1;
				Trace("COOP s72: the NPC " + k + " (" + aE.model + ") of our own location has gone on the host");
			}
		}
	}
}

// ================================================================================================
// s73: the players of one own location share one world. The first of them there leads it (net\coop\CoopHost.c CoopSolo_Lead,
// NSC_COOP_SOLOLEAD): his game keeps its townsfolk, soldiers and encounters and makes the NPC of the host; they go to the
// others as the NPC of the host go in his location (net\LandNpc.c NetLand_NpcIsHost: NPCLIST / NPCSTATE through the host, the
// blows of the others on the copies NSC_LAND_NPCDMG_R, the blows of his NPC on them NSC_LAND_NPCHITP). The others show copies.
// The dialogs go to the host by the slot of the leader (NSC_COOP_SOLOMAP + DLG act 5: a person of the game of the leader is
// made on the host); a box / a body gives its things to our officer on the host and the money to the host (NSC_COOP_LOOT);
// the death of a man there goes to the host as single player takes it (SOLOEV 4); the host tells his relations to the nations
// ================================================================================================
void NetClient_CoopSoloLeadMsg(int iMsg)
{
	int iLead = NMGetByte(iMsg);
	int wL = NMGetClientID(iMsg);
	int n, r;
	for (n=0; n<5; n++)
	{
		r = NMGetByte(iMsg);
		if (!bNCCoopSolo) { continue; }
		if (GetNationRelation2MainCharacter(n) == r) { continue; }
		SetNationRelation2MainCharacter(n, r);
		Trace("COOP s73: the relation to the nation " + n + " is the one of the host: " + r);
	}
	int iPeers = NMGetByte(iMsg);
	if (iPeers > iNCCoopSoloPeers) { iNetNpcListAt = 0; }		// a new player there gets our NPC at once
	iNCCoopSoloPeers = iPeers;
	iNCCoopHostMoney = NMGetDword(iMsg);		// s74
	iNCCoopHostRep = NMGetByte(iMsg);
	bool bL = false;
	if (iLead == 1) { bL = true; }
	NetClient_CoopSoloSetLead(bL, wL);
}

void NetClient_CoopSoloSetLead(bool bLead, int wL)
{
	if (!bNCCoopSolo) { return; }
	bool bKnown = false;
	if (iNCCoopSoloLeadW >= 0) { bKnown = true; }
	int wWas = iNCCoopSoloLeadW;
	iNCCoopSoloLeadW = wL;
	if (bKnown && bNCCoopSoloLead == bLead) { return; }
	bNCCoopSoloLead = bLead;
	Trace("COOP s73: we lead our own location: " + bLead + " (the leader " + wL + ", before " + wWas + ", ready " + bNetLandLocReady + ")");
	if (bKnown)
	{
		if (bLead) { Log_SetStringToLog("Теперь люди этой локации идут из вашей игры: другие игроки видят ваших"); }
		else { Log_SetStringToLog("Люди этой локации теперь идут из игры другого игрока"); }
	}
	if (!bNetLandActive || !bNetLandLocReady) { return; }		// the load does the rest (net\LandNpc.c NetLand_NpcAfterLoad)
	if (bLead) { NetClient_CoopSoloPromote(); }
	else { NetClient_CoopSoloDemote(); }
}

// we lead now: the copies of the old leader go, the people of our own game come back, the NPC of the host are ours
void NetClient_CoopSoloPromote()
{
	NetLand_NpcDropAll();
	NetLand_NpcCorpseDropAll();
	NetLand_NpcHitQClear();
	DeleteAttribute(&oNetNpcs, "");
	DeleteAttribute(&oNetNpcH, "");
	oNetNpcH.num = 0;
	iNetNpcGen = 1 + rand(59000);
	iNetNpcListAt = 0;
	iNetNpcStateAt = 0;
	DeleteAttribute(&NCCoopSoloMap, "");
	NetClient_CoopSoloUnhide();
	NetClient_CoopSoloPut();
}

// another player leads: our people go, his come as copies
void NetClient_CoopSoloDemote()
{
	NetClient_CoopSoloDrop();
	NetLand_NpcCalmAll();
	DeleteAttribute(&oNetNpcH, "");
	oNetNpcH.num = 0;
	DeleteAttribute(&oNetNpcs, "");
	NetLand_NpcHideOwn();
}

// the people of our own game that went for the copies of the leader (net\LandNpc.c NetLand_NpcSoloHid) stand again
void NetClient_CoopSoloUnhide()
{
	int n = 0;
	int i;
	ref ch;
	string sL, sG, sLc;
	for (i=LOC_FANTOM_CHARACTERS; i<TOTAL_CHARACTERS; i++)
	{
		makeref(ch, Characters[i]);
		if (!CheckAttribute(ch, "CoopSoloHid")) { continue; }
		sL = ch.CoopSoloHid;
		sG = "";
		sLc = "";
		if (CheckAttribute(ch, "CoopSoloHid.g")) { sG = ch.CoopSoloHid.g; }
		if (CheckAttribute(ch, "CoopSoloHid.l")) { sLc = ch.CoopSoloHid.l; }
		DeleteAttribute(ch, "CoopSoloHid");
		if (sL != sNetLandLoc) { continue; }
		if (sG == "" || sLc == "") { continue; }
		if (CheckAttribute(ch, "chr_ai.hp")) { if (stf(ch.chr_ai.hp) < 1.0) { continue; } }
		if (LAi_numloginedcharacters >= NET_LAND_CHARS_MAX) { continue; }
		ChangeCharacterAddressGroup(ch, sNetLandLoc, sG, sLc);
		if (IsEntity(ch)) { n++; }
	}
	Trace("COOP s73: " + n + " people of our own game stand in " + sNetLandLoc + " again");
}

// a person we lead that the host can talk with: an NPC of the host, a townsman / a soldier with a dialog
bool NetClient_CoopSoloTalkable(ref ch)
{
	if (CheckAttribute(ch, "CoopSoloK")) { return true; }
	if (!CheckAttribute(ch, "CityType")) { return false; }
	if (!CheckAttribute(ch, "Dialog.Filename")) { return false; }
	if (ch.Dialog.Filename == "") { return false; }
	return true;
}

// the townsfolk of our game do not talk here: their dialogs go to the host (NetClient_CoopSoloDlgKey)
void NetClient_CoopSoloDlgOff()
{
	int iL, iCh;
	for (iL=0; iL<LAi_numloginedcharacters; iL++)
	{
		iCh = LAi_loginedcharacters[iL];
		if (iCh < LOC_FANTOM_CHARACTERS || iCh >= TOTAL_CHARACTERS) { continue; }
		if (CheckAttribute(&Characters[iCh], "CoopSoloDlgOff")) { continue; }
		if (!CheckAttribute(&Characters[iCh], "CityType")) { continue; }
		Characters[iCh].CoopSoloDlgOff = 1;
		LAi_CharacterDisableDialog(&Characters[iCh]);
	}
}

// every 3 s with the list of our NPC (net\LandNpc.c NetLand_NpcSendList): the slots the host does not know yet
void NetClient_CoopSoloMapTick()
{
	if (!bNCCoopSolo || !bNCCoopSoloLead) { return; }
	if (!CheckAttribute(&oNetNpcH, "num")) { return; }
	int iNum = sti(oNetNpcH.num);
	int iSent = 0;
	for (int j=0; j<iNum; j++)
	{
		if (iSent >= 12) { break; }
		if (NetClient_CoopSoloMapOne(j, false)) { iSent++; }
	}
}

// the slot j as the host has to know it (NSC_COOP_SOLOMAP); true = sent now
bool NetClient_CoopSoloMapOne(int j, bool bForce)
{
	if (!bNCCoop || !bNetClientConnected) { return false; }
	int iC = NetLand_NpcHostChr(j);
	string sS = "s" + j;
	if (!bForce)
	{
		if (CheckAttribute(&NCCoopSoloMap, sS)) { if (sti(NCCoopSoloMap.(sS)) == iC) { return false; } }
	}
	NCCoopSoloMap.(sS) = iC;
	int iK = 254;
	ref ch;
	if (iC >= 0)
	{
		makeref(ch, Characters[iC]);
		iK = 253;
		if (CheckAttribute(ch, "CoopSoloK")) { iK = sti(ch.CoopSoloK); }
		else
		{
			if (NetClient_CoopSoloTalkable(ch)) { iK = 255; }
			else { if (NetClient_CoopSoloEncTalk(ch)) { iK = 252; } }		// s74: talks in our game (the others through us)
		}
	}
	int iSMsg = NetClient_CoopNewMsg(NSC_COOP_SOLOMAP);
	NMAddByte(iSMsg, j);
	NMAddByte(iSMsg, 0);
	NMAddByte(iSMsg, iK);
	NetClient_CoopSend(iSMsg);
	if (iK != 255) { return true; }
	string sSex = "man";
	if (CheckAttribute(ch, "sex")) { sSex = ch.sex; }
	string sAni = "man";
	if (CheckAttribute(ch, "model.animation")) { sAni = ch.model.animation; }
	int iNat = PIRATE;
	if (CheckAttribute(ch, "nation")) { iNat = sti(ch.nation); }
	if (iNat < 0 || iNat >= MAX_NATIONS) { iNat = PIRATE; }
	int iRank = 1;
	if (CheckAttribute(ch, "rank")) { iRank = sti(ch.rank); }
	if (iRank < 1) { iRank = 1; }
	if (iRank > 250) { iRank = 250; }
	string sCity = "";
	if (CheckAttribute(ch, "city")) { sCity = ch.city; }
	string sNm = "";
	if (CheckAttribute(ch, "name")) { sNm = ch.name; }
	string sLn = "";
	if (CheckAttribute(ch, "lastname")) { sLn = ch.lastname; }
	iSMsg = NetClient_CoopNewMsg(NSC_COOP_SOLOMAP);
	NMAddByte(iSMsg, j);
	NMAddByte(iSMsg, 1);
	NMAddString(iSMsg, ch.model, 24);
	NMAddString(iSMsg, sSex, 8);
	NMAddString(iSMsg, sAni, 16);
	NMAddByte(iSMsg, iNat);
	NMAddByte(iSMsg, iRank);
	NMAddString(iSMsg, ch.CityType, 12);
	NMAddString(iSMsg, sCity, 16);
	NetClient_CoopSend(iSMsg);
	iSMsg = NetClient_CoopNewMsg(NSC_COOP_SOLOMAP);
	NMAddByte(iSMsg, j);
	NMAddByte(iSMsg, 2);
	NMAddString(iSMsg, ch.Dialog.Filename, 32);
	NMAddString(iSMsg, sNm, 24);
	NMAddString(iSMsg, sLn, 24);
	NetClient_CoopSend(iSMsg);
	return true;
}

// LMB in our own location: the nearest person (we lead: our characters; else the copies of the leader) - the dialog goes to
// the host by the slot of the leader (DLG act 5); a body of a copy: its things (SOLOEV 3); our own body: the box window of
// single player (the things go to the host: NetClient_CoopLootSnap)
void NetClient_CoopSoloDlgKey(int iNow, float fX, float fZ)
{
	float fX2, fY2, fZ2, fD;
	float fBest = 100.0;
	float fDead = 2.0;
	float fAyMe = 0.0;		// s76: the one we look at
	float fSc = 0.0;
	if (IsEntity(GetMainCharacter())) { GetCharacterAy(GetMainCharacter(), &fAyMe); }
	int j, iC;
	int jBest = -1;
	int iBest = -1;
	int jDead = -1;
	string sN;
	ref ch;
	for (j=0; j<NET_NPC_MAX; j++)
	{
		if (bNCCoopSoloLead) { iC = NetLand_NpcHostChr(j); }
		else { iC = NetLand_NpcPupChr(j); }
		if (iC < 0) { continue; }
		makeref(ch, Characters[iC]);
		if (!bNCCoopSoloLead)
		{
			if (CheckAttribute(ch, "NetLandNpcDead"))
			{
				sN = "n" + j;
				if (!CheckAttribute(&oNetNpcs, sN + ".x")) { continue; }
				fD = GetDistance2D(fX, fZ, stf(oNetNpcs.(sN).x), stf(oNetNpcs.(sN).z));
				if (fD < fDead) { fDead = fD; jDead = j; }
				continue;
			}
		}
		if (LAi_IsDead(ch)) { continue; }
		if (SendMessage(ch, "ls", MSG_CHARACTER_EX_MSG, "IsFightMode") != 0) { continue; }
		if (NetLand_NpcAngry(ch)) { continue; }
		if (bNCCoopSoloLead) { if (!NetClient_CoopSoloTalkable(ch)) { continue; } }
		if (!GetCharacterPos(ch, &fX2, &fY2, &fZ2)) { continue; }
		fSc = NetClient_CoopFaceScore(fX, fZ, fAyMe, fX2, fZ2, 2.5);
		if (fSc < 0.0) { continue; }
		if (fSc < fBest) { fBest = fSc; jBest = j; iBest = iC; }
	}
	if (NetClient_CoopDoorFind(fX, fZ, fAyMe) != "") { if (jBest < 0 || fNCCoopDoorSc < fBest) { NetClient_CoopDoorKey(iNow, fX, fZ); return; } }		// s76
	if (jBest >= 0)
	{
		if (bNCCoopSoloLead) { NetClient_CoopSoloMapOne(jBest, true); }		// the host knows the person before the dialog
		iNCCoopDlgAskAt = iNow;
		iNCCoopDlgK = jBest;
		iNCCoopDlgChr = iBest;
		iNCCoopDlgStepAt = iNow;
		bNCCoopDlgWait = true;
		NetClient_CoopDlgSend(5, jBest);
		return;
	}
	if (jDead >= 0)
	{
		iNCCoopDlgAskAt = iNow;
		NetClient_CoopSoloEv(3, jDead);
		Log_SetStringToLog("Обыскиваем тело...");
		return;
	}
	if (bNCCoopSoloLead)
	{
		if (Dead_FindCloseBody() >= 0) { iNCCoopDlgAskAt = iNow; Dead_OpenBoxProcedure(); return; }
	}
	NetClient_CoopDoorKey(iNow, fX, fZ);
}

// the character of the dialog now (the copy of an NPC of the host; in an own location the one we chose)
int NetClient_CoopDlgChr()
{
	if (bNCCoopSolo)
	{
		if (iNCCoopDlgChr < 0 || iNCCoopDlgChr >= TOTAL_CHARACTERS) { return -1; }
		if (!IsEntity(&Characters[iNCCoopDlgChr])) { return -1; }
		return iNCCoopDlgChr;
	}
	return NetLand_NpcPupChr(iNCCoopDlgK);
}

// Loc_ai\LAi_fightparams.c LAi_SetResultOfDeath (our hero killed him) / net\LandNpc.c NetLand_NpcTakeHit (a blow of the player
// wBy on our NPC): the host takes the death (SOLOEV 4)
void NetClient_CoopSoloKill(ref enemy, bool bArm, int wBy)
{
	if (!bNCCoopSolo || !bNCCoop || !bNetClientConnected) { return; }
	NetClient_CoopFxFlush();		// s74: a dialog just ended: its reputation goes before the one of the death
	int iNat = PIRATE;
	if (CheckAttribute(enemy, "nation")) { iNat = sti(enemy.nation); }
	if (iNat < 0 || iNat >= MAX_NATIONS) { return; }
	int iW = iNat;
	if (CheckAttribute(enemy, "City")) { iW = iW + 16; }
	if (bArm) { iW = iW + 32; }
	if (wBy < 0 || wBy > 255) { wBy = 255; }
	int iSMsg = NetClient_CoopNewMsg(NSC_COOP_SOLOEV);
	NMAddByte(iSMsg, 4);
	NMAddWord(iSMsg, iW);
	NMAddByte(iSMsg, wBy);
	NetClient_CoopSend(iSMsg);
	Trace("COOP s73: a death in our own location goes to the host: nation " + iNat + ", flags " + (iW / 16) + ", by " + wBy);
}

// the leader: the host asks the things of the body of our slot j for the player wFor (he stands at its copy)
void NetClient_CoopSoloLootOf(int iMsg)
{
	int wFor = NMGetByte(iMsg);
	int j = NMGetByte(iMsg);
	object oT;
	aref arT, arI, arA;
	makearef(arT, oT);
	int iMon = 0;
	int iC = -1;
	if (bNCCoopSolo && bNCCoopSoloLead) { iC = NetLand_NpcHostChr(j); }
	int d = -1;
	int i, n, q;
	string sId, sB;
	if (iC >= 0)
	{
		for (i=0; i<Dead_Char_num; i++)
		{
			if (!CheckAttribute(&Dead_Characters[i], "index")) { continue; }
			if (sti(Dead_Characters[i].index) == iC) { d = i; }
		}
	}
	if (d >= 0)
	{
		ref rB;
		makeref(rB, Dead_Characters[d]);
		if (CheckAttribute(rB, "Money")) { iMon = sti(rB.Money); rB.Money = 0; }
		if (CheckAttribute(rB, "items"))
		{
			makearef(arI, rB.items);
			n = GetAttributesNum(arI);
			for (i=0; i<n; i++)
			{
				arA = GetAttributeN(arI, i);
				sId = GetAttributeName(arA);
				q = sti(GetAttributeValue(arA));
				if (q <= 0) { continue; }
				if (sId == "unarmed") { continue; }
				sB = NetClient_CoopLootBase(sId);
				if (sB == "") { continue; }
				if (CheckAttribute(arT, sB)) { arT.(sB) = sti(arT.(sB)) + q; }
				else { arT.(sB) = q; }
			}
			DeleteAttribute(rB, "items");
		}
	}
	Trace("COOP s73: the body " + j + " (character " + iC + ", box " + d + ") gives its things to " + wFor);
	NetClient_CoopLootSend(wFor, arT, iMon, true);
}

// an item every machine knows (a generated blade "blade2_241" is "blade2")
string NetClient_CoopLootBase(string sId)
{
	int iItm = GetItemIndex(sId);
	if (iItm < 0) { return ""; }
	if (CheckAttribute(&Items[iItm], "DefItemID")) { return Items[iItm].DefItemID; }
	return sId;
}

// interface\interface.c LaunchItemsBox / LaunchItemsBarrel, Loc_ai\LAi_utils.c Dead_LaunchCharacterItemChange: our things now
void NetClient_CoopLootSnap()
{
	if (!bNCCoop || !bNetClientConnected || !bNetLandActive) { return; }
	ref mc = GetMainCharacter();
	DeleteAttribute(&NCCoopLoot, "");
	NCCoopLoot.items = "";
	aref arF, arT;
	makearef(arT, NCCoopLoot.items);
	if (CheckAttribute(mc, "items")) { makearef(arF, mc.items); CopyAttributes(arT, arF); }
	NCCoopLoot.money = 0;
	if (CheckAttribute(mc, "money")) { NCCoopLoot.money = sti(mc.money); }
	bNCCoopLootOn = true;
	Trace("COOP s73: a box window: our things are kept");
}

// once a second (NetClient_CoopWatch): the box window is closed
void NetClient_CoopLootTick()
{
	if (!bNCCoopLootOn) { return; }
	if (CheckAttribute(&InterfaceStates, "Launched")) { if (sti(InterfaceStates.Launched)) { return; } }
	bNCCoopLootOn = false;
	NetClient_CoopLootDone();
}

// what the box gave goes to the host; our things are the ones of the host again (he sends them: NSC_COOP_HITEMS)
void NetClient_CoopLootDone()
{
	ref mc = GetMainCharacter();
	object oT;
	aref arT, arI, arA, arF;
	makearef(arT, oT);
	int i, q, qW, n;
	string sId, sB;
	if (CheckAttribute(mc, "items"))
	{
		makearef(arI, mc.items);
		n = GetAttributesNum(arI);
		for (i=0; i<n; i++)
		{
			arA = GetAttributeN(arI, i);
			sId = GetAttributeName(arA);
			q = sti(GetAttributeValue(arA));
			qW = 0;
			if (CheckAttribute(&NCCoopLoot, "items." + sId)) { qW = sti(NCCoopLoot.items.(sId)); }
			if (q <= qW) { continue; }
			sB = NetClient_CoopLootBase(sId);
			if (sB == "") { continue; }
			if (CheckAttribute(arT, sB)) { arT.(sB) = sti(arT.(sB)) + q - qW; }
			else { arT.(sB) = q - qW; }
		}
	}
	bool bBoxW = CheckAttribute(&NCCoopLoot, "box");		// s74: the box of the host: what we put goes into it
	object oP;
	aref arP;
	makearef(arP, oP);
	if (bBoxW)
	{
		makearef(arF, NCCoopLoot.items);
		n = GetAttributesNum(arF);
		for (i=0; i<n; i++)
		{
			arA = GetAttributeN(arF, i);
			sId = GetAttributeName(arA);
			qW = sti(GetAttributeValue(arA));
			q = 0;
			if (CheckAttribute(mc, "items." + sId)) { q = sti(mc.items.(sId)); }
			if (q >= qW) { continue; }
			sB = NetClient_CoopLootBase(sId);
			if (sB == "") { continue; }
			if (CheckAttribute(arP, sB)) { arP.(sB) = sti(arP.(sB)) + qW - q; }
			else { arP.(sB) = qW - q; }
		}
	}
	int iMon = 0;
	if (CheckAttribute(mc, "money")) { iMon = sti(mc.money) - sti(NCCoopLoot.money); }
	if (iMon < 0) { iMon = 0; }
	DeleteAttribute(mc, "items");
	mc.items = "";
	makearef(arF, NCCoopLoot.items);
	makearef(arI, mc.items);
	CopyAttributes(arI, arF);
	mc.money = sti(NCCoopLoot.money);
	if (bBoxW) { NetClient_CoopFxSendAll(255, 4, arP); }		// s74
	if (GetAttributesNum(arT) == 0 && iMon == 0) { Trace("COOP s73: the box window gave nothing"); return; }
	if (bBoxW) { NetClient_CoopLootSend(254, arT, iMon, false); }
	else { NetClient_CoopLootSend(255, arT, iMon, false); }
	Log_SetStringToLog("Взятое уходит в ваши вещи у хоста (деньги - в казну хоста)");
}

// NSC_COOP_LOOT: 3 records a message
void NetClient_CoopLootSend(int wFor, aref arT, int iMon, bool bAlways)
{
	if (!bNCCoop || !bNetClientConnected) { return; }
	object oRw;
	int nR = 0;
	int i, q, qP, k, iEnd, iSMsg;
	string sR;
	aref arA;
	int n = GetAttributesNum(arT);
	for (i=0; i<n; i++)
	{
		arA = GetAttributeN(arT, i);
		q = sti(GetAttributeValue(arA));
		while (q > 0)
		{
			qP = q;
			if (qP > 60000) { qP = 60000; }
			sR = "r" + nR;
			oRw.(sR).id = GetAttributeName(arA);
			oRw.(sR).q = qP;
			nR++;
			q = q - qP;
		}
	}
	q = iMon;
	while (q > 0)
	{
		qP = q;
		if (qP > 60000) { qP = 60000; }
		sR = "r" + nR;
		oRw.(sR).id = "$";
		oRw.(sR).q = qP;
		nR++;
		q = q - qP;
	}
	if (nR == 0)
	{
		if (!bAlways) { return; }
		iSMsg = NetClient_CoopNewMsg(NSC_COOP_LOOT);
		NMAddByte(iSMsg, wFor);
		NMAddByte(iSMsg, 0);
		NetClient_CoopSend(iSMsg);
		return;
	}
	k = 0;
	while (k < nR)
	{
		iEnd = k + 3;
		if (iEnd > nR) { iEnd = nR; }
		iSMsg = NetClient_CoopNewMsg(NSC_COOP_LOOT);
		NMAddByte(iSMsg, wFor);
		NMAddByte(iSMsg, iEnd - k);
		for (i=k; i<iEnd; i++)
		{
			sR = "r" + i;
			NMAddString(iSMsg, oRw.(sR).id, 24);
			NMAddWord(iSMsg, sti(oRw.(sR).q));
		}
		NetClient_CoopSend(iSMsg);
		k = iEnd;
	}
	Trace("COOP s73: " + nR + " records of the things go to the host (for " + wFor + ")");
}

// ================================================================================================
// s74: the encounters of an own location talk in the game of its leader (their gangs, their quests are there): the leader in
// his own window (dialog.c DialogMain), another player there through him (slot 252 of NSC_COOP_SOLOMAP: the host asks the
// leader with NSC_COOP_LDLGREQ, dialog.c Dialog_CoopRemote act 11..13 runs it here without a window, the pages go back with
// NSC_COOP_LDLG). The money and the reputation of the host are put into our hero for the dialog; what the dialog changes goes to
// the host (NetClient_CoopFxDone) and our hero is as before
// ================================================================================================
bool NetClient_CoopSoloEncTalk(ref ch)
{
	if (CheckAttribute(ch, "CityType")) { return false; }
	if (!CheckAttribute(ch, "Dialog.Filename")) { return false; }
	if (ch.Dialog.Filename == "") { return false; }
	if (!CheckAttribute(ch, "Dialog.CurrentNode")) { return false; }
	return true;
}

void NetClient_CoopLDlgReq(int iMsg)
{
	int iAct = NMGetByte(iMsg);
	int wFor = NMGetByte(iMsg);
	int iArg = NMGetByte(iMsg);
	int iMon = NMGetDword(iMsg);
	int iRep = NMGetByte(iMsg);
	iNCCoopHostMoney = iMon;
	iNCCoopHostRep = iRep;
	if (iAct == 1)
	{
		string sWhy = "";
		int iC = -1;
		if (!bNCCoopSolo || !bNCCoopSoloLead || !bNetLandActive) { sWhy = "Собеседник ушёл"; }
		else { iC = NetLand_NpcHostChr(iArg); }
		if (sWhy == "" && iC < 0) { sWhy = "Этот человек уже ушёл"; }
		if (sWhy == "") { if (dialogRun) { sWhy = "Владелец локации сейчас сам в разговоре"; } }
		if (sWhy != "") { NetClient_CoopLDlgOut(wFor, 0, sWhy); return; }
		int iBy = NetLand_GetPuppet(wFor);
		iNCCoopLDlgW = wFor;
		NetClient_CoopFxStart(wFor);
		bNCCoopLDlgOut = false;
		Event("Dialog_CoopRemote", "llll", 11, wFor, iC, iBy);
		if (!bNCCoopLDlgOut)
		{
			NetClient_CoopLDlgOut(wFor, 0, "У владельца локации старая игра: разговор не начался");
			return;
		}
		if (iNCCoopLDlgW == wFor) { Log_SetStringToLog("Другой игрок говорит с " + GetFullName(&Characters[iC]) + " в вашей игре"); }
		Trace("COOP s74: we run the dialog of the player " + wFor + " with " + Characters[iC].id + " (slot " + iArg + ")");
		return;
	}
	if (iNCCoopLDlgW != wFor) { return; }
	if (iAct == 2) { Event("Dialog_CoopRemote", "llll", 12, wFor, iArg, 0); return; }
	if (iAct == 3)
	{
		Event("Dialog_CoopRemote", "llll", 13, wFor, 0, 0);
		iNCCoopLDlgW = -1;
	}
}

string NetClient_CoopKv(string sK, string sV)
{
	string sR = "";
	int iL = strlen(sV);
	string sC;
	for (int k=0; k<iL; k++)
	{
		sC = strcut(sV, k, k);
		if (sC == "~") { sC = "-"; }
		sR = sR + sC;
	}
	return sK + "=" + sR + "~";
}

// dialog.c Dialog_CoopOut: iK 0 = not started (sWhy), 1 = the texts now, 2 = the end. The page is the one of the host
// (net\coop\CoopHost.c CoopHost_DlgPage), it goes to him in parts of 90
void NetClient_CoopLDlgOut(int wFor, int iK, string sWhy)
{
	bNCCoopLDlgOut = true;
	string sP = "";
	int i, n;
	aref arL, arO;
	if (iK == 1)
	{
		string sT = "";
		if (CheckAttribute(&Dialog, "Text")) { sT = Dialog.Text; }
		sP = sP + NetClient_CoopKv("text", sT);
		if (CheckAttribute(CharacterRef, "headModel")) { sP = sP + NetClient_CoopKv("head", CharacterRef.headModel); }
		if (CheckAttribute(CharacterRef, "sex")) { sP = sP + NetClient_CoopKv("sex", CharacterRef.sex); }
		sP = sP + NetClient_CoopKv("name", GetFullName(CharacterRef));
		if (CheckAttribute(&Dialog, "Links"))
		{
			makearef(arL, Dialog.Links);
			n = GetAttributesNum(arL);
			if (n > 16) { n = 16; }
			for (i=0; i<n; i++)
			{
				arO = GetAttributeN(arL, i);
				sP = sP + NetClient_CoopKv("l" + i, GetAttributeValue(arO));
			}
		}
	}
	else
	{
		if (sWhy == "Хост сейчас сам в разговоре") { sWhy = "Владелец локации сейчас сам в разговоре"; }
		if (sWhy == "Хоста нет в локации") { sWhy = "Собеседник ушёл"; }
		if (sWhy == "Хост мёртв") { sWhy = "Владелец локации мёртв"; }
		sP = NetClient_CoopKv("end", "1") + NetClient_CoopKv("why", sWhy);
		if (iNCCoopLDlgW == wFor) { iNCCoopLDlgW = -1; }
	}
	sP = sP + "ok=1~";
	if (!bNCCoop || !bNetClientConnected) { return; }
	int iL = strlen(sP);
	int p = 0;
	int e, iFirst, iLast, iSMsg;
	while (p < iL)
	{
		e = p + 89;
		iLast = 0;
		if (e >= iL - 1) { e = iL - 1; iLast = 1; }
		iFirst = 0;
		if (p == 0) { iFirst = 1; }
		iSMsg = NetClient_CoopNewMsg(NSC_COOP_LDLG);
		NMAddByte(iSMsg, wFor);
		NMAddByte(iSMsg, iFirst);
		NMAddByte(iSMsg, iLast);
		NMAddString(iSMsg, strcut(sP, p, e), 100);
		NetClient_CoopSend(iSMsg);
		p = e + 1;
	}
}

int NetClient_CoopRepOf(ref mc)
{
	if (!CheckAttribute(mc, "reputation")) { return 0; }
	return makeint(stf(mc.reputation));
}

// a dialog in our game in an own location (ours or the one we run for wFor): the money / the reputation of the host go into our
// hero, the things are kept
void NetClient_CoopFxStart(int wFor)
{
	if (!bNCCoop || !bNetClientConnected || !bNCCoopSolo) { return; }
	if (bNCCoopFxOn) { return; }
	if (iNCCoopHostMoney < 0) { return; }
	ref mc = GetMainCharacter();
	DeleteAttribute(&NCCoopFx, "");
	NCCoopFx.for = wFor;
	NCCoopFx.ownmoney = 0;
	if (CheckAttribute(mc, "money")) { NCCoopFx.ownmoney = sti(mc.money); }
	NCCoopFx.ownrep = "";
	if (CheckAttribute(mc, "reputation")) { NCCoopFx.ownrep = mc.reputation; }
	mc.money = iNCCoopHostMoney;
	if (iNCCoopHostRep >= 0) { mc.reputation = iNCCoopHostRep; }
	NCCoopFx.money = iNCCoopHostMoney;
	NCCoopFx.rep = NetClient_CoopRepOf(mc);
	NCCoopFx.items = "";
	aref arF, arT;
	makearef(arT, NCCoopFx.items);
	if (CheckAttribute(mc, "items")) { makearef(arF, mc.items); CopyAttributes(arT, arF); }
	bNCCoopFxOn = true;
	iNCCoopFxEndAt = 0;
	Trace("COOP s74: a dialog in our game (for " + wFor + "): the money of the host " + iNCCoopHostMoney + ", reputation " + iNCCoopHostRep);
}

// a second after the dialog (and the window it has opened) its changes go to the host
void NetClient_CoopFxTick()
{
	if (!bNCCoopFxOn) { return; }
	bool bBusy = dialogRun;
	if (CheckAttribute(&InterfaceStates, "Launched")) { if (sti(InterfaceStates.Launched)) { bBusy = true; } }
	if (bBusy) { iNCCoopFxEndAt = 0; return; }
	int iNow = Net_GetTickCount();
	if (iNCCoopFxEndAt == 0) { iNCCoopFxEndAt = iNow; return; }
	int iAgo = iNow - iNCCoopFxEndAt;
	if (iAgo >= 0 && iAgo < 900) { return; }
	NetClient_CoopFxFlush();
}

void NetClient_CoopFxFlush()
{
	if (!bNCCoopFxOn) { return; }
	bNCCoopFxOn = false;
	NetClient_CoopFxDone();
}

void NetClient_CoopFxDone()
{
	ref mc = GetMainCharacter();
	int wFor = sti(NCCoopFx.for);
	object oT, oL;
	aref arT, arL, arI, arA, arF;
	makearef(arT, oT);
	makearef(arL, oL);
	makearef(arF, NCCoopFx.items);
	int i, n, q, qW;
	string sId, sB;
	if (CheckAttribute(mc, "items"))
	{
		makearef(arI, mc.items);
		n = GetAttributesNum(arI);
		for (i=0; i<n; i++)
		{
			arA = GetAttributeN(arI, i);
			sId = GetAttributeName(arA);
			q = sti(GetAttributeValue(arA));
			qW = 0;
			if (CheckAttribute(arF, sId)) { qW = sti(arF.(sId)); }
			if (q <= qW) { continue; }
			sB = NetClient_CoopLootBase(sId);
			if (sB == "") { continue; }
			if (CheckAttribute(arT, sB)) { arT.(sB) = sti(arT.(sB)) + q - qW; }
			else { arT.(sB) = q - qW; }
		}
	}
	n = GetAttributesNum(arF);
	for (i=0; i<n; i++)
	{
		arA = GetAttributeN(arF, i);
		sId = GetAttributeName(arA);
		qW = sti(GetAttributeValue(arA));
		q = 0;
		if (CheckAttribute(mc, "items." + sId)) { q = sti(mc.items.(sId)); }
		if (q >= qW) { continue; }
		sB = NetClient_CoopLootBase(sId);
		if (sB == "") { continue; }
		if (CheckAttribute(arL, sB)) { arL.(sB) = sti(arL.(sB)) + qW - q; }
		else { arL.(sB) = qW - q; }
	}
	int iMon = 0;
	if (CheckAttribute(mc, "money")) { iMon = sti(mc.money) - sti(NCCoopFx.money); }
	int iRep = NetClient_CoopRepOf(mc) - sti(NCCoopFx.rep);
	DeleteAttribute(mc, "items");
	mc.items = "";
	makearef(arI, mc.items);
	CopyAttributes(arI, arF);
	mc.money = sti(NCCoopFx.ownmoney);
	if (NCCoopFx.ownrep != "") { mc.reputation = NCCoopFx.ownrep; }
	int iGain = iMon;
	if (iGain < 0) { iGain = 0; }
	if (iRep > 100) { iRep = 100; }
	if (iRep < -100) { iRep = -100; }
	Trace("COOP s74: the dialog in our game (for " + wFor + ") has changed: money " + iMon + ", reputation " + iRep + ", things got " + GetAttributesNum(arT) + ", given " + GetAttributesNum(arL));
	NetClient_CoopLootSend(wFor, arT, iGain, false);
	if (iMon < 0) { NetClient_CoopFxSend(wFor, 1, -iMon, ""); }
	if (iRep != 0) { NetClient_CoopFxSend(wFor, 2, iRep + 100, ""); }
	NetClient_CoopFxSendAll(wFor, 3, arL);
}

void NetClient_CoopFxSend(int wFor, int iKind, int iV, string sId)
{
	if (!bNCCoop || !bNetClientConnected) { return; }
	int iSMsg = NetClient_CoopNewMsg(NSC_COOP_FX);
	NMAddByte(iSMsg, wFor);
	NMAddByte(iSMsg, iKind);
	NMAddDword(iSMsg, iV);
	NMAddString(iSMsg, sId, 24);
	NetClient_CoopSend(iSMsg);
}

void NetClient_CoopFxSendAll(int wFor, int iKind, aref arL)
{
	aref arA;
	int n = GetAttributesNum(arL);
	for (int i=0; i<n; i++)
	{
		arA = GetAttributeN(arL, i);
		NetClient_CoopFxSend(wFor, iKind, sti(GetAttributeValue(arA)), GetAttributeName(arA));
	}
}

// ================================================================================================
// s74: the boxes are the ones of the host (itemLogic.c OpenBoxProcedure asks here): his contents come (NSC_COOP_BOXC) and the
// window of single player opens with them; when he has none the contents our game has made go to him first (NSC_COOP_BOXUP).
// What is taken leaves his box (NSC_COOP_LOOT for 254), what is put goes into it (NSC_COOP_FX kind 4)
// ================================================================================================
bool NetClient_CoopBoxAsk(int locidx, string sBox)
{
	if (!bNCCoop || !bNetClientConnected || !bNetLandActive) { return false; }
	int iNow = Net_GetTickCount();
	if (bNCCoopBoxWait)
	{
		int iAgo = iNow - iNCCoopBoxAt;
		if (iAgo >= 0 && iAgo < 4000) { return true; }
	}
	bNCCoopBoxWait = true;
	iNCCoopBoxAt = iNow;
	iNCCoopBoxLoc = locidx;
	sNCCoopBoxName = sBox;
	int iSMsg = NetClient_CoopNewMsg(NSC_COOP_BOX);
	NMAddWord(iSMsg, locidx);
	NMAddString(iSMsg, sBox, 16);
	NetClient_CoopSend(iSMsg);
	Trace("COOP s74: the box " + sBox + " of the location " + locidx + " is asked from the host");
	return true;
}

void NetClient_CoopBoxIn(int iMsg)
{
	int idx = NMGetWord(iMsg);
	string sB = NMGetString(iMsg);
	int iKind = NMGetByte(iMsg);
	int iFirst = NMGetByte(iMsg);
	int iLast = NMGetByte(iMsg);
	int iMon = NMGetDword(iMsg);
	int n = NMGetByte(iMsg);
	if (!bNCCoopBoxWait) { return; }
	if (idx != iNCCoopBoxLoc || sB != sNCCoopBoxName) { return; }
	if (iKind == 2)
	{
		bNCCoopBoxWait = false;
		Log_SetStringToLog("Сундук: хост не дал его открыть");
		return;
	}
	if (iKind == 1)
	{
		iNCCoopBoxAt = Net_GetTickCount();
		NetClient_CoopBoxUp(idx, sB);
		return;
	}
	aref arB;
	makearef(arB, Locations[idx].(sB));
	if (iFirst == 1)
	{
		DeleteAttribute(arB, "items");
		arB.items = "";
		arB.money = iMon;
	}
	int i, q;
	string sId;
	for (i=0; i<n; i++)
	{
		sId = NMGetString(iMsg);
		q = NMGetWord(iMsg);
		if (q <= 0) { continue; }
		if (GetItemIndex(sId) < 0) { continue; }
		if (CheckAttribute(arB, "items." + sId)) { arB.items.(sId) = sti(arB.items.(sId)) + q; }
		else { arB.items.(sId) = q; }
	}
	if (iLast != 1) { return; }
	bNCCoopBoxWait = false;
	if (FindLoadedLocation() != idx) { return; }
	if (CheckAttribute(&InterfaceStates, "Launched")) { if (sti(InterfaceStates.Launched)) { return; } }
	if (dialogRun) { return; }
	LaunchItemsBox(&arB);
	NCCoopLoot.box = 1;		// NetClient_CoopLootDone: the things leave the box of the host
	Trace("COOP s74: the box " + sB + " of the host is open");
}

// the host has nothing for this box: the contents of our game go to him (the made things as their base items)
void NetClient_CoopBoxUp(int idx, string sB)
{
	object oRw;
	int nR = 0;
	int i, n, q, qP, k, iEnd, iSMsg, iFirst, iLast;
	string sR, sId, sBase;
	aref arI, arA;
	if (CheckAttribute(&Locations[idx], sB + ".items"))
	{
		makearef(arI, Locations[idx].(sB).items);
		n = GetAttributesNum(arI);
		for (i=0; i<n; i++)
		{
			arA = GetAttributeN(arI, i);
			sId = GetAttributeName(arA);
			q = sti(GetAttributeValue(arA));
			if (q <= 0) { continue; }
			sBase = NetClient_CoopLootBase(sId);
			if (sBase == "") { continue; }
			while (q > 0)
			{
				qP = q;
				if (qP > 60000) { qP = 60000; }
				sR = "r" + nR;
				oRw.(sR).id = sBase;
				oRw.(sR).q = qP;
				nR++;
				q = q - qP;
			}
		}
	}
	int iMon = 0;
	if (CheckAttribute(&Locations[idx], sB + ".money")) { iMon = sti(Locations[idx].(sB).money); }
	if (iMon < 0) { iMon = 0; }
	if (nR == 0)
	{
		iSMsg = NetClient_CoopNewMsg(NSC_COOP_BOXUP);
		NMAddWord(iSMsg, idx);
		NMAddString(iSMsg, sB, 16);
		NMAddByte(iSMsg, 1);
		NMAddByte(iSMsg, 1);
		NMAddDword(iSMsg, iMon);
		NMAddByte(iSMsg, 0);
		NetClient_CoopSend(iSMsg);
	}
	k = 0;
	while (k < nR)
	{
		iEnd = k + 3;
		if (iEnd > nR) { iEnd = nR; }
		iFirst = 0;
		if (k == 0) { iFirst = 1; }
		iLast = 0;
		if (iEnd == nR) { iLast = 1; }
		iSMsg = NetClient_CoopNewMsg(NSC_COOP_BOXUP);
		NMAddWord(iSMsg, idx);
		NMAddString(iSMsg, sB, 16);
		NMAddByte(iSMsg, iFirst);
		NMAddByte(iSMsg, iLast);
		NMAddDword(iSMsg, iMon);
		NMAddByte(iSMsg, iEnd - k);
		for (i=k; i<iEnd; i++)
		{
			sR = "r" + i;
			NMAddString(iSMsg, oRw.(sR).id, 24);
			NMAddWord(iSMsg, sti(oRw.(sR).q));
		}
		NetClient_CoopSend(iSMsg);
		k = iEnd;
	}
	Trace("COOP s74: our box " + sB + " goes to the host: " + nR + " records, money " + iMon);
}

// ================================================================================================
// s75: a player without a ship of his own walks the ship of the host while the host sails: Enter at sea -> «Каюта» (the sea
// interface, net\interfaces\battleinterface\BattleInterface.c) -> NSC_COOP_SHIPWALK 1 -> the host makes his cabin our own
// location (net\coop\CoopHost.c CoopWalk_Req, NSC_COOP_SOLO); the doors of the ship go through the host as the other doors; the
// players there see each other. Back: Enter -> «Выйти на палубу» (Loc_ai land interface BI_Exit_Deck) / "/host" -> his sea
// ================================================================================================
void NetClient_CoopWalkGo()
{
	DelEventHandler("NetClient_CoopWalkGo", "NetClient_CoopWalkGo");
	if (!bNCCoopSolo || !bNCCoopWalk) { return; }
	if (bNetLandActive) { NetLand_ClientStop(); }
	sNetLandWeather = "";
	iNetLandBudgetOverride = 1000000;
	NetLand_NpcReset();
	NetLand_StartLocal(sNCCoopWalkLoc, 0, 0, 0, 0, 0, 0);
	Trace("COOP s75: we walk the ship of the host: " + sNCCoopWalkLoc);
}

void NetClient_CoopWalkAsk(int iAct)
{
	if (!bNCCoop || !bNetClientConnected) { return; }
	int iSMsg = NetClient_CoopNewMsg(NSC_COOP_SHIPWALK);
	NMAddByte(iSMsg, iAct);
	NetClient_CoopSend(iSMsg);
	if (iAct == 1) { Log_SetStringToLog("Просим хоста пустить в каюту..."); }
	else { Log_SetStringToLog("Поднимаемся на палубу к хосту..."); }
	Trace("COOP s75: ship walk ask " + iAct);
}

bool NetClient_CoopWalkOn()
{
	if (!bNCCoop) { return false; }
	return bNCCoopWalk;
}

// the land interface of a coop player: the doors of the ship of single player are not his
bool NetClient_CoopIsClient()
{
	if (!bNCCoop) { return false; }
	return bNetClientConnected;
}

// s76: the score of a target of the action key: the distance, more if it is to the side (cos of the angle to the face of the hero);
// -1 = too far or behind (a very near one counts any way)
float NetClient_CoopFaceScore(float fX, float fZ, float fAy, float fX2, float fZ2, float fMax)
{
	float fD = GetDistance2D(fX, fZ, fX2, fZ2);
	if (fD > fMax) { return -1.0; }
	if (fD < 0.05) { return 0.0; }
	float fCs = ((fX2 - fX) * sin(fAy) + (fZ2 - fZ) * cos(fAy)) / fD;
	if (fCs < 0.35 && fD > 0.9) { return -1.0; }
	return fD * (2.0 - fCs);
}

// the door (a reload locator of the model) we face, "" = none; fNCCoopDoorSc = its score
string NetClient_CoopDoorFind(float fX, float fZ, float fAy)
{
	fNCCoopDoorSc = 100.0;
	if (!IsEntity(loadedLocation)) { return ""; }
	if (!CheckAttribute(loadedLocation, "locators.reload")) { return ""; }
	aref arR, arL;
	makearef(arR, loadedLocation.locators.reload);
	int n = GetAttributesNum(arR);
	string sBest = "";
	float fSc;
	for (int i=0; i<n; i++)
	{
		arL = GetAttributeN(arR, i);
		if (!CheckAttribute(arL, "x")) { continue; }
		if (!CheckAttribute(arL, "z")) { continue; }
		fSc = NetClient_CoopFaceScore(fX, fZ, fAy, stf(arL.x), stf(arL.z), 2.0);
		if (fSc < 0.0) { continue; }
		if (fSc < fNCCoopDoorSc) { fNCCoopDoorSc = fSc; sBest = GetAttributeName(arL); }
	}
	return sBest;
}

// s76: the doors of single player that go by themselves (autoreload "1": the town gates, the exits to the jungle): the client asks
// the host to go through when he steps into one (once for a stay in it; the door we came in by waits till we leave it)
string NetClient_CoopADoorIn(int iL, float x, float z)
{
	if (!CheckAttribute(&Locations[iL], "reload")) { return ""; }
	aref arRl, arO;
	makearef(arRl, Locations[iL].reload);
	int n = GetAttributesNum(arRl);
	string sNm;
	float fR, fD;
	for (int i=0; i<n; i++)
	{
		arO = GetAttributeN(arRl, i);
		if (!CheckAttribute(arO, "name")) { continue; }
		if (!CheckAttribute(arO, "autoreload")) { continue; }
		if (arO.autoreload != "1") { continue; }
		sNm = arO.name;
		if (!CheckAttribute(loadedLocation, "locators.reload." + sNm + ".x")) { continue; }
		fR = 1.0;
		if (CheckAttribute(&Locations[iL], "locators_radius.reload." + sNm)) { fR = stf(Locations[iL].locators_radius.reload.(sNm)); }
		if (fR < 0.5) { fR = 0.5; }
		fD = GetDistance2D(x, z, stf(loadedLocation.locators.reload.(sNm).x), stf(loadedLocation.locators.reload.(sNm).z));
		if (fD < fR) { return sNm; }
	}
	return "";
}

void NetClient_CoopAutoDoor()
{
	if (!bNCCoop || !bNetClientConnected) { bNCCoopADoorOn = false; DelEventHandler("NetClient_CoopAutoDoor", "NetClient_CoopAutoDoor"); return; }
	PostEvent("NetClient_CoopAutoDoor", 250);
	if (!bNetLandActive) { return; }
	if (!bNetLandLocReady) { return; }		// s77
	if (!bNCCoopDlgOk && !bNCCoopWalk) { return; }
	if (bNCCoopDlg || bNCCoopDlgWait) { return; }
	ref mc = GetMainCharacter();
	if (!IsEntity(mc)) { return; }
	if (!IsEntity(loadedLocation)) { return; }
	if (!CheckAttribute(loadedLocation, "id")) { return; }
	string sLoc = loadedLocation.id;
	int iL = FindLocation(sLoc);
	if (iL < 0) { return; }
	float x = 0.0;
	float y = 0.0;
	float z = 0.0;
	if (!GetCharacterPos(mc, &x, &y, &z)) { return; }
	string sADoorHit = NetClient_CoopADoorIn(iL, x, z);
	int iNow = Net_GetTickCount();
	// s77: a new load (the same location again too): 2 s, and a door we came in standing in waits until we have left it (the
	// host had pulled us into the fort at its gate: the gate sent us back out at once)
	if (sLoc != sNCCoopADoorLoc || iNetLandGen != iNCCoopADoorGen)
	{
		sNCCoopADoorLoc = sLoc;
		iNCCoopADoorGen = iNetLandGen;
		sNCCoopADoorLast = "#";
		iNCCoopADoorAt = iNow;
		return;
	}
	int iAgo = iNow - iNCCoopADoorAt;
	if (iAgo >= 0 && iAgo < 2000) { return; }
	if (sADoorHit == "") { sNCCoopADoorLast = ""; return; }
	if (sNCCoopADoorLast == "#") { return; }
	if (sADoorHit == sNCCoopADoorLast) { return; }
	iNCCoopADoorAt = iNow;
	sNCCoopADoorLast = sADoorHit;
	iNCCoopDlgAskAt = iNow;
	NetClient_CoopRemoteSend(2, 1, 0, 0, sLoc + "|" + sADoorHit);
	Log_SetStringToLog("Просим хоста пройти через " + sADoorHit);
	Trace("COOP s76: the auto door " + sADoorHit + " of " + sLoc);
}

// ================================================================================================
// s77: the item trader of the host as a window (page 11, net\interfaces\CoopItTrade.c): the things go to our inventory (the
// officer on the host), the money is the host's
// ================================================================================================
void NetClient_CoopItwShown(bool bOn)
{
	bNCCoopItwWnd = bOn;
}

void NetClient_CoopItwPage()
{
	NetClient_CoopDlgClose();		// the dialog with the trader has ended
	if (bNCCoopItwWnd) { Event("NetCoopItw_Refresh"); return; }
	if (CheckAttribute(&NCCoopPg, "p11.end"))
	{
		if (CheckAttribute(&NCCoopPg, "p11.msg")) { if (NCCoopPg.p11.msg != "") { Log_SetStringToLog(NCCoopPg.p11.msg); } }
		return;
	}
	if (!bNetLandActive) { NetClient_CoopRemoteSend(3, 3, 0, 0, ""); return; }
	bool bL = false;
	if (CheckAttribute(&InterfaceStates, "Launched")) { bL = sti(InterfaceStates.Launched); }
	if (bL)
	{
		NetClient_CoopRemoteSend(3, 3, 0, 0, "");
		Log_SetStringToLog("Торговец хоста: закройте окно и поговорите с ним снова");
		return;
	}
	Interfaces[INTERFACE_NET_DUMP].SectionName = "GPK\net\interfaces\CoopItTrade.c";
	Interfaces[INTERFACE_NET_DUMP].IniFile = "RESOURCE\INI\INTERFACES\itemstrade.ini";
	if (procInterfacePrepare(INTERFACE_NET_DUMP))
	{
		nPrevInterface = -1;
		CurrentInterface = INTERFACE_NET_DUMP;
		NetClient_CoopItwShown(true);
		InitInterface(Interfaces[CurrentInterface].IniFile);
		NetLand_KeepSceneBehind();
	}
}

// s77: the icon of a door (characters\characters_events.c chrCoopReloadIcon) for a coop player who asks the host for the doors:
// a net location keeps every door shut (chrDisableReloadToLocation), the icon shows the door itself. -1: single player decides
int NetClient_CoopDoorIcon(ref rLoc, string sLct)
{
	if (!bNCCoop || !bNetClientConnected || !bNetLandActive) { return -1; }
	if (!bNCCoopDlgOk && !bNCCoopWalk) { return -1; }
	if (sLct == "") { return -1; }
	if (rLoc.id == "My_Deck" && sLct == "reload2") { if (!CheckAttribute(rLoc, "reload.l2")) { return 1; } }		// s87: the ladder of the hold is open (the host has it, GPK\ShipWalk.c)
	if (!chrCheckReload(rLoc, sLct)) { return 0; }
	return 1;
}

// ================================================================================================
// s78: cards / dice with a sailor of the host (page 12): the game of single player runs here (interface\boal_cards.c,
// interface\boal_dice.c) with our own money (the money of our officer) against a sailor made here; the end goes back to the
// host (NetClient_CoopGameOver, NSC_COOP_REMOTE kind 4)
// ================================================================================================
void NetClient_CoopGamePage()
{
	NetClient_CoopDlgClose();		// the dialog with the sailor has ended
	if (!CheckAttribute(&NCCoopPg, "p12.g")) { return; }
	if (!bNetLandActive || bNCCoopGameOn) { NetClient_CoopRemoteSend(4, 2, 0, 0, ""); return; }
	bool bL = false;
	if (CheckAttribute(&InterfaceStates, "Launched")) { bL = sti(InterfaceStates.Launched); }
	if (bL)
	{
		NetClient_CoopRemoteSend(4, 2, 0, 0, "");
		Log_SetStringToLog("Игра: закройте окно и поговорите с матросом снова");
		return;
	}
	int iGame = sti(NCCoopPg.p12.g);
	ref mc = GetMainCharacter();
	int iC = GetCharacterIndex("CoopGameNpc");
	if (iC < 0) { iC = NPC_GenerateCharacter("CoopGameNpc", "citiz_1", "man", "man", 1, PIRATE, -1, false); }
	if (iC < 0) { NetClient_CoopRemoteSend(4, 2, 0, 0, ""); return; }
	ref rN;
	makeref(rN, Characters[iC]);
	rN.money = sti(NCCoopPg.p12.nm);
	rN.FaceId = 1;
	if (CheckAttribute(&NCCoopPg, "p12.nf")) { rN.FaceId = NCCoopPg.p12.nf; }
	rN.name = "Матрос";
	if (CheckAttribute(&NCCoopPg, "p12.nn")) { rN.name = NCCoopPg.p12.nn; }
	rN.lastname = "";
	DeleteAttribute(rN, "Quest.DiceCheats");
	iNCCoopGameMoney0 = -1;
	if (CheckAttribute(mc, "money")) { iNCCoopGameMoney0 = sti(mc.money); }
	mc.money = sti(NCCoopPg.p12.mm);
	if (!CheckAttribute(mc, "FaceId")) { if (CheckAttribute(&NCCoopPg, "p12.mf")) { mc.FaceId = NCCoopPg.p12.mf; } }
	string sG = "Cards";
	string sSec = "GPK\interface\boal_cards.c";
	string sIni = "RESOURCE\INI\INTERFACES\boal_cards.ini";
	if (iGame == 2)
	{
		sG = "Dice";
		sSec = "GPK\interface\boal_dice.c";
		sIni = "RESOURCE\INI\INTERFACES\boal_dice.ini";
	}
	mc.GenQuest.(sG).npcharIdx = iC;
	mc.GenQuest.(sG).iRate = sti(NCCoopPg.p12.rate);
	mc.GenQuest.(sG).SitType = false;
	Interfaces[INTERFACE_NET_DUMP].SectionName = sSec;
	Interfaces[INTERFACE_NET_DUMP].IniFile = sIni;
	if (procInterfacePrepare(INTERFACE_NET_DUMP))
	{
		nPrevInterface = -1;
		CurrentInterface = INTERFACE_NET_DUMP;
		bNCCoopGameOn = true;
		InitInterface(Interfaces[CurrentInterface].IniFile);
		NetLand_KeepSceneBehind();
		Trace("COOP s78: the game " + iGame + " with " + rN.name + ", rate " + NCCoopPg.p12.rate + ", our money " + mc.money);
		return;
	}
	NetClient_CoopGameMoneyBack();
	NetClient_CoopRemoteSend(4, 2, 0, 0, "");
}

void NetClient_CoopGameMoneyBack()
{
	ref mc = GetMainCharacter();
	if (iNCCoopGameMoney0 >= 0) { mc.money = iNCCoopGameMoney0; }
	else { DeleteAttribute(mc, "money"); }
	iNCCoopGameMoney0 = -1;
}

// interface\boal_cards.c / boal_dice.c Exit: true = it was the game of the host (no time, no quests of single player here)
bool NetClient_CoopGameOver(int iWin, int iLose)
{
	if (!bNCCoopGameOn) { return false; }
	bNCCoopGameOn = false;
	ref mc = GetMainCharacter();
	int iMy = 0;
	if (CheckAttribute(mc, "money")) { iMy = sti(mc.money); }
	int iHis = 0;
	int iC = GetCharacterIndex("CoopGameNpc");
	if (iC >= 0) { if (CheckAttribute(&Characters[iC], "money")) { iHis = sti(Characters[iC].money); } }
	if (iWin > 99) { iWin = 99; }
	if (iLose > 99) { iLose = 99; }
	NetClient_CoopRemoteSend(4, 1, iWin * 100 + iLose, iMy, "" + iHis);
	Trace("COOP s78: the game is over: our money " + iMy + ", his " + iHis + ", won " + iWin + ", lost " + iLose);
	NetClient_CoopGameMoneyBack();
	return true;
}

// ================================================================================================
// s78: the locators of our own location to the host (a tavern: the places to sit, a fort: the soldiers and the patrol): he
// makes the people as his game would (net\coop\CoopHost.c CoopPop_*)
// ================================================================================================
void NetClient_CoopPopSend()
{
	if (iNCCoopPopGen == iNetLandGen) { return; }
	iNCCoopPopGen = iNetLandGen;
	if (!IsEntity(loadedLocation)) { return; }
	bool bTav = CheckAttribute(loadedLocation, "habitues");
	bool bFort = false;
	if (CheckAttribute(loadedLocation, "type")) { if (loadedLocation.type == "fort") { bFort = true; } }
	if (!bTav && !bFort) { return; }
	int n = 0;
	if (bTav) { n = n + NetClient_CoopPopGrp("sit", 1); }
	if (bFort)
	{
		n = n + NetClient_CoopPopGrp("soldiers", 2);
		n = n + NetClient_CoopPopGrp("patrol", 3);
	}
	NetClient_CoopRemoteSend(5, 2, 0, 0, sNetLandLoc);
	Trace("COOP s78: " + n + " locators of " + sNetLandLoc + " to the host");
}

int NetClient_CoopPopGrp(string sGrp, int iCode)
{
	if (!CheckAttribute(loadedLocation, "locators." + sGrp)) { return 0; }
	aref aG;
	makearef(aG, loadedLocation.locators.(sGrp));
	int n = GetAttributesNum(aG);
	if (n > 60) { n = 60; }
	for (int i=0; i<n; i++) { NetClient_CoopRemoteSend(5, 1, iCode, 0, GetAttributeName(GetAttributeN(aG, i))); }
	return n;
}
