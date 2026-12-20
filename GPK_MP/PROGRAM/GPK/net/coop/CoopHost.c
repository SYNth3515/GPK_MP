// ================================================================================================
// COOP s49: "Кооп: Офицеры" - the host side. The host plays his single player save: the story, the quests, the dialogs
// and the moves between the locations are his. The other players join through "Сетевая игра" (the game type 4 =
// COOP_GAMETYPE in the server lists) and become his officers / companions.
//
// This segment is loaded by interface\BaseInterface.c (CoopBoot_Check) after the load of the save and stays loaded for
// the whole coop game: a save brings back the scripts it was made with, a segment is compiled from the disk. So the coop
// parts of the protocol (the connect, CH_NC_COOP) are handled here, not by the main segment of the save (it may be older).
// RULE: a function of this segment is called from other segments only by an event (an undeclared identifier there).
//
// Stage 1 (s49): the server next to the single player game, seen in the LAN / Internet lists.
// Stage 2 (s49b): the join of an officer: his skin, his progress (the coop profile of the player), a character of the
// host's save "CoopOff_<nick>" (new: the start kit of the host's hero type, PIRATES by the loadout) in the party of the
// host and in a free boarding slot. Esc menu: the host can wear the skin of his net profile.
// Next: the officer controlled by his player in the location of the host, the NPC sync, the sea, the common boarding.
// ================================================================================================
// s49c: no includes - the defines of the main segment are seen here and a second #define of them is a compile error;
// the coop constants have own names (the main segment of an old save has no CoopDefs.h)
#define CH_NC_COOP		23		// NC_COOP of net\coop\CoopDefs.h
#define CH_NSC_COOP_JOIN		0
#define CH_NSC_COOP_PROG		1
#define CH_NSC_COOP_PERKS		2
#define CH_NSC_COOP_JOINDONE		3
#define CH_NSC_COOP_ITEMS		4		// s50u
#define CH_NSC_COOP_HITEMS		23		// s50u
#define CH_NSC_COOP_ITEMACT		5		// s50z
#define CH_NSC_COOP_DLG		6		// s68: the dialogs in the name of the host
#define CH_DLG_PAGE		9		// s68: the page (NSC_COOP_HPAGE) of the dialog
#define CH_NSC_COOP_REMOTE		7		// s69: the store / the doors of a player
#define CH_STORE_PAGE		10		// s69: the page of the store window
#define CH_ITW_PAGE		11		// s77: the page of the item trade window
#define CH_GAME_PAGE		12		// s78: cards / dice with a sailor on the machine of the player
#define CH_NSC_COOP_SOLO		32		// s70: the own location of a player (NSC_COOP_SOLO)
#define CH_NSC_COOP_SOLONPC		33		// s70: the NPC of his location
#define CH_NSC_COOP_AWAY		34		// s70: a player has gone to a location of his own
#define CH_NSC_COOP_SOLOEV		8		// s72: an NPC of the own location of a player has died there
#define CH_NSC_COOP_SOLOMAP		9		// s73: the slots of the NPC of the leader of an own location
#define CH_NSC_COOP_SOLOLEAD		35		// s73: who leads an own location (+ the relations of the host to the nations)
#define CH_NSC_COOP_SOLOLOOT		36		// s73: to the leader: the things of his body k go to a player
#define CH_NSC_COOP_LOOT		37		// s73: a player has taken things from a box / a body
#define CH_NSC_COOP_FX		38		// s74: what a dialog in the game of a player has changed (the money / the reputation of the host, the things)
#define CH_NSC_COOP_LDLG		39		// s74: a page of the dialog that the leader of an own location runs for another player there
#define CH_NSC_COOP_LDLGREQ		40		// s74: to the leader: start / link / end of that dialog
#define CH_NSC_COOP_BOX		41		// s74: a player opens a box: the contents of the host
#define CH_NSC_COOP_BOXUP		42		// s74: the contents of that box in the game of the player (the host had none)
#define CH_NSC_COOP_SHIPWALK		44		// s75: a player walks the ship of the host while he sails (1 go, 2 back)
#define CH_NSC_COOP_BOXC		43		// s74: the contents of a box of the host to a player
#define CH_NSC_COOP_STATE		10
#define CH_NSC_COOP_PROGRESS		11
#define CH_NSC_COOP_HPERKS		12
#define CH_NSC_COOP_FF		15		// s49g: the damage between the host and the officers
#define CH_NSC_COOP_HPAGE		26		// s52: the F2 pages of a player (CoopPg_*)
#define CH_NSC_COOP_RAIN		27		// s52: the rain of the host (CoopRain_SendTo)
#define CH_WHERE_LAND		0
#define CH_WHERE_SEA		1
#define CH_WHERE_MAP		2
#define CH_NET_VERSION		122		// COOP_NET_VERSION = NET_SCRIPT_VERSION of this build
#define CH_MS_UPDATETIME		15000		// MASTERSERVER_UPDATETIME of NetServer.c

#define COOP_GAMETYPE		4		// NETGAME_COOP
#define COOP_MAXPLAYERS		9		// the host + 8 officers (s79: was 4)
#define COOP_TEST_DWORD		12345678	// NET_TEST_DWORD (net\Common.h is not included: it declares objects)
#define COOP_MAXCLIENTS		32		// the players (NET_MAXPLAYERS); the slots 32..81 of NET_MAXCLIENTS are the bots
#include "GPK\net\coop\CoopHostLand.c"		// s49f: the host on land (its defines are used below)
#include "GPK\net\coop\CoopHostSea.c"		// s50: the host at sea (the players watch it)

object CoopHost;
int iCoopHostTick = 0;
int iCoopStaleAt = 0;		// s49l
int iCoopSpeedAt = 0;		// s49m: the speed of the game is sent again (CoopHost_SpeedTick)
int iCoopDeadMsgAt = 0;		// s49m: the message of the death of the host again
int iCoopDlgW = -1;		// s68: the player that talks in the name of the host
int iCoopDlgAt = 0;
int iCoopDlgNpc = -1;
int iCoopDlgGen = 0;
bool bCoopDlgAns = false;
int iCoopDlgEndAt = 0;
bool bCoopDlgIfTold = true;

// called by interface\BaseInterface.c (CoopBoot_Check) with the config in InterfaceStates.CoopStart
void CoopHost_StartEvent()
{
	if (!CheckAttribute(&InterfaceStates, "CoopStart.ServerName")) { Trace("COOP s49: no coop config"); return; }
	aref arCfg;
	makearef(arCfg, InterfaceStates.CoopStart);
	CoopHost_Start(arCfg);
	DeleteAttribute(&InterfaceStates, "CoopStart");
}

void CoopHost_Start(ref rCfg)
{
	Trace("COOP s49: coop host start, server " + rCfg.ServerName + " port " + rCfg.ServerPort);
	// the save brings back the state of the session it was made in: no server, no net layers run after a load
	bNetServerIsStarted = false;
	bNetActive = false;
	DeleteAttribute(&CoopHost, "");

	CoopHost_NetStart();

	object oP;
	oP.ServerName = rCfg.ServerName;
	oP.ServerPort = sti(rCfg.ServerPort);
	oP.ServerPassword = rCfg.ServerPassword;
	oP.AdminPassword = rCfg.AdminPassword;
	oP.Dedicated = 0;
	oP.P2P = sti(rCfg.P2P);
	oP.LanServer = sti(rCfg.LanServer);
	oP.InetServer = sti(rCfg.InetServer);
	oP.UpdateMasterServer = true;
	oP.MaxFps = 100;
	oP.GameType = COOP_GAMETYPE;
	oP.NumTeams = 1;
	oP.MaxPlayers = COOP_MAXPLAYERS;
	oP.GameSpeed = 1.0;
	oP.TimeLimit = 0;
	oP.StartPosition = 0;
	oP.Credit = 0;
	oP.MaxShipClass = 1;
	oP.BotSkill = 2;
	oP.IslandID = "";
	oP.LandLoc = "";
	oP.WeatherID = "";
	oP.Tornado = 0;
	oP.AllowUpload = true;
	oP.AllowDownload = true;
	oP.Respawn = 0;
	oP.RespawnTime = 30;
	oP.NoBoarding = 0;
	oP.PassivePerks = 0;
	oP.ActivePerks = 0;
	oP.LateJoin = 1;
	oP.PistolReload = 0;
	oP.FastBoarding = 0;
	Net_CreateServer(&oP);
	// s49m: the Net entity puts the engine into the net mode (the modules of the sea look for NetSea / NetShip: seafoam crashed
	// at the sea); 2 = the single player mode for the modules, the game does not pause in another window (patch p59)
	SendMessage(&Net, "ll", 1026, 2);

	// the messages of the clients come here first (the connect and CH_NC_COOP), the rest goes to the main segment
	DelEventHandler("NetServer_OnNetMessage", "NetServer_OnNetMessage");
	SetEventHandler("NetServer_OnNetMessage", "CoopHost_OnNetMessage", 0);
	SetEventHandler("frame", "CoopHost_Frame", 0);
	SetEventHandler("CoopHost_SkinEvent", "CoopHost_SkinEvent", 0);		// interface\game_menu.c
	SetEventHandler("CoopHost_FFEvent", "CoopHost_FFEvent", 0);
	SetEventHandler("CoopHost_InitEvent", "CoopHost_InitEvent", 0);		// s49s: "Игроки инициируют бой"			// s49g: interface\game_menu.c "Урон от своих"
	SetEventHandler("CoopHost_AdmFill", "CoopHost_AdmFill", 0);			// s49j: interface\game_menu.c "Админ-меню"
	SetEventHandler("CoopHost_AdmCmd", "CoopHost_AdmCmd", 0);
	SetEventHandler("CoopHost_DlgEvent", "CoopHost_DlgEv", 0);		// s67: dialog.c Dialog_CoopLater
	SetEventHandler("CoopHost_DlgRemote", "CoopHost_DlgRemote", 0);		// s68: dialog.c Dialog_CoopRemote
	SetEventHandler("CoopHost_RemoteIf", "CoopHost_RemoteIf", 0);		// s69: dialog.c Dialog_CoopRIf
	SetEventHandler("CoopHost_OffMoney", "CoopHost_OffMoney", 0);		// s78: dialog.c Dialog_CoopMoney
	SetEventHandler("CoopHost_ItemsAgain", "CoopHost_ItemsAgain", 0);		// s67
	SetEventHandler("CoopHost_ToMenuEvent", "CoopHost_ToMenuEvent", 0);	// s49p: interface\game_menu.c "Выход"
	SetEventHandler("CoopHost_ReloadEvent", "CoopHost_ReloadEvent", 0);	// s49l: interface\save_load.c: the host loads a save
	SetEventHandler("Control Activation", "CoopHost_OnControl", 0);		// s49l: F9
	// s49m: the death of the host: a message instead of the death screen (Loc_ai\LAi_events.c, seadogs.c GameOverE)
	DelEventHandler("LAi_event_GameOver", "LAi_GameOver");
	SetEventHandler("LAi_event_GameOver", "CoopHost_GameOver", 0);
	DelEventHandler("GameOverEvent", "GameOverE");
	SetEventHandler("GameOverEvent", "CoopHost_GameOverSea", 0);
	DeleteAttribute(&CoopHost, "Dead");
	// s49g: the exit of the game: the officers are told at once (the guaranteed "disconnect" of Net_DeleteServer was never sent:
	// the server entity goes right after it, the clients stayed in the location of a host that was gone)
	DelEventHandler("ExitApplication", "NetServer_ExitApplication");
	SetEventHandler("ExitApplication", "CoopHost_ExitApplication", 0);
	CoopHost_ChatStart();		// s49g: the chat of the host (he is no client: the client chat is not there)
	// s49c: the master lists only the servers of the version of the client: the main segment of the save sent its own one
	if (sti(oP.InetServer))
	{
		DelEventHandler("NetServer_UpdateMasterServerInfo", "NetServer_UpdateMasterServerInfo");
		SetEventHandler("NetServer_UpdateMasterServerInfo", "CoopHost_UpdateMaster", 0);
		CoopHost_SendMaster(NSC_MASTERSERVER_ADDSERVER);
	}

	CoopHost.Active = true;
	CoopHost.SaveName = rCfg.SaveName;
	CoopHost.DlgHost = 0;		// s68: "Игроки говорят за хоста" of the server window (interface\save_load.c)
	if (CheckAttribute(rCfg, "DlgHost")) { CoopHost.DlgHost = sti(rCfg.DlgHost); }
	iCoopDlgW = -1;
	CoopHost.Profile = rCfg.Profile;
	InterfaceStates.CoopActive = 1;		// the Esc menu shows the switch of the skin (cleared by CoopBoot_Check on every load)
	Trace("COOP s49: coop server started: lan " + oP.LanServer + " inet " + oP.InetServer + " p2p " + oP.P2P);
	Log_Info("Кооп: Офицеры - сервер запущен, порт " + oP.ServerPort);
	CoopHost_StaleOfficers();		// s49l: nobody is connected yet
	CoopHost_ApplySkin();		// the switch of the Esc menu is kept in the save (pchar.CoopMPSkin)
}

// Net_Start without the client: the host does not join his own server, he is the single player hero
void CoopHost_NetStart()
{
	// s49d: bNetActive stays false: it switches the controls (GetCurControlGroup) and the Esc menu to the net game,
	// the host is the single player hero; the server code does not look at it
	bNetActive = false;
	LayerCreate("net_realize", 1);
	LayerSetRealize("net_realize", 1);
	LayerCreate("net_execute", 1);
	LayerSetExecute("net_execute", 1);
	LayerFreeze("net_realize", false);
	LayerFreeze("net_execute", false);

	Net_Init();
	if (!IsEntity(&Net))
	{
		CreateEntity(&Net, "Net");
		LayerAddObject("net_execute", &Net, -1);
		LayerAddObject("net_realize", &Net, -1);
	}

	Net_InitShips();
	Net_InitGoods();
	Net_InitCannons();
	Net_InitSkills();
	// no Net_InitIslands: it runs IslandsInit when the net islands are empty and would reset the islands of the save
	Net_InitPerks();
	Net_InitRewards();
	Net_InitUpgrades();

	SetEventHandler("NetFileSend_SendData", "NetFileSend_SendData", 0);
	SetEventHandler("NetFileSend_TransferReady", "NetFileSend_TransferReady", 0);
}

bool CoopHost_IsActive()
{
	if (!CheckAttribute(&CoopHost, "Active")) { return false; }
	return sti(CoopHost.Active);
}

// ------------------------------------------------------------------------------------------------
// the messages of the clients (a copy of server\OnNetMessage.c NetServer_OnNetMessage with the coop parts)
// ------------------------------------------------------------------------------------------------
void CoopHost_OnNetMessage()
{
	ref rClient;
	int dwIP = GetEventData();
	int wPort = GetEventData();
	int iMsg = GetEventData();
	int iPacketIndex = GetEventData();

	if (NetServer_CheckForBan(dwIP, wPort, iMsg)) { return; }

	int wNetClientID = NMGetClientID(iMsg);
	if (iPacketIndex)
	{
		int iSMsg = NMCreate();
		NMAddByte(iSMsg, NC_GARANTED);
		NMAddWord(iSMsg, iPacketIndex);
		NetServer_SendMessageDirect(dwIP, wPort, iSMsg);
		NMDelete(iSMsg);
		if (wNetClientID != DST_INVALID)
		{
			rClient = NetServer_GetClient(wNetClientID);
			// COOP s87: the number of a guaranteed packet is a word: after its wrap every new packet was "old" and dropped (the blows of
			// the NPC, the death of the host in a long game): old = the same or up to 16384 behind
			int iPkD = iPacketIndex - sti(rClient.LastPacketIndex);
			if (iPkD == 0) { return; }
			if (iPkD < 0 && iPkD > -16384) { return; }
			rClient.LastPacketIndex = iPacketIndex;
		}
	}

	int iCode = NMGetByte(iMsg);
	bool bKnown = true;
	if (wNetClientID < COOP_MAXCLIENTS)
	{
		if (!sti(NSClients[wNetClientID].Use)) { bKnown = false; }
	}
	if (!bKnown)
	{
		bool bBye = true;
		if (iCode == NC_DISCONNECT) { bBye = false; }
		if (iCode == NC_GARANTED) { bBye = false; }
		if (iCode == NC_CONNECT) { bBye = false; }
		if (iCode == NC_BROADCAST) { bBye = false; }
		if (bBye)
		{
			int iByeSMsg = NMCreate();
			NMAddByte(iByeSMsg, NC_CONNECT);
			NMAddByte(iByeSMsg, NSC_CONNECT_DISCONNECT);
			NetServer_SendMessageDirect(dwIP, wPort, iByeSMsg);
			NMDelete(iByeSMsg);
		}
		if (iCode != NC_CONNECT && iCode != NC_BROADCAST) { return; }
	}
	if (wNetClientID < COOP_MAXCLIENTS)
	{
		rClient = NetServer_GetClient(wNetClientID);
		rClient.wPort = wPort;
	}

	switch (iCode)
	{
		case NC_GARANTED:		NetServer_OnGaranted(wNetClientID, iMsg);		break;
		case NC_PING:			NetServer_OnPing(wNetClientID, iMsg);			break;
		case NC_SAY:			CoopHost_OnSay(wNetClientID, iMsg);				break;		// s49g: the host sees it too
		case NC_CONNECT:		CoopHost_OnConnect(dwIP, wPort, iMsg);			break;
		case NC_DISCONNECT:		CoopHost_OnDisconnect(wNetClientID, iMsg);		break;
		case NC_COMMAND:		CoopHost_OnCommand(wNetClientID, iMsg);			break;		// s49n: the admin of a coop game
		case NC_BROADCAST:		NetServer_OnBroadcast(dwIP, wPort, iMsg);		break;
		case NC_MASTERSERVER:	NetServer_OnMasterServer(dwIP, wPort, iMsg);	break;
		case NC_FILE:			NetServer_OnFile(wNetClientID, iMsg);			break;
		case NC_SERVERINFO:		NetServer_OnServerInfo(wNetClientID, iMsg);		break;
		case NC_STATISTICS:		NetServer_OnStatistics(wNetClientID, iMsg);		break;
		case CH_NC_COOP:			CoopHost_OnCoop(wNetClientID, iMsg);			break;
		case CH_NC_LAND:			CoopLand_OnLand(wNetClientID, iMsg);			break;		// s49f
		case CH_NC_SHIP:			CoopSea_OnShip(wNetClientID, iMsg);			break;		// s50q: an officer fires the cannons of the host
	}
}

void CoopHost_Reject(int dwIP, int wPort, int iCode)
{
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, NC_CONNECT);
	NMAddByte(iSMsg, iCode);
	NetServer_SendMessageDirect(dwIP, wPort, iSMsg);
	NMDelete(iSMsg);
}

// the connect of an officer (server\OnConnect.c without the lobby and the parked ships). The answer has the byte coop = 1
void CoopHost_OnConnect(int dwIP, int wPort, int iMsg)
{
	int i;
	int iNetTestDword = NMGet24(iMsg);
	bool bLocal = NetServer_IsLocalIP(dwIP);
	if (bLocal && !sti(NetServer.LanServer)) { CoopHost_Reject(dwIP, wPort, NSC_CONNECT_REJECTED); return; }
	if (!bLocal && !sti(NetServer.InetServer)) { CoopHost_Reject(dwIP, wPort, NSC_CONNECT_REJECTED); return; }
	if (iNetTestDword != COOP_TEST_DWORD) { CoopHost_Reject(dwIP, wPort, NSC_CONNECT_REJECTED); return; }
	int iClientNetVersion = NMGetByte(iMsg);
	if (iClientNetVersion != CH_NET_VERSION) { CoopHost_Reject(dwIP, wPort, NSC_CONNECT_REJECTED_DIFFERENT_VERSION); return; }

	string sNickName = NMGetString(iMsg);
	string sNickPassword = NMGetString(iMsg);
	string sServerPassword = NMGetString(iMsg);
	string sShipName = NMGetString(iMsg);
	string sFaceImage = NMGetString(iMsg);
	string sFlagImage = NMGetString(iMsg);
	string sSailImage = NMGetString(iMsg);
	int iSailColor = NMGetDword(iMsg);

	for (i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!sti(NSClients[i].Use)) { continue; }
		if (sti(NSClients[i].dwIP) != dwIP || sti(NSClients[i].wPort) != wPort) { continue; }
		return;		// a copy of the request (P2P resend)
	}
	if (NetServer.ServerPassword != "" && sServerPassword != NetServer.ServerPassword) { CoopHost_Reject(dwIP, wPort, NSC_CONNECT_NEED_PASSWORD); return; }
	// the same nick again (his game crashed): the old connection goes
	for (i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!sti(NSClients[i].Use)) { continue; }
		if (NSClients[i].NickName != sNickName) { continue; }
		Trace("COOP s49: " + sNickName + " connects again, the old connection of slot " + i + " is dropped");
		CoopHost_OfficerLeaves(i);
		NetServer_DropClient(i);
	}
	if (NetServer_GetClientsNum() >= sti(NetServer.MaxClients)) { CoopHost_Reject(dwIP, wPort, NSC_CONNECT_REJECTED_SERVER_FULL); return; }
	int wNetClientID = NetServer_FindFreeClientID();
	if (wNetClientID == DST_INVALID) { CoopHost_Reject(dwIP, wPort, NSC_CONNECT_REJECTED); return; }

	NetServer_AddClient(wNetClientID, dwIP, wPort);
	ref rClient = NetServer_GetClient(wNetClientID);
	rClient.Use = true;
	rClient.dwIP = dwIP;
	rClient.wPort = wPort;
	rClient.NickName = sNickName;
	rClient.NickPassword = sNickPassword;
	NetServer_InitNewClientSlot(rClient, sShipName, sFaceImage, sFlagImage, sSailImage, iSailColor);
	DeleteAttribute(rClient, "Coop");
	rClient.Coop.Char = -1;

	int iSMsg = NMCreate();
	NMAddByte(iSMsg, NC_CONNECT);
	NMAddByte(iSMsg, NSC_CONNECT_ACCEPTED);
	NMAddClientID(iSMsg, wNetClientID);
	NMAddString(iSMsg, "", 32);		// no map of RESOURCE\Downloads
	NMAddByte(iSMsg, 1);			// coop
	NetServer_SendMessage(wNetClientID, iSMsg, true);
	NMDelete(iSMsg);
	Trace("COOP s49: officer " + sNickName + " connected from " + inet_ntoa(dwIP) + ":" + ntohs(wPort) + " slot " + wNetClientID);

	// the players of the chat (the format of NSC_CLIENT_CONNECTED, server\OnConnect.c)
	CoopHost_SendClientConnected(DST_ALL, rClient, 1);
	for (i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!sti(NSClients[i].Use)) { continue; }
		if (i == wNetClientID) { continue; }
		CoopHost_SendClientConnected(wNetClientID, &NSClients[i], 0);
	}
}

void CoopHost_SendClientConnected(int wTo, ref rC, int iAnnounce)
{
	int iColor = argb(255, 255, 255, 255);
	if (CheckAttribute(rC, "Ship.Sails.Color")) { iColor = sti(rC.Ship.Sails.Color); }
	string sShip = "";
	if (CheckAttribute(rC, "Ship.Name")) { sShip = rC.Ship.Name; }
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, NC_CLIENT);
	NMAddByte(iSMsg, NSC_CLIENT_CONNECTED);
	NMAddClientID(iSMsg, sti(rC.ID));
	NMAddString(iSMsg, rC.NickName, 24);
	NMAddString(iSMsg, sShip, 24);
	NMAddString(iSMsg, rC.UserData.Face, 12);
	NMAddString(iSMsg, rC.UserData.Flag, 12);
	NMAddString(iSMsg, rC.UserData.Sail, 12);
	NMAddDword(iSMsg, iColor);
	NMAddByte(iSMsg, 0);		// buy ready
	NMAddByte(iSMsg, 0);		// keep ship
	NMAddByte(iSMsg, iAnnounce);
	NetServer_SendMessage(wTo, iSMsg, true);
	NMDelete(iSMsg);
}

void CoopHost_OnDisconnect(int wNetClientID, int iMsg)
{
	if (iCoopDlgW == wNetClientID) { iCoopDlgW = -1; Event("Dialog_CoopRemote", "llll", 3, wNetClientID, 0, 0); }		// s68
	if (wNetClientID >= 0 && wNetClientID < COOP_MAXCLIENTS)		// s69
	{
		DeleteAttribute(&NSClients[wNetClientID], "Coop.Ps");
		DeleteAttribute(&NSClients[wNetClientID], "Coop.Store");
	}
	CoopHost_OfficerLeaves(wNetClientID);
	NetServer_OnDisconnect(wNetClientID, iMsg);
}

// ------------------------------------------------------------------------------------------------
// CH_NC_COOP from a client. RULE: every field is read before any return
// ------------------------------------------------------------------------------------------------
void CoopHost_OnCoop(int wID, int iMsg)
{
	int i, iV;
	int iDlgArg = 0;		// s68
	int iRmK, iRmOp, iRmA, iRmQ;		// s69
	string sRmS;
	string sName, sPart;
	int iSub = NMGetByte(iMsg);
	if (wID < 0 || wID >= COOP_MAXCLIENTS) { return; }		// one message per packet on the server: nothing else to read
	ref rC = NetServer_GetClient(wID);
	switch (iSub)
	{
		case CH_NSC_COOP_JOIN:
			DeleteAttribute(rC, "Coop.Join");
			rC.Coop.Join.Model = NMGetString(iMsg);
			rC.Coop.Join.Ani = NMGetString(iMsg);
			rC.Coop.Join.Sex = NMGetString(iMsg);
			rC.Coop.Join.Face = NMGetString(iMsg);
			rC.Coop.Join.Blade = NMGetString(iMsg);
			rC.Coop.Join.Gun = NMGetString(iMsg);
			rC.Coop.Join.Perks = "";
			rC.Coop.Join.It0 = "";		// s50u
			DeleteAttribute(rC, "Coop.ItSent0");
			DeleteAttribute(rC, "Coop.ItSent1");
			rC.Coop.Join.It1 = "";
		break;
		case CH_NSC_COOP_PROG:
			rC.Coop.Join.Has = NMGetByte(iMsg);
			rC.Coop.Join.Rank = NMGetWord(iMsg);
			rC.Coop.Join.HP = NMGetWord(iMsg);
			for (i=1; i<=21; i++)
			{
				sName = GetSkillNameByIdx(i);
				rC.Coop.Join.Skill.(sName) = NMGetByte(iMsg);
			}
		break;
		case CH_NSC_COOP_PERKS:
			sPart = NMGetString(iMsg);
			iV = NMGetByte(iMsg);
			if (!CheckAttribute(rC, "Coop.Join.Perks")) { rC.Coop.Join.Perks = ""; }
			rC.Coop.Join.Perks = rC.Coop.Join.Perks + sPart;
		break;
		case CH_NSC_COOP_ITEMS:		// s50u
			iV = NMGetByte(iMsg);
			sPart = NMGetString(iMsg);
			i = NMGetByte(iMsg);
			if (iV == 0) { if (!CheckAttribute(rC, "Coop.Join.It0")) { rC.Coop.Join.It0 = ""; } rC.Coop.Join.It0 = rC.Coop.Join.It0 + sPart; }
			if (iV == 1) { if (!CheckAttribute(rC, "Coop.Join.It1")) { rC.Coop.Join.It1 = ""; } rC.Coop.Join.It1 = rC.Coop.Join.It1 + sPart; }
		break;
		case CH_NSC_COOP_ITEMACT:		// s50z: the items window of the player
			iV = NMGetByte(iMsg);
			sPart = NMGetString(iMsg);
			i = NMGetWord(iMsg);
			CoopHost_OnItemAct(wID, iV, sPart, i);
		break;
		case CH_NSC_COOP_DLG:		// s68
			iV = NMGetByte(iMsg);
			i = NMGetWord(iMsg);
			iDlgArg = NMGetByte(iMsg);
			CoopHost_DlgReq(wID, iV, i, iDlgArg);
		break;
		case CH_NSC_COOP_REMOTE:		// s69
			iRmK = NMGetByte(iMsg);
			iRmOp = NMGetByte(iMsg);
			iRmA = NMGetWord(iMsg);
			iRmQ = NMGetDword(iMsg);
			sRmS = NMGetString(iMsg);
			CoopHost_Remote(wID, iRmK, iRmOp, iRmA, iRmQ, sRmS);
		break;
		case CH_NSC_COOP_SOLOEV:		// s72
			iV = NMGetByte(iMsg);
			i = NMGetWord(iMsg);
			iDlgArg = NMGetByte(iMsg);
			CoopSolo_Ev(wID, iV, i, iDlgArg);
		break;
		case CH_NSC_COOP_SOLOMAP:		// s73
			CoopSolo_MapIn(wID, iMsg);
		break;
		case CH_NSC_COOP_LOOT:		// s73
			CoopSolo_LootIn(wID, iMsg);
		break;
		case CH_NSC_COOP_FX:		// s74
			CoopSolo_FxIn(wID, iMsg);
		break;
		case CH_NSC_COOP_LDLG:		// s74
			CoopSolo_LDlgIn(wID, iMsg);
		break;
		case CH_NSC_COOP_BOX:		// s74
			CoopSolo_BoxAsk(wID, iMsg);
		break;
		case CH_NSC_COOP_BOXUP:		// s74
			CoopSolo_BoxUp(wID, iMsg);
		break;
		case CH_NSC_COOP_SHIPWALK:		// s75
			iV = NMGetByte(iMsg);
			CoopWalk_Req(wID, iV);
		break;
		case CH_NSC_COOP_JOINDONE:
			CoopHost_MakeOfficer(wID);
			CoopHost_SendState(wID);
			CoopHost_SendProgress(wID);
			CoopHost_SendFF(wID);		// s49g
		break;
	}
}

// ------------------------------------------------------------------------------------------------
// the officer of a player: the character "CoopOff_<nick>" of the host's save
// ------------------------------------------------------------------------------------------------
void CoopHost_MakeOfficer(int wID)
{
	ref rC = NetServer_GetClient(wID);
	if (!CheckAttribute(rC, "Coop.Join.Model")) { Trace("COOP s49: officer " + wID + " without the join data"); return; }
	aref arJ;
	makearef(arJ, rC.Coop.Join);
	string sNick = rC.NickName;
	string sId = "CoopOff_" + sNick;
	string sModel = arJ.Model;
	string sAni = arJ.Ani;
	string sSex = arJ.Sex;
	if (sSex != "woman") { sSex = "man"; }

	bool bNew = false;
	int iChar = GetCharacterIndex(sId);
	if (iChar < 0)
	{
		iChar = NPC_GenerateCharacter(sId, sModel, sSex, sAni, 1, sti(pchar.nation), -1, false);
		bNew = true;
	}
	if (iChar < 0) { Trace("COOP s49: no free character for " + sId); return; }
	ref chr = GetCharacter(iChar);

	// s49t: a live body (the officer of a save in the location) keeps the animation set it was made with: CoopLand_OffDress
	// compares the loadout with it, not with the attributes put on here
	string sBodyKey = "";
	string sBodyFile = "";
	string sBodyAni = "";
	if (IsEntity(chr))
	{
		if (CheckAttribute(chr, "model.animfile")) { sBodyFile = chr.model.animfile; }
		if (CheckAttribute(chr, "model.animation")) { sBodyAni = chr.model.animation; }
		sBodyKey = chr.model;
		sBodyKey = sBodyKey + "|" + sBodyAni + "|" + sBodyFile;
	}

	// the skin of the net profile (every join: the player may have changed it)
	chr.name = sNick;
	chr.lastname = "";
	chr.model = sModel;
	// s49g: the animation of the skin: the musket is a thing of the loadout (CoopLand_OffDress puts it on in the location);
	// "mushketer" here made the single player take his blades away and the officer waved an empty hand
	chr.model.animation = NetLand_ModelAnim(sModel);
	DeleteAttribute(chr, "model.animfile");
	chr.CoopSkin = sModel;
	if (sBodyKey != "") { chr.CoopBodyKey = sBodyKey; }		// s49t
	chr.sex = sSex;
	chr.model.height = 1.8;
	if (sSex == "woman") { chr.model.height = 1.75; }
	string sFace = arJ.Face;
	if (findSubStr(sFace, "face_", 0) == 0 && strlen(sFace) > 5) { chr.FaceId = sti(strcut(sFace, 5, strlen(sFace) - 1)); }
	// s53: an NPC skin (npc_N, e.g. blood_0) has no face number: the HUD and the windows of the game (FACE128_<FaceId>) showed
	// nothing ("missed attribute: faceid"). Its portrait goes to the HUD (CoopFaceTex, landinterface.c), the FaceId is a face of
	// the same model or the one of FaceMaker
	DeleteAttribute(chr, "CoopFaceTex");
	if (NetLand_NpcNum(sFace) >= 1)
	{
		chr.CoopFaceTex = NetLand_NpcFaceTex(sFace);
		CoopHost_FaceOfModel(chr, sModel);
	}
	if (!CheckAttribute(chr, "FaceId")) { CoopHost_FaceOfModel(chr, sModel); }

	if (bNew) { CoopHost_InitNewOfficer(chr, arJ.Blade, arJ.Gun); }
	// s50x: an officer new in this save gets the kit of a new game (CoopHost_InitNewOfficer), the things of the profile stay
	// with the saves of the host (the profile only mirrors them for the look of the client)
	// s54: only an officer of this save takes the progress of the profile: a new game made the officer anew but the old
	// profile (rank 45, all skills 100) was put on him. A new officer starts as the officer of a new game.
	// s64: the save wins: an officer of this save keeps the rank, skills and perks of the save (a perk taken after the save
	// stayed after the load: the newer profile was put on him)
	if (!bNew) { Trace("COOP s64: the officer " + sId + " keeps the progress of this save (not the one of the profile)"); }
	else { Trace("COOP s54: the officer " + sId + " is new in this game: the progress of the profile is not taken"); }

	chr.CoopNick = sNick;
	chr.CoopOfficer = 1;
	chr.Dialog.Filename = "Enc_Officer_dialog.c";
	chr.Dialog.CurrentNode = "hired";
	chr.quest.OfficerPrice = 0;		// a player does not want a salary
	chr.OfficerWantToGo.DontGo = true;
	chr.loyality = MAX_LOYALITY;
	// s63: every officer of a player has these perks (Совместитель, Совместитель-универсал, Спасение на шлюпке)
	if (!CheckAttribute(chr, "perks.list.ByWorker")) { SetCharacterPerk(chr, "ByWorker"); }
	if (!CheckAttribute(chr, "perks.list.ByWorker2")) { SetCharacterPerk(chr, "ByWorker2"); }
	if (!CheckAttribute(chr, "perks.list.ShipEscape")) { SetCharacterPerk(chr, "ShipEscape"); }

	if (!IsCompanion(chr)) { if (!CoopHost_IsPassenger(iChar)) { AddPassenger(pchar, chr, false); } }
	SetCharacterRemovable(chr, false);		// s49l: not an officer of the hire (the leadership of the host)
	// s49m: the slots of the boarders (and their icons) are for the boarders of the host: the officer of a player takes none,
	// the coop code puts him next to the host (CoopLand_OffTake when his player has loaded the location)
	int iSlot = CoopHost_OfficerSlot(iChar);
	if (iSlot > 0) { CoopHost_SlotFree(iSlot); }
	iSlot = 0;
	rC.Coop.Char = iChar;
	rC.Coop.Slot = 0;
	DeleteAttribute(rC, "Coop.SpeedV");
	CoopHost_PlaceNearHost(chr);

	string sWho = "офицером";
	if (bNew) { CoopHost_ChatSys("Кооп: " + sNick + " присоединился " + sWho); }
	else { CoopHost_ChatSys("Кооп: " + sNick + " вернулся " + sWho); }
	Trace("COOP s49: officer " + sId + " char " + iChar + " new " + bNew + " slot " + iSlot + " model " + sModel);
	CoopAdm_Restore(wID, chr);		// s49s
}

// AddPassenger of single player does not see a passenger who is already there (a rejoin would add him twice)
bool CoopHost_IsPassenger(int iChar)
{
	if (!CheckAttribute(pchar, "Fellows.Passengers.Quantity")) { return false; }
	int iNum = sti(pchar.Fellows.Passengers.Quantity);
	for (int i=1; i<=iNum; i++)
	{
		string sAttr = "id" + i;
		if (!CheckAttribute(pchar, "Fellows.Passengers." + sAttr)) { continue; }
		if (sti(pchar.Fellows.Passengers.(sAttr)) == iChar) { return true; }
	}
	return false;
}

int CoopHost_OfficerSlot(int iChar)
{
	for (int i=1; i<4; i++)
	{
		if (GetOfficersIndex(pchar, i) == iChar) { return i; }
	}
	return 0;
}

// the officer appears next to the host now (on land), as an officer does after a move between locations
void CoopHost_PlaceNearHost(ref chr)
{
	if (bSeaActive && !bCabinStarted && !bDeckBoatStarted && !bAbordageStarted) { return; }		// s49o: the cabin / the hold at sea, s50t: the boarding
	if (FindLoadedLocation() < 0) { return; }
	string sLoc = LAi_FindNearestFreeLocator2Pchar("goto");
	if (sLoc == "") { sLoc = LAi_FindNearestFreeLocator2Pchar("reload"); }
	if (sLoc == "") { return; }
	string sGroup = "goto";
	if (!CheckAttribute(chr, "chr_ai.type")) { LAi_SetOfficerType(chr); }
	ChangeCharacterAddressGroup(chr, pchar.location, sGroup, sLoc);
}

// a new officer: PIRATES by the loadout of the net profile, the skills of the start, the kit of the host's hero type at a new game
void CoopHost_InitNewOfficer(ref chr, string sBlade, string sGun)
{
	string sFT = "Fencing";
	if (sBlade != "")
	{
		int iItm = FindItem(sBlade);
		if (iItm >= 0) { if (CheckAttribute(&Items[iItm], "FencingType")) { sFT = Items[iItm].FencingType; } }
	}
	bool bMush = false;
	if (sGun != "") { if (findSubStr(sGun, "mushket", 0) >= 0) { bMush = true; } }
	//                    S  P  E  C  I  A  L
	if (sFT == "FencingLight") { SetSPECIAL(chr, 4, 6, 5, 5, 5, 8, 5); }
	if (sFT == "Fencing")      { SetSPECIAL(chr, 6, 5, 6, 5, 5, 6, 5); }
	if (sFT == "FencingHeavy") { SetSPECIAL(chr, 8, 4, 8, 5, 4, 4, 5); }
	if (bMush)                 { SetSPECIAL(chr, 5, 8, 5, 5, 5, 5, 5); }
	chr.rank = 1;
	chr.Experience = 0;
	InitStartParam(chr);

	string sKit = "Corsair";
	if (CheckAttribute(pchar, "HeroParam.HeroType")) { sKit = pchar.HeroParam.HeroType; }
	string sItem = "";
	switch (sKit)
	{
		case "Master":		sItem = GetGeneratedItem("topor3");		TakeNItems(chr, "potion2", 1); break;
		case "Merchant":	sItem = GetGeneratedItem("blade1");		CoopHost_GivePistol(chr, "pistol2", 5); TakeNItems(chr, "potion1", 3); break;
		case "Adventurer":	sItem = GetGeneratedItem("Blade10");	TakeNItems(chr, "potion1", 2); break;
		case "Inquisitor":	sItem = GetGeneratedItem("blade5");		TakeNItems(chr, "potion1", 3); break;
		case "SecretAgent":	sItem = GetGeneratedItem("blade5");		break;
	}
	if (sItem == "")		// Corsair and the others (no "default:" - the labels are global, seadogs.c has one)
	{
		sItem = GetGeneratedItem("blade2");
		CoopHost_GivePistol(chr, "pistol1", 10);
		TakeNItems(chr, "potion1", 5);
	}
	if (sItem != "")
	{
		GiveItem2Character(chr, sItem);
		EquipCharacterbyItem(chr, sItem);
	}
	Trace("COOP s49: new officer " + chr.id + ": fencing " + sFT + " musket " + bMush + " kit " + sKit + " blade " + sItem);
}

void CoopHost_GivePistol(ref chr, string sPistol, int iShots)
{
	GiveItem2Character(chr, sPistol);
	EquipCharacterbyItem(chr, sPistol);
	TakeNItems(chr, "bullet", iShots);
	AddItems(chr, "GunPowder", iShots);
}

// the progress of the coop profile of the player: rank, skills, PIRATES, perks, health
void CoopHost_ApplyProgress(ref chr, aref arJ)
{
	int i;
	string sName;
	if (sti(arJ.Rank) < 1) { return; }
	chr.rank = sti(arJ.Rank);
	for (i=1; i<=14; i++)
	{
		sName = GetSkillNameByIdx(i);
		if (CheckAttribute(arJ, "Skill." + sName)) { if (sti(arJ.Skill.(sName)) > 0) { chr.Skill.(sName) = sti(arJ.Skill.(sName)); } }
	}
	for (i=15; i<=21; i++)
	{
		sName = GetSkillNameByIdx(i);
		if (CheckAttribute(arJ, "Skill." + sName)) { if (sti(arJ.Skill.(sName)) > 0) { chr.SPECIAL.(sName) = sti(arJ.Skill.(sName)); } }
	}
	string sPerks = arJ.Perks;
	int iLen = strlen(sPerks);
	int iFrom = 0;
	for (i=0; i<=iLen; i++)
	{
		bool bEnd = false;
		if (i == iLen) { bEnd = true; }
		else { if (strcut(sPerks, i, i) == ",") { bEnd = true; } }
		if (!bEnd) { continue; }
		if (i > iFrom)
		{
			string sPerk = strcut(sPerks, iFrom, i - 1);
			chr.perks.list.(sPerk) = true;
		}
		iFrom = i + 1;
	}
	// s49j: a profile with the buffer of the host (10000, s49f..s49i) keeps the health of the officer
	if (sti(arJ.HP) > 0 && sti(arJ.HP) < 3000) { LAi_SetHP(chr, stf(arJ.HP), stf(arJ.HP)); }
	ClearCharacterExpRate(chr);
}

// the player left: the officer goes from the boarding slot to the ship (a passenger), the save keeps him and his things
void CoopHost_OfficerLeaves(int wID)
{
	if (wID < 0 || wID >= COOP_MAXCLIENTS) { return; }
	if (!CheckAttribute(&NSClients[wID], "Coop.Char")) { return; }
	int iChar = sti(NSClients[wID].Coop.Char);
	CoopLand_Leave(wID);		// s49f: his officer leaves the location
	NSClients[wID].Coop.Char = -1;
	if (iChar < 0) { return; }
	int iSlot = CoopHost_OfficerSlot(iChar);
	if (iSlot > 0) { SetOfficersIndex(pchar, iSlot, -1); }
	CoopHost_ChatSys("Кооп: " + Characters[iChar].name + " отключился, офицер ждёт на корабле");
	Trace("COOP s49: officer char " + iChar + " left (slot " + iSlot + ")");
}

// ------------------------------------------------------------------------------------------------
// host -> client: the state of the host and the progress of the officer
// ------------------------------------------------------------------------------------------------
int CoopHost_Where()
{
	if (IsEntity(&worldMap)) { return CH_WHERE_MAP; }
	if (bSeaActive && !bCabinStarted && !bDeckBoatStarted && !bAbordageStarted) { return CH_WHERE_SEA; }		// s49o: the cabin / the hold, s50t: the boarding is land
	return CH_WHERE_LAND;
}

void CoopHost_SendState(int wID)
{
	ref rC = NetServer_GetClient(wID);
	int iChar = -1;
	if (CheckAttribute(rC, "Coop.Char")) { iChar = sti(rC.Coop.Char); }
	int iSlot = 0;
	string sShip = "";
	if (iChar >= 0)
	{
		iSlot = 1;		// s49m: an officer (no slot of the boarders any more)
		if (IsCompanion(&Characters[iChar]))
		{
			if (CheckAttribute(&Characters[iChar], "Ship.Name")) { sShip = Characters[iChar].Ship.Name; }
		}
	}
	string sIsland = "";
	int iLocIdx = FindLocation(pchar.location);
	if (iLocIdx >= 0) { if (CheckAttribute(&Locations[iLocIdx], "islandId")) { sIsland = Locations[iLocIdx].islandId; } }
	if (bSeaActive) { sIsland = ""; if (CheckAttribute(pchar, "Ship.pos.island")) { sIsland = pchar.Ship.pos.island; } }
	string sHost = GetFullName(pchar);
	string sLoc = pchar.location;
	int iWhere = CoopHost_Where();
	rC.Coop.SentLoc = sLoc + "|" + iWhere + "|" + iSlot + "|" + sShip;

	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_COOP);
	NMAddByte(iSMsg, CH_NSC_COOP_STATE);
	NMAddString(iSMsg, sHost, 32);
	NMAddString(iSMsg, sLoc, 32);
	NMAddByte(iSMsg, iWhere);
	NMAddString(iSMsg, sIsland, 32);
	NMAddByte(iSMsg, iSlot);
	NMAddString(iSMsg, sShip, 24);
	NetServer_SendMessage(wID, iSMsg, true);
	NMDelete(iSMsg);
}

void CoopHost_SendProgress(int wID)
{
	int i, iV;
	string sName;
	ref rC = NetServer_GetClient(wID);
	if (!CheckAttribute(rC, "Coop.Char")) { return; }
	int iChar = sti(rC.Coop.Char);
	if (iChar < 0) { return; }
	ref chr = GetCharacter(iChar);

	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_COOP);
	NMAddByte(iSMsg, CH_NSC_COOP_PROGRESS);
	NMAddWord(iSMsg, sti(chr.rank));
	// s49j: the officer driven by his player has the buffer of the host (10000): his own maximum goes
	float fPMax = LAi_GetCharacterMaxHP(chr);
	if (CheckAttribute(chr, "CoopDrv")) { if (CheckAttribute(chr, "CoopHPMaxHad")) { fPMax = stf(chr.CoopHPMaxHad); } }
	NMAddWord(iSMsg, MakeInt(fPMax));
	for (i=1; i<=14; i++)
	{
		sName = GetSkillNameByIdx(i);
		iV = 1;
		if (CheckAttribute(chr, "Skill." + sName)) { iV = sti(chr.Skill.(sName)); }
		NMAddByte(iSMsg, iV);
	}
	for (i=15; i<=21; i++)
	{
		sName = GetSkillNameByIdx(i);
		iV = 3;
		if (CheckAttribute(chr, "SPECIAL." + sName)) { iV = sti(chr.SPECIAL.(sName)); }
		NMAddByte(iSMsg, iV);
	}
	NetServer_SendMessage(wID, iSMsg, true);
	NMDelete(iSMsg);

	CoopHost_SendItems(wID, chr);		// s50u

	// the perks "a,b,c" in parts of 200 letters (always one message at least: the client writes the list on the last one)
	string sPerks = "";
	aref arPerks;
	if (CheckAttribute(chr, "perks.list"))
	{
		makearef(arPerks, chr.perks.list);
		int iNum = GetAttributesNum(arPerks);
		for (i=0; i<iNum; i++)
		{
			if (sPerks != "") { sPerks = sPerks + ","; }
			sPerks = sPerks + GetAttributeName(GetAttributeN(arPerks, i));
		}
	}
	int iLen = strlen(sPerks);
	int iPos = 0;
	bool bSent = false;
	while (!bSent)
	{
		int iEnd = iPos + 199;
		if (iEnd > iLen - 1) { iEnd = iLen - 1; }
		string sPart = "";
		if (iEnd >= iPos) { sPart = strcut(sPerks, iPos, iEnd); }
		int iLast = 0;
		if (iEnd >= iLen - 1) { iLast = 1; bSent = true; }
		iSMsg = NMCreate();
		NMAddByte(iSMsg, CH_NC_COOP);
		NMAddByte(iSMsg, CH_NSC_COOP_HPERKS);
		NMAddString(iSMsg, sPart, 200);
		NMAddByte(iSMsg, iLast);
		NetServer_SendMessage(wID, iSMsg, true);
		NMDelete(iSMsg);
		iPos = iEnd + 1;
	}
}

// every frame: a change of the location / of the slot goes to the officers at once, the progress every 20 s
void CoopHost_Frame()
{
	int i;
	int iTickSec = iCoopHostTick / 1000;
	iCoopHostTick = iCoopHostTick + iRealDeltaTime;
	bool bProgress = false;
	bool bSec = false;		// s58: once a second the things and the level of the officer go if they changed
	if (iCoopHostTick / 1000 != iTickSec) { bSec = true; }
	if (iCoopHostTick >= 20000) { iCoopHostTick = 0; bProgress = true; }
	for (i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!sti(NSClients[i].Use)) { continue; }
		if (!CheckAttribute(&NSClients[i], "Coop.Char")) { continue; }
		int iChar = sti(NSClients[i].Coop.Char);
		if (iChar < 0) { continue; }
		int iSlot = 1;		// s49m
		string sShip = "";
		if (IsCompanion(&Characters[iChar])) { if (CheckAttribute(&Characters[iChar], "Ship.Name")) { sShip = Characters[iChar].Ship.Name; } }
		string sNow = pchar.location + "|" + CoopHost_Where() + "|" + iSlot + "|" + sShip;
		string sSent = "";
		if (CheckAttribute(&NSClients[i], "Coop.SentLoc")) { sSent = NSClients[i].Coop.SentLoc; }
		if (sNow != sSent) { CoopHost_SendState(i); }
		if (bProgress) { CoopHost_SendProgress(i); }
		else { if (bSec) { CoopHost_SyncOff(i, iChar); } }
	}
	CoopHost_DlgTick();		// s68
	CoopPg_Pump();		// s52: the F2 pages in parts
	CoopMap_Frame();		// s50p: the host on the world map (net\coop\CoopHostSea.c)
	CoopSea_Frame();		// s50: the host at sea (net\coop\CoopHostSea.c); first: its end goes before the start of a location
	CoopLand_Frame();		// s49f: the host on land (net\coop\CoopHostLand.c)
	CoopHost_IfaceNoFreeze();		// s49k
	CoopHost_StaleTick();		// s49l
	CoopHost_SpeedTick();		// s49m
	CoopHost_DeadTick();		// s49m
}

// ------------------------------------------------------------------------------------------------
// Esc menu: "Использовать мультиплеерный скин" (pchar.CoopMPSkin): the host wears the skin of his net profile
// ------------------------------------------------------------------------------------------------
void CoopHost_SkinEvent()
{
	CoopHost_ApplySkin();
}

void CoopHost_ApplySkin()
{
	bool bOn = false;
	if (CheckAttribute(pchar, "CoopMPSkin")) { bOn = sti(pchar.CoopMPSkin); }
	string sSkMush = "";		// s87: the musket is put away for the change and taken again by the new skin
	if (CheckAttribute(pchar, "IsMushketer"))
	{
		if (CheckAttribute(pchar, "IsMushketer.MushketID")) { sSkMush = pchar.IsMushketer.MushketID; }
		SetMainCharacterToMushketer("", false);
		Trace("COOP s87: the musket " + sSkMush + " of the host is put away for the skin change");
	}
	CoopHost_ApplySkin2(bOn);
	if (sSkMush != "")
	{
		if (SetMainCharacterToMushketer(sSkMush, true)) { Trace("COOP s87: the host takes the musket " + sSkMush + " again"); }
	}
	else
	{
		if (IsEntity(pchar))
		{
			if (!LAi_IsFightMode(pchar))
			{
				SendMessage(pchar, "lsl", MSG_CHARACTER_EX_MSG, "GunBelt", 100);
				SendMessage(pchar, "lsl", MSG_CHARACTER_EX_MSG, "GunBelt", 1);
			}
		}
	}
}

void CoopHost_ApplySkin2(bool bOn)
{
	if (bOn)
	{
		object oPr;
		Net_LoadFile(false, &oPr, "Profiles.nsv");
		string sFace = "";
		if (CheckAttribute(&oPr, "LastProfile.FaceImage")) { sFace = oPr.LastProfile.FaceImage; }
		string sModel = NetLand_FaceModel(sFace);
		if (sModel == "") { Log_Info("Кооп: у сетевого профиля нет скина"); return; }
		if (!CheckAttribute(pchar, "CoopOrig.model"))
		{
			pchar.CoopOrig.model = pchar.model;
			pchar.CoopOrig.animation = pchar.model.animation;
			pchar.CoopOrig.height = 1.8;
			if (CheckAttribute(pchar, "model.height")) { pchar.CoopOrig.height = pchar.model.height; }
		}
		pchar.model = sModel;
		pchar.model.animation = NetLand_ModelAnim(sModel);
		pchar.model.height = NetLand_ModelHeight(sModel);
		Trace("COOP s49: the host wears the net skin " + sModel + " (" + pchar.model.animation + ")");
	}
	else
	{
		if (!CheckAttribute(pchar, "CoopOrig.model")) { return; }
		pchar.model = pchar.CoopOrig.model;
		pchar.model.animation = pchar.CoopOrig.animation;
		pchar.model.height = pchar.CoopOrig.height;
		DeleteAttribute(pchar, "CoopOrig");
		Trace("COOP s49: the host wears his own skin " + pchar.model);
	}
	SetNewModelToChar(pchar);
}

// s49c: ADD / UPDATE to the master server with the version of this build (the posted event of the main segment comes here)
void CoopHost_SendMaster(int iSub)
{
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, NC_MASTERSERVER);
	NMAddByte(iSMsg, iSub);
	NMAddByte(iSMsg, CH_NET_VERSION);
	NetServer_SendMasterServerMessage(sMasterServerAddress, iMasterServerPort, iSMsg);
	NMDelete(iSMsg);
}

void CoopHost_UpdateMaster()
{
	if (!bNetServerIsStarted) { return; }
	CoopHost_SendMaster(NSC_MASTERSERVER_UPDATESERVER);
	PostEvent("NetServer_UpdateMasterServerInfo", CH_MS_UPDATETIME);
}

// ------------------------------------------------------------------------------------------------
// s49g: the exit of the game of the host: "the server is closed" goes to every officer directly (three times: no answer is
// waited for), then the server goes as before (NetServer_ExitApplication)
// ------------------------------------------------------------------------------------------------
void CoopHost_ExitApplication()
{
	CoopHost_ByeAll();
	Net_DeleteServer();
}

// s49p: "Выход" of the Esc menu of the host goes to the main menu (interface\game_menu.c ConfirmExitClick posts it): the
// officers are told, the server goes, the game is closed as single player closes it after a death (seadogs.c GameOver: no
// picture for an unknown name), the main menu at once. ClearEvents of GameOver takes the handlers of the coop as well
void CoopHost_ToMenuEvent()
{
	if (sti(InterfaceStates.Launched)) { PostEvent("CoopHost_ToMenuEvent", 100); return; }		// the Esc menu still closes
	Trace("COOP s49p: the host leaves to the main menu");
	CoopHost_ByeAll();
	CoopLand_HostFightOff();		// s50m: the fight controls free, NetDuel off (before the location goes: it needs a character)
	// s49r: the location as the game unloads it (the ship environment, then the ships of the port): GameOver deleted them in
	// any order, the ship of the main menu crashed the game then (ship.cpp 937)
	bool bAtSea = false;
	if (bSeaActive && !bAbordageStarted) { bAtSea = true; }
	if (!bAtSea)
	{
		if (IsEntity(loadedLocation))
		{
			UnloadLocation(loadedLocation);
			Trace("COOP s49r: the location of the host is unloaded");
		}
	}
	Net_DeleteServer();
	if (IsEntity(&Net)) { SendMessage(&Net, "ll", 1026, 0); }		// the engine out of the net mode (p59)
	DeleteAttribute(&CoopHost, "");
	DeleteAttribute(&InterfaceStates, "CoopActive");
	bNetActive = false;
	if (bSeaActive && !bAbordageStarted)
	{
		PauseParticles(true);
		SendMessage(&AIBalls, "l", MSG_MODEL_RELEASE);
	}
	GameOver("coop");
	if (bAtSea) { DeleteSeaEnvironment(); }		// s49r: as GameOverE
	// s49s: not in this frame (the entities of DeleteEntities go at its end: the ship of the main menu met the old ships and
	// crashed the game, ship.cpp 937): a picture as after a death, its end (EVENT_END_VIDEO of GameOver) makes the menu
	StartPictureAsVideo("loading\Start_Loading.tga", 1.0);
	Trace("COOP s49s: the main menu comes after the picture");
}

void CoopHost_ByeAll()
{
	int i, k, iSMsg;
	for (i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!sti(NSClients[i].Use)) { continue; }
		if (!CheckAttribute(&NSClients[i], "dwIP")) { continue; }
		for (k=0; k<3; k++)
		{
			iSMsg = NMCreate();
			NMAddByte(iSMsg, NC_CONNECT);
			NMAddByte(iSMsg, NSC_CONNECT_DISCONNECT);
			NetServer_SendMessageDirect(sti(NSClients[i].dwIP), sti(NSClients[i].wPort), iSMsg);
			NMDelete(iSMsg);
		}
		Trace("COOP s49g: the officer of slot " + i + " is told that the host leaves");
	}
}

// ------------------------------------------------------------------------------------------------
// s49g: the chat of the host. He is no client of his server: the chat lines of the officers come to the server here, the
// lines of the host go to them as the lines of the clientID CH_HOST_ID (their NCClients[31].NickName is his name). The text
// entity of the client chat (NetSay) and the Y window (net\interfaces\ChatString.c) are used as they are
// ------------------------------------------------------------------------------------------------
void CoopHost_ChatStart()
{
	if (!IsEntity(&NCSay))
	{
		CreateEntity(&NCSay, "NetSay");
		LayerAddObject("net_execute", &NCSay, -1);
		LayerAddObject("net_realize", &NCSay, 65535);
	}
	NCSay.StartY = 0.77;		// s78; s79: above the name plate of the dialog window
	CoopHost_ChatSize();
	NetClient_ChatHistoryClear();
	// the key Y of the chat is mapped to the land groups of the game; the sea of the host has its own groups
	MapControlToGroup("Say", "Sailing3Pers");
	MapControlToGroup("Say", "Sailing1Pers");
	MapControlToGroup("Say", "WorldMapControls");		// s53: the chat of the host on the world map
	SetEventHandler("Control Activation", "CoopHost_ChatKey", 0);
	SetEventHandler("CoopHost_SayEvent", "CoopHost_SayEvent", 0);		// net\interfaces\ChatString.c
}

// the size of the chat ("/size N" of net\interfaces\ChatString.c, kept in SAVE\NetSaves\ChatSize.nsv)
void CoopHost_ChatSize()
{
	int iN = 1;
	if (CheckAttribute(&InterfaceStates, "ChatStep")) { iN = sti(InterfaceStates.ChatStep); }
	else
	{
		object oCs;
		Net_LoadFile(false, &oCs, "ChatSize.nsv");
		if (CheckAttribute(&oCs, "Step")) { iN = sti(oCs.Step); }
		else
		{
			iN = 2;		// s49k: no size chosen yet: /size 2 (x1.5)
			if (CheckAttribute(&oCs, "Size")) { iN = sti(oCs.Size) + 1; if (iN == 2) { iN = 1; } }		// s49j: x2 of the old file = step 3
		}
		InterfaceStates.ChatStep = iN;
	}
	if (iN < 1) { iN = 1; }
	if (iN > 5) { iN = 5; }
	// s49j: the steps x1, x1.5, x2, x3, x4 (the old /size 2 is 3 now)
	float fChatK = 1.0;
	if (iN == 2) { fChatK = 1.5; }
	if (iN == 3) { fChatK = 2.0; }
	if (iN == 4) { fChatK = 3.0; }
	if (iN == 5) { fChatK = 4.0; }
	NCSay.FontScale = fChatK;
	int iLines = makeint(11.0 / fChatK);
	if (iLines < 3) { iLines = 3; }
	NCSay.ChatLines = iLines;
}

void CoopHost_ChatKey()
{
	string sCtl = GetEventData();
	if (sCtl != "Say") { return; }
	if (!CoopHost_IsActive()) { return; }
	if (sti(InterfaceStates.Launched)) { return; }
	NCSay.Mode = "Say";
	LaunchNetChatString();
	EngineLayersOffOn(true);		// the game goes on behind the line (the officers play)
}

// a line of an officer: to all the officers (the client server of net\server\OnSay.c does the same) and to the host
void CoopHost_OnSay(int wID, int iMsg)
{
	int iSub = NMGetByte(iMsg);
	string sMsg = NMGetString(iMsg);
	if (wID < 0 || wID >= COOP_MAXCLIENTS) { return; }
	if (CoopHost_ChatCmd(wID, sMsg)) { return; }		// s50w: /additem
	if (CheckAttribute(&NSClients[wID], "Muted")) { if (sti(NSClients[wID].Muted)) { return; } }
	if (iSub != NSC_SAY_CHAT && iSub != NSC_SAY_TEAM) { return; }
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, NC_SAY);
	NMAddByte(iSMsg, NSC_SAY_CHAT);
	NMAddClientID(iSMsg, wID);
	NMAddString(iSMsg, sMsg, 256);
	NetServer_SendMessage(DST_ALL, iSMsg, false);
	NMDelete(iSMsg);
	CoopHost_ChatShow(NSClients[wID].NickName, sMsg);
}

// the line of the host (net\interfaces\ChatString.c puts it into InterfaceStates.CoopSay)
void CoopHost_SayEvent()
{
	if (!CheckAttribute(&InterfaceStates, "CoopSay")) { return; }
	string sMsg = InterfaceStates.CoopSay;
	DeleteAttribute(&InterfaceStates, "CoopSay");
	if (sMsg == "") { return; }
	if (CoopHost_ChatCmd(CH_HOST_ID, sMsg)) { return; }		// s50w: /additem
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, NC_SAY);
	NMAddByte(iSMsg, NSC_SAY_CHAT);
	NMAddClientID(iSMsg, CH_HOST_ID);
	NMAddString(iSMsg, sMsg, 256);
	NetServer_SendMessage(DST_ALL, iSMsg, false);
	NMDelete(iSMsg);
	CoopHost_ChatShow(GetFullName(pchar), sMsg);
}

void CoopHost_ChatShow(string sNick, string sMsg)
{
	PlayStereoSound(NET_SOUND_CHAT);
	NetClient_ChatHistoryAdd(sNick + ": " + sMsg);
	if (!IsEntity(&NCSay)) { return; }
	NCSay.SenderName = sNick;
	NCSay.Time = 30.0;
	NCSay.Color = ARGB(0, 251, 251, 251);
	NCSay.ChatMessage = sMsg;
}

// a line of the game in the chat of the host (and in his log on the screen)
void CoopHost_ChatSys(string sText)
{
	Log_Info(sText);
	NetClient_ChatHistoryAdd(sText);
	if (!IsEntity(&NCSay)) { return; }
	NCSay.Color = 14610157;
	NCSay.Time = 30.0;
	NCSay.GameMessage = sText;
}

// ------------------------------------------------------------------------------------------------
// s49g: Esc menu "Урон от своих" (pchar.CoopFF): the blows between the host and the officers hurt
// ------------------------------------------------------------------------------------------------
bool CoopHost_FF()
{
	if (!CheckAttribute(pchar, "CoopFF")) { return false; }
	if (sti(pchar.CoopFF) != 0) { return true; }
	return false;
}

// s49s: Esc menu "Игроки инициируют бой (Осторожно: Баги)" (pchar.CoopInit): a blow of a player makes an NPC an enemy
bool CoopHost_PlInit()
{
	if (!CheckAttribute(pchar, "CoopInit")) { return false; }
	if (sti(pchar.CoopInit) != 0) { return true; }
	return false;
}

void CoopHost_InitEvent()
{
	if (CoopHost_PlInit()) { CoopHost_ChatSys("Хост: игроки могут первыми нападать на NPC"); }
	else { CoopHost_ChatSys("Хост: игроки не могут первыми нападать на NPC"); }
}

void CoopHost_FFEvent()
{
	if (CoopHost_FF()) { CoopHost_ChatSys("Кооп: урон от своих включён"); }
	else { CoopHost_ChatSys("Кооп: урон от своих выключен"); }
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopLand_IsMember(i)) { continue; }
		CoopHost_SendFF(i);
	}
}

void CoopHost_SendFF(int wID)
{
	int iOn = 0;
	if (CoopHost_FF()) { iOn = 1; }
	if (CoopHost_DlgOn()) { iOn = iOn + 2; }		// s68: the players may talk in the name of the host
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_COOP);
	NMAddByte(iSMsg, CH_NSC_COOP_FF);
	NMAddByte(iSMsg, iOn);
	NetServer_SendMessage(wID, iSMsg, true);
	NMDelete(iSMsg);
}

// ------------------------------------------------------------------------------------------------
// s49k: the menus of F2 (and the other interfaces) froze the world of the host (interface.c procInterfacePrepare:
// EngineLayersOffOn false): the officers stood, the time stopped. The coop host keeps it going on land, like his Esc menu
// ------------------------------------------------------------------------------------------------
bool bCoopIfUnfrozen = false;

void CoopHost_IfaceNoFreeze()
{
	bool bL = false;
	if (CheckAttribute(&InterfaceStates, "Launched")) { bL = sti(InterfaceStates.Launched); }
	if (!bL) { bCoopIfUnfrozen = false; return; }
	if (bCoopIfUnfrozen) { return; }
	if (bSeaActive && !bAbordageStarted) { return; }
	if (IsEntity(&worldMap)) { return; }
	bCoopIfUnfrozen = true;
	EngineLayersOffOn(true);
	Trace("COOP s49k: an interface of the host is open: the world goes on");
}

// ------------------------------------------------------------------------------------------------
// s49l: the host loads a save (the load screen: interface\save_load.c ProcessLoad, or F9) while his server runs: the server
// starts again after the load with the same settings (SAVE\NetSaves\Coop.nsv as the button "Кооп: Офицеры" writes it, with
// the passwords of the server that runs: interface\BaseInterface.c CoopBoot_Check clears them on the disk again), and the
// officers are told to connect again (NSC_CONNECT_RECONNECT: net\coop\CoopClient.c NetClient_CoopRejoin*)
// ------------------------------------------------------------------------------------------------
void CoopHost_ReloadEvent()
{
	int iOwn = GetEventData();		// 1: the window "Кооп: Офицеры" has written its own settings
	CoopHost_Reload(iOwn);
}

void CoopHost_OnControl()
{
	string sCtl = GetEventData();
	if (sCtl == "MainMenuDouble") { CoopHost_DeadMenu(); return; }		// s49n: Esc / F1 of the dead host
	if (sCtl == "MainMenu") { CoopHost_DeadMenu(); return; }
	if (sCtl != "QuickLoad") { return; }
	if (bPlayVideoNow) { return; }
	CoopHost_Reload(0);
}

void CoopHost_Reload(int iOwn)
{
	if (!CheckAttribute(&CoopHost, "Active")) { return; }
	int iNowR = Net_GetTickCount();
	if (CheckAttribute(&CoopHost, "ReloadAt"))
	{
		int iAgoR = iNowR - sti(CoopHost.ReloadAt);
		if (iAgoR >= 0 && iAgoR < 3000) { return; }
	}
	CoopHost.ReloadAt = iNowR;
	if (iOwn == 0)
	{
		object oRl;
		Net_LoadFile(false, &oRl, "Coop.nsv");
		if (!CheckAttribute(&oRl, "ServerName")) { Trace("COOP s49l: no settings of the coop server: no server after the load"); return; }
		oRl.ServerPassword = "";
		oRl.AdminPassword = "";
		if (CheckAttribute(&NetServer, "ServerPassword")) { oRl.ServerPassword = NetServer.ServerPassword; }
		if (CheckAttribute(&NetServer, "AdminPassword")) { oRl.AdminPassword = NetServer.AdminPassword; }
		oRl.Pending = 1;
		oRl.Tick = iNowR;
		Net_SaveFile(false, &oRl, "Coop.nsv");
	}
	CoopHost_TellRejoin();
	Trace("COOP s49l: the host loads a save: the server starts again after the load, the officers connect again");
}

void CoopHost_TellRejoin()
{
	int i, k, iSMsg;
	for (i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!sti(NSClients[i].Use)) { continue; }
		if (!CheckAttribute(&NSClients[i], "dwIP")) { continue; }
		CoopHost_SendProgress(i);		// the coop profile of the player is up to date
		for (k=0; k<3; k++)
		{
			iSMsg = NMCreate();
			NMAddByte(iSMsg, NC_CONNECT);
			NMAddByte(iSMsg, NSC_CONNECT_RECONNECT);
			NetServer_SendMessageDirect(sti(NSClients[i].dwIP), sti(NSClients[i].wPort), iSMsg);
			NMDelete(iSMsg);
		}
		Trace("COOP s49l: the officer of slot " + i + " is told to connect again after the load");
	}
}

// ------------------------------------------------------------------------------------------------
// s49l: an officer of a player who is not connected (a save made in a coop game keeps him in a slot of the boarders) does not
// follow the host: he leaves the slot and the location and waits as a passenger. The officers of the players are no officers
// of the hire either (the leadership of the host: characterUtilite.c GetOfficerPassengerQuantity counts the "removable" ones)
// ------------------------------------------------------------------------------------------------
void CoopHost_StaleTick()
{
	int iNowS = Net_GetTickCount();
	int iAgoS = iNowS - iCoopStaleAt;
	if (iAgoS >= 0 && iAgoS < 1000) { return; }
	iCoopStaleAt = iNowS;
	CoopHost_StaleOfficers();
}

void CoopHost_StaleOfficers()
{
	int i, w, iC;
	bool bOn;
	for (i=1; i<4; i++)
	{
		iC = GetOfficersIndex(pchar, i);
		if (iC < 0) { continue; }
		if (!CheckAttribute(&Characters[iC], "CoopNick")) { continue; }
		bOn = false;
		for (w=0; w<COOP_MAXCLIENTS; w++)
		{
			if (!sti(NSClients[w].Use)) { continue; }
			if (!CheckAttribute(&NSClients[w], "Coop.Char")) { continue; }
			if (sti(NSClients[w].Coop.Char) == iC) { bOn = true; break; }
		}
		if (bOn)
		{
			// s49m: the slots are for the boarders of the host (a save of s49l keeps the officer of a player there)
			CoopHost_SlotFree(i);
			Trace("COOP s49m: the officer " + Characters[iC].id + " leaves the slot " + i + ": the slots are for the boarders");
			continue;
		}
		CoopLand_StaleRelease(&Characters[iC]);
		SetOfficersIndex(pchar, i, -1);
		Trace("COOP s49l: the officer " + Characters[iC].id + " of a player who is not here leaves the slot " + i);
	}
	int iQ = GetPassengersQuantity(pchar);
	for (i=0; i<iQ; i++)
	{
		iC = GetPassenger(pchar, i);
		if (iC < 0) { continue; }
		if (!CheckAttribute(&Characters[iC], "CoopNick")) { continue; }
		if (GetRemovable(&Characters[iC])) { SetCharacterRemovable(&Characters[iC], false); }
		// s49t: the officer is a passenger (no slot since s49m): the one of a player who is not here leaves the location
		if (CoopHost_OffOnline(iC)) { continue; }
		if (!CoopLand_StaleNeeded(&Characters[iC])) { continue; }
		CoopLand_StaleRelease(&Characters[iC]);
		Trace("COOP s49t: the officer " + Characters[iC].id + " of a player who is not here leaves the location");
	}
}

// s49t: the character is the officer of a connected player
bool CoopHost_OffOnline(int iC)
{
	for (int w=0; w<COOP_MAXCLIENTS; w++)
	{
		if (!sti(NSClients[w].Use)) { continue; }
		if (!CheckAttribute(&NSClients[w], "Coop.Char")) { continue; }
		if (sti(NSClients[w].Coop.Char) == iC) { return true; }
	}
	return false;
}


// ------------------------------------------------------------------------------------------------
// s49m
// ------------------------------------------------------------------------------------------------
// a slot of the boarders is free again; the officer keeps his type (SetOfficersIndex makes a citizen of him: the officer
// driven by his player would stop)
void CoopHost_SlotFree(int iSlot)
{
	string sA = "id" + iSlot;
	pchar.Fellows.Passengers.Officers.(sA) = -1;
	Event("EvntChangeOfficers", "");
}

// the speed of the game of the host (+ / - / R: TimeScaleCounter of seadogs.c) is the one of all players (NET_LANDADM_SPEED of
// the land duel: the client sets it at once); again every 3 s (a client that loads a location again takes x1)
void CoopHost_SpeedTick()
{
	int iV = TimeScaleCounter + 4;
	if (CheckAttribute(pchar, "pause")) { iV = 4; }
	if (iV < 1) { iV = 4; }
	if (iV > 250) { iV = 250; }
	int iNow = Net_GetTickCount();
	bool bAgain = false;
	if (iNow - iCoopSpeedAt >= 3000 || iNow < iCoopSpeedAt) { bAgain = true; iCoopSpeedAt = iNow; }
	int iSent;
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopLand_IsMember(i)) { continue; }
		iSent = -1;
		if (CheckAttribute(&NSClients[i], "Coop.SpeedV")) { iSent = sti(NSClients[i].Coop.SpeedV); }
		if (iSent != iV)
		{
			NSClients[i].Coop.SpeedV = iV;
			CoopLand_SendAdmV(i, CH_LANDADM_SPEED, iV, true);
			Trace("COOP s49m: the speed of the game x" + (makefloat(iV) / 4.0) + " to " + NSClients[i].NickName);
			continue;
		}
		if (bAgain) { CoopLand_SendAdmV(i, CH_LANDADM_SPEED, iV, false); }
	}
}

// the death of the host: no death screen (it ends the game of the save); he loads a save (the server starts again, s49l)
void CoopHost_GameOver()
{
	string sGo = GetEventData();
	Trace("COOP s49m: the game over of the host (" + sGo + "): no death screen in a coop game");
	if (!LAi_IsDead(pchar)) { Trace("COOP s50d: the host is up again already"); return; }		// s50d: a friend got him up
	CoopHost_Died();
}

void CoopHost_GameOverSea()
{
	Trace("COOP s49m: the game over of the host at the sea: no death screen in a coop game");
	CoopHost_Died();
}

void CoopHost_Died()
{
	if (CheckAttribute(&CoopHost, "Dead")) { return; }
	CoopHost.Dead = 1;
	iCoopDeadMsgAt = Net_GetTickCount();
	InterfaceStates.Launched = false;		// s50g: the death of the hero set it (LAi_CheckKillCharacter): Esc waited for no window
	CoopHost_DeadKeys();		// s49n
	Log_Info(CoopHost_DeadText());		// s50l
	if (CoopLand_IsOn()) { CoopHost_ChatSys("Кооп: хост погиб. Поднимите его лечебным зельем: подойдите к телу"); }
	else { CoopHost_ChatSys("Кооп: хост погиб и загрузит сохранение"); }
}

void CoopHost_DeadTick()
{
	if (!CheckAttribute(&CoopHost, "Dead")) { return; }
	int iNow = Net_GetTickCount();
	if (iNow - iCoopDeadMsgAt < 10000 && iNow >= iCoopDeadMsgAt) { return; }
	iCoopDeadMsgAt = iNow;
	CoopHost_DeadKeys();		// s49n
	Log_Info(CoopHost_DeadText());		// s50l
}

// ------------------------------------------------------------------------------------------------
// s49n: the dead host: only F9 worked (the group of the controls of the dead hero has no Esc). Esc goes into the group he has
// now, Esc / F1 open the menu of the game here (Load, Exit)
// ------------------------------------------------------------------------------------------------
void CoopHost_DeadKeys()
{
	if (curKeyGroupName != "") { MapControlToGroup("MainMenuDouble", curKeyGroupName); }
	Trace("COOP s49n: the host is dead, the group of the controls <" + curKeyGroupName + ">");
}

void CoopHost_DeadMenu()
{
	if (!CheckAttribute(&CoopHost, "Dead")) { return; }
	if (bPlayVideoNow) { return; }
	if (sti(InterfaceStates.Launched)) { return; }
	Trace("COOP s49n: the menu of the dead host");
	LaunchGameMenuScreen();
}

// the commands of the players (server\OnCommand.c NetServer_OnCommand): the admin commands are the ones of the coop
// (CoopAdm_OnCmd of CoopHostLand.c): the main segment knows ships and land duels only
void CoopHost_OnCommand(int wID, int iMsg)
{
	int iSub = NMGetByte(iMsg);
	if (iSub == NSC_COMMAND_ADMIN_LOGIN) { NetServer_OnAdminLogin(wID, iMsg); return; }
	if (iSub == NSC_COMMAND_ADMIN_CMD) { CoopAdm_OnCmd(wID, iMsg); return; }
	if (iSub == NSC_COMMAND_ADMIN_BOTADD) { CoopBot_OnAdd(wID, iMsg); return; }		// s64: "Бот+" of a player admin
	if (iSub == NSC_COMMAND_STARTGAME) { NetServer_OnCommandStartGame(wID); return; }
	Trace("COOP s49n: the command " + iSub + " of " + wID + " has no meaning in a coop game");
}
// s50l: the dead host on land can be got up by a player with a healing potion (s50d); at sea only the load is left
string CoopHost_DeadText()
{
	if (CoopLand_IsOn()) { return "Вы погибли. Игрок может поднять вас лечебным зельем. Или откройте меню (Esc) и загрузите сохранение (F9 - быстрая загрузка)."; }
	return "Вы погибли. Откройте меню (Esc) и загрузите сохранение (или F9 - быстрая загрузка).";
}

// ------------------------------------------------------------------------------------------------
// s50u (stage 4): the things of the officer in the coop profile of his player
// ------------------------------------------------------------------------------------------------
// the base id of an item (a generated blade is a copy of its base in the save: another save has other copies)
string CoopHost_ItemBase(string sId)
{
	int k = FindItem(sId);
	if (k < 0) { return sId; }
	if (CheckAttribute(&Items[k], "DefItemID")) { return Items[k].DefItemID; }
	return sId;
}

string CoopHost_ItemsStr(ref chr)
{
	int i, n, q;
	aref arI;
	aref arA;
	string sId;
	string sR = "";
	if (CheckAttribute(chr, "items"))
	{
		makearef(arI, chr.items);
		n = GetAttributesNum(arI);
		for (i=0; i<n; i++)
		{
			arA = GetAttributeN(arI, i);
			sId = GetAttributeName(arA);
			q = sti(GetAttributeValue(arA));
			if (q <= 0) { continue; }
			if (FindItem(sId) < 0) { continue; }
			if (sR != "") { sR = sR + ","; }
			sR = sR + CoopHost_ItemBase(sId) + "=" + q;
		}
	}
	int iMoney = 0;
	if (CheckAttribute(chr, "money")) { iMoney = sti(chr.money); }
	if (sR != "") { sR = sR + ","; }
	sR = sR + "$=" + iMoney;
	return sR;
}

string CoopHost_EquipStr(ref chr)
{
	int i, n;
	aref arI;
	aref arA;
	string sSlot, sId;
	string sR = "";
	if (!CheckAttribute(chr, "equip")) { return sR; }
	makearef(arI, chr.equip);
	n = GetAttributesNum(arI);
	for (i=0; i<n; i++)
	{
		arA = GetAttributeN(arI, i);
		sSlot = GetAttributeName(arA);
		sId = GetAttributeValue(arA);
		if (sId == "") { continue; }
		if (sSlot == "blade") { sId = CoopHost_WSwBlade(chr, sId); }		// s87
		if (FindItem(sId) < 0) { continue; }
		if (sR != "") { sR = sR + ","; }
		sR = sR + sSlot + "=" + CoopHost_ItemBase(sId);
	}
	string sBelt = CoopHost_WSwGun(chr);
	if (sBelt != "")
	{
		if (sR != "") { sR = sR + ","; }
		sR = sR + "gunbelt=" + CoopHost_ItemBase(sBelt);
	}
	string sBackM = CoopHost_WSwBack(chr);		// s88
	if (sBackM != "")
	{
		if (sR != "") { sR = sR + ","; }
		sR = sR + "gunback=" + CoopHost_ItemBase(sBackM);
	}
	return sR;
}

// s88: the musket on the back (mod weapswitch, the second set): shown as worn in the F2 window of the player
string CoopHost_WSwBack(ref chr)
{
	if (!CheckAttribute(&InterfaceStates, "ModWSw")) { return ""; }
	string sG = "";
	if (CheckAttribute(chr, "equip.gun")) { sG = chr.equip.gun; }
	if (CoopLand_IsMush(sG)) { return ""; }
	if (GetCharacterItem(chr, "mushket2x2") > 0) { return "mushket2x2"; }
	if (GetCharacterItem(chr, "mushket") > 0) { return "mushket"; }
	return "";
}

// s87: an officer with the musket (weapswitch sets 2 / 3): the blade he will take without it ("unarmed" in the hand meanwhile)
string CoopHost_WSwBlade(ref chr, string sId)
{
	if (sId != "unarmed") { return sId; }
	string sG = "";
	if (CheckAttribute(chr, "equip.gun")) { sG = chr.equip.gun; }
	if (!CoopLand_IsMush(sG)) { return sId; }
	if (!CheckAttribute(chr, "CoopWSw.blade")) { return sId; }
	string sB = chr.CoopWSw.blade;
	if (sB == "") { return sId; }
	if (!CheckCharacterItem(chr, sB)) { return sId; }
	return sB;
}

// s87: the pistol on the belt next to the musket ("" = none)
string CoopHost_WSwGun(ref chr)
{
	string sG = "";
	if (CheckAttribute(chr, "equip.gun")) { sG = chr.equip.gun; }
	if (!CoopLand_IsMush(sG)) { return ""; }
	if (!CheckAttribute(chr, "CoopWSw.gun")) { return ""; }
	string sP = chr.CoopWSw.gun;
	if (sP == "" || CoopLand_IsMush(sP)) { return ""; }
	if (!CheckCharacterItem(chr, sP)) { return ""; }
	return sP;
}

// s87: the musket is off: the pistol of the belt is in the hand again
void CoopHost_WSwBelt(ref chr)
{
	if (!CheckAttribute(chr, "CoopWSw.gun")) { return; }
	string sP = chr.CoopWSw.gun;
	if (sP == "" || CoopLand_IsMush(sP)) { return; }
	if (!CheckCharacterItem(chr, sP)) { return; }
	EquipCharacterByItem(chr, sP);
}

// a list "a=b,c=d" into the attributes of an object
void CoopHost_ParseList(string sL, aref arTo)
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

// an officer new in this save: the things of the profile instead of the kit of a new game
void CoopHost_ApplyItems(ref chr, aref arJ)
{
	if (!CheckAttribute(arJ, "It0")) { return; }
	string sIt = arJ.It0;
	if (sIt == "") { return; }
	object oIt;
	object oEq;
	object oGiven;
	aref arIt;
	aref arEq;
	aref arA;
	makearef(arIt, oIt);
	makearef(arEq, oEq);
	CoopHost_ParseList(sIt, arIt);
	if (CheckAttribute(arJ, "It1")) { CoopHost_ParseList(arJ.It1, arEq); }
	DeleteAttribute(chr, "items");
	chr.items = "";
	DeleteAttribute(chr, "equip");
	chr.equip = "";
	int i, q;
	string sK, sR;
	int n = GetAttributesNum(arIt);
	int iGot = 0;
	for (i=0; i<n; i++)
	{
		arA = GetAttributeN(arIt, i);
		sK = GetAttributeName(arA);
		q = sti(GetAttributeValue(arA));
		if (sK == "$") { chr.money = q; continue; }
		if (q <= 0) { continue; }
		sR = GetGeneratedItem(sK);
		if (FindItem(sR) < 0) { Trace("COOP s50u: no item " + sK + " in this save"); continue; }
		TakeNItems(chr, sR, q);
		oGiven.(sK) = sR;
		iGot++;
	}
	n = GetAttributesNum(arEq);
	int iEq = 0;
	for (i=0; i<n; i++)
	{
		arA = GetAttributeN(arEq, i);
		if (GetAttributeName(arA) == "gunbelt")		// s88: the pistol of the belt next to the musket: kept for the set without it
		{
			sK = GetAttributeValue(arA);
			if (CheckAttribute(&oGiven, sK)) { chr.CoopWSw.gun = oGiven.(sK); }
			continue;
		}
		if (GetAttributeName(arA) == "gunback") { continue; }		// s88: the musket on the back
		sK = GetAttributeValue(arA);
		if (!CheckAttribute(&oGiven, sK)) { continue; }
		sR = oGiven.(sK);
		if (!CheckAttribute(chr, "items." + sR)) { continue; }
		EquipCharacterbyItem(chr, sR);
		iEq++;
	}
	Trace("COOP s50u: officer " + chr.id + " has the things of his profile: " + iGot + " items, " + iEq + " worn, money " + chr.money);
}

// the things to the profile of the player when they change (parts of 200 letters, the last one writes them)
void CoopHost_SendItems(int wID, ref chr)
{
	ref rC = NetServer_GetClient(wID);
	string sL0 = CoopHost_ItemsStr(chr);
	string sL1 = CoopHost_EquipStr(chr);
	string sW0 = "";
	string sW1 = "";
	if (CheckAttribute(rC, "Coop.ItSent0")) { sW0 = rC.Coop.ItSent0; }
	if (CheckAttribute(rC, "Coop.ItSent1")) { sW1 = rC.Coop.ItSent1; }
	if (sL0 == sW0 && sL1 == sW1) { return; }
	rC.Coop.ItSent0 = sL0;
	rC.Coop.ItSent1 = sL1;
	CoopHost_SendItemList(wID, 0, sL0);
	CoopHost_SendItemList(wID, 1, sL1);
}

void CoopHost_SendItemList(int wID, int iKind, string sL)
{
	int iLen = strlen(sL);
	int iPos = 0;
	bool bSent = false;
	while (!bSent)
	{
		int iEnd = iPos + 199;
		if (iEnd > iLen - 1) { iEnd = iLen - 1; }
		string sPart = "";
		if (iEnd >= iPos) { sPart = strcut(sL, iPos, iEnd); }
		int iLast = 0;
		if (iEnd >= iLen - 1) { iLast = 1; bSent = true; }
		int iSMsg = NMCreate();
		NMAddByte(iSMsg, CH_NC_COOP);
		NMAddByte(iSMsg, CH_NSC_COOP_HITEMS);
		NMAddByte(iSMsg, iKind);
		NMAddString(iSMsg, sPart, 200);
		NMAddByte(iSMsg, iLast);
		NetServer_SendMessage(wID, iSMsg, true);
		NMDelete(iSMsg);
		iPos = iEnd + 1;
	}
}

// ------------------------------------------------------------------------------------------------
// s50w: "/additem <item> [<count>]" (the id of ITEMS\initItems.c, "money" = the money) of the host or of an admin player:
// to his own inventory, the host: pchar, a player: his officer (then to his coop profile). true = a command, no chat line
// ------------------------------------------------------------------------------------------------
void CoopHost_CmdAnswer(int wID, string sText)
{
	if (wID == CH_HOST_ID) { Log_Info(sText); return; }
	NetServer_SayTo(wID, sText);
}

bool CoopHost_ChatCmd(int wID, string sMsg)
{
	if (sMsg == "/host" || sMsg == "/хост") { return CoopSolo_Cmd(wID); }		// s70
	if (findSubStr(sMsg, "/addexp", 0) == 0) { return CoopHost_CmdAddExp(wID, sMsg); }		// s51
	if (findSubStr(sMsg, "/rain", 0) == 0) { return CoopHost_CmdRain(wID, sMsg); }		// s52
	if (findSubStr(sMsg, "/additem", 0) != 0) { return false; }
	int iLen = strlen(sMsg);
	if (iLen > 8) { if (strcut(sMsg, 8, 8) != " ") { return false; } }
	bool bHostCmd = (wID == CH_HOST_ID);
	if (!bHostCmd)
	{
		if (!NetServer_IsAdmin(wID)) { CoopHost_CmdAnswer(wID, "/additem - только для админа"); return true; }
	}
	string sId = "";
	string sNum = "";
	int iTok = 0;
	bool bIn = false;
	int i;
	for (i=8; i<iLen; i++)
	{
		string sC = strcut(sMsg, i, i);
		if (sC == " ")
		{
			if (bIn) { iTok++; bIn = false; }
			continue;
		}
		bIn = true;
		if (iTok == 0) { sId = sId + sC; }
		if (iTok == 1) { sNum = sNum + sC; }
	}
	if (sId == "") { CoopHost_CmdAnswer(wID, "Формат: /additem <предмет> <кол-во>, например /additem potion1 5 или /additem money 1000"); return true; }
	int q = 1;
	if (sNum != "")
	{
		if (strlen(sNum) > 8) { CoopHost_CmdAnswer(wID, "/additem: слишком большое количество"); return true; }
		q = 0;
		for (i=0; i<strlen(sNum); i++)
		{
			int iDig = findSubStr("0123456789", strcut(sNum, i, i), 0);
			if (iDig < 0) { CoopHost_CmdAnswer(wID, "/additem: количество - число (" + sNum + ")"); return true; }
			q = q * 10 + iDig;
		}
	}
	if (q < 1) { CoopHost_CmdAnswer(wID, "/additem: количество от 1"); return true; }
	ref chr;
	string sWho = "";
	if (bHostCmd)
	{
		chr = GetMainCharacter();
		sWho = GetFullName(chr);
	}
	else
	{
		int iOff = CoopLand_OffChr(wID);
		if (iOff < 0) { CoopHost_CmdAnswer(wID, "/additem: у вас ещё нет офицера у хоста"); return true; }
		chr = GetCharacter(iOff);
		sWho = NSClients[wID].NickName;
	}
	string sGot = "";
	if (sId == "money" || sId == "gold")
	{
		int iMon = 0;
		if (CheckAttribute(chr, "money")) { iMon = sti(chr.money); }
		chr.money = iMon + q;
		sGot = "деньги " + q + " (теперь " + chr.money + ")";
	}
	else
	{
		if (q > 9999) { q = 9999; }
		string sR = sId;
		if (FindItem(sR) < 0) { CoopHost_CmdAnswer(wID, "/additem: нет предмета " + sId + " (id из ITEMS\initItems.c, например blade1, pistol1, potion1, cirass1)"); return true; }
		sR = GetGeneratedItem(sId);
		if (FindItem(sR) < 0) { sR = sId; }
		TakeNItems(chr, sR, q);
		sGot = sR + " x" + q + " (теперь " + GetCharacterItem(chr, sR) + ")";
	}
	CoopHost_CmdAnswer(wID, "Добавлено в инвентарь: " + sGot);
	if (!bHostCmd)
	{
		Log_Info("Кооп: админ " + sWho + " добавил себе " + sGot);
		CoopHost_SendItems(wID, chr);		// to his coop profile
	}
	Trace("COOP s50w: /additem of " + sWho + " (" + wID + "): " + sGot);
	return true;
}

// ------------------------------------------------------------------------------------------------
// s51: "/addexp <skill> <exp>" of the host or of an admin player: the experience of a skill (its id as in the game, its number
// 1..14 or "all") as the game gives it (AddCharacterExpToSkill): the skill grows, the points of the perks come with it
// ------------------------------------------------------------------------------------------------
bool CoopHost_CmdAddExp(int wID, string sMsg)
{
	int iLen = strlen(sMsg);
	if (iLen > 7) { if (strcut(sMsg, 7, 7) != " ") { return false; } }
	bool bHostCmd = (wID == CH_HOST_ID);
	if (!bHostCmd)
	{
		if (!NetServer_IsAdmin(wID)) { CoopHost_CmdAnswer(wID, "/addexp - только для админа"); return true; }
	}
	string sHelp = "Формат: /addexp <навык> <опыт>, навык: Leadership, FencingLight, Fencing, FencingHeavy, Pistol, Fortune, Sneak, Commerce, Accuracy, Cannons, Sailing, Repair, Grappling, Defence, номер 1-14 или all";
	string sSk = "";
	string sNum = "";
	int iTok = 0;
	bool bIn = false;
	int i;
	for (i=7; i<iLen; i++)
	{
		string sC = strcut(sMsg, i, i);
		if (sC == " ")
		{
			if (bIn) { iTok++; bIn = false; }
			continue;
		}
		bIn = true;
		if (iTok == 0) { sSk = sSk + sC; }
		if (iTok == 1) { sNum = sNum + sC; }
	}
	if (sSk == "" || sNum == "") { CoopHost_CmdAnswer(wID, sHelp); return true; }
	if (strlen(sNum) > 7) { CoopHost_CmdAnswer(wID, "/addexp: слишком много опыта"); return true; }
	int q = 0;
	for (i=0; i<strlen(sNum); i++)
	{
		int iDig = findSubStr("0123456789", strcut(sNum, i, i), 0);
		if (iDig < 0) { CoopHost_CmdAnswer(wID, "/addexp: опыт - число (" + sNum + ")"); return true; }
		q = q * 10 + iDig;
	}
	if (q < 1) { CoopHost_CmdAnswer(wID, "/addexp: опыт от 1"); return true; }
	int iFrom = 0;
	int iTo = -1;
	if (sSk == "all" || sSk == "All" || sSk == "ALL") { iFrom = 1; iTo = 14; }
	for (i=1; i<=14; i++)
	{
		if (iTo >= 0) { break; }
		string sN = GetSkillNameByIdx(i);
		string sI = "" + i;
		if (sSk == sN) { iFrom = i; iTo = i; }
		if (sSk == sI) { iFrom = i; iTo = i; }
	}
	if (iTo < 0) { CoopHost_CmdAnswer(wID, "/addexp: нет навыка " + sSk + ". " + sHelp); return true; }
	ref chr;
	string sWho = "";
	if (bHostCmd)
	{
		chr = GetMainCharacter();
		sWho = GetFullName(chr);
	}
	else
	{
		int iOff = CoopLand_OffChr(wID);
		if (iOff < 0) { CoopHost_CmdAnswer(wID, "/addexp: у вас нет ещё офицера у хоста"); return true; }
		chr = GetCharacter(iOff);
		sWho = NSClients[wID].NickName;
	}
	int iRank0 = sti(chr.rank);
	string sGot = "";
	for (i=iFrom; i<=iTo; i++)
	{
		string sName = GetSkillNameByIdx(i);
		int iV0 = 1;
		if (CheckAttribute(chr, "Skill." + sName)) { iV0 = sti(chr.Skill.(sName)); }
		else { chr.Skill.(sName) = 1; }
		AddCharacterExpToSkill(chr, sName, makefloat(q));
		int iV1 = sti(chr.Skill.(sName));
		if (iTo == iFrom) { sGot = XI_ConvertString(sName) + " " + iV0 + " -> " + iV1; }
		else { if (iV1 != iV0) { sGot = sGot + XI_ConvertString(sName) + " " + iV0 + "->" + iV1 + " "; } }
	}
	if (sGot == "") { sGot = "навыки не выросли"; }
	int iSelf = 0;
	int iShip = 0;
	if (CheckAttribute(chr, "perks.FreePoints_self")) { iSelf = sti(chr.perks.FreePoints_self); }
	if (CheckAttribute(chr, "perks.FreePoints_ship")) { iShip = sti(chr.perks.FreePoints_ship); }
	string sRank = "ранг " + sti(chr.rank);
	if (sti(chr.rank) != iRank0) { sRank = "ранг " + iRank0 + " -> " + sti(chr.rank); }
	CoopHost_CmdAnswer(wID, "Опыт +" + q + ": " + sGot + "; " + sRank + ", очки умений " + iSelf + " личных / " + iShip + " корабельных");
	if (!bHostCmd)
	{
		Log_Info("Кооп: игрок " + sWho + " добавил себе опыт " + q + " (" + sSk + ")");
		CoopHost_SendProgress(wID);		// to his coop profile
	}
	Trace("COOP s51: /addexp of " + sWho + " (" + wID + "): " + sSk + " +" + q + ": " + sGot + ", " + sRank);
	return true;
}

// ------------------------------------------------------------------------------------------------
// s50z: the items window of a player (net\interfaces\CoopItems.c): 1 wear, 2 take off, 3 give to the host. The id is the base
// one of his profile (CoopHost_ItemBase); done on his officer by the rules of single player, then the list goes back
// ------------------------------------------------------------------------------------------------
string CoopHost_ItemName(string sId)
{
	int k = FindItem(sId);
	if (k < 0) { return sId; }
	if (!CheckAttribute(&Items[k], "name")) { return sId; }
	int iL = LanguageOpenFile("ItemsDescribe.txt");
	string sN = LanguageConvertString(iL, Items[k].name);
	LanguageCloseFile(iL);
	if (sN == "") { sN = sId; }
	return sN;
}

// the item of the officer with this base id (bFree: one that is not worn first)
string CoopHost_OwnItem(ref chr, string sBase, bool bFree)
{
	if (!CheckAttribute(chr, "items")) { return ""; }
	aref arI;
	aref arA;
	makearef(arI, chr.items);
	int n = GetAttributesNum(arI);
	string sWorn = "";
	for (int i=0; i<n; i++)
	{
		arA = GetAttributeN(arI, i);
		string sId = GetAttributeName(arA);
		if (sti(GetAttributeValue(arA)) <= 0) { continue; }
		if (CoopHost_ItemBase(sId) != sBase) { continue; }
		if (!bFree) { return sId; }
		if (!IsEquipCharacterByItem(chr, sId)) { return sId; }
		sWorn = sId;
	}
	return sWorn;
}

bool CoopHost_CanWear(int wID, ref chr, string sR, string sGrp)
{
	int k = FindItem(sR);
	if (k < 0) { return false; }
	if (sGrp == CIRASS_ITEM_TYPE)
	{
		bool bCloth = false;
		if (CheckAttribute(&Items[k], "Clothes")) { if (sti(Items[k].Clothes)) { bCloth = true; } }
		if (!bCloth)
		{
			if (!IsCharacterPerkOn(chr, "Ciras")) { CoopHost_CmdAnswer(wID, "Кирасу офицер наденет только со способностью ношения кирас"); return false; }
		}
	}
	if (sGrp == GUN_ITEM_TYPE)
	{
		if (CoopLand_IsMush(sR)) { return true; }
		int iQ = 1;
		if (CheckAttribute(&Items[k], "chargeQ")) { iQ = sti(Items[k].chargeQ); }
		if (iQ >= 2)
		{
			if (!IsCharacterPerkOn(chr, "Gunman")) { CoopHost_CmdAnswer(wID, "Этот пистолет офицер возьмёт только со способностью «Стрелок»"); return false; }
		}
		if (iQ >= 4)
		{
			if (!IsCharacterPerkOn(chr, "GunProfessional")) { CoopHost_CmdAnswer(wID, "Этот пистолет офицер возьмёт только со способностью «Меткий стрелок»"); return false; }
		}
	}
	return true;
}

void CoopHost_OnItemAct(int wID, int iAct, string sBase, int iQ)
{
	if (iAct == 5) { CoopPg_Request(wID, iQ, sBase); return; }		// s52: a page of F2 (iQ the page, sBase its town)
	if (iAct == 6) { CoopPg_BuyPerk(wID, sBase); return; }		// s52: a perk
	if (iAct == 7) { CoopEsc_OffMine(wID); return; }		// s55: a mine from the ship of his F2 page
	if (iAct == 8) { CoopEsc_OffBrander(wID); return; }		// s55: the brander of his own ship
	if (iAct == 9)		// s89: the charges of his gun (net\Land.c NetLand_CoopChargeTick), no answer
	{
		int iOffC = CoopLand_OffChr(wID);
		if (iOffC >= 0) { CoopLand_OffChargeSet(GetCharacter(iOffC), iQ); }
		return;
	}
	int iOff = CoopLand_OffChr(wID);
	if (iOff < 0) { CoopHost_CmdAnswer(wID, "У хоста ещё нет вашего офицера"); return; }
	ref chr = GetCharacter(iOff);
	ref rC = NetServer_GetClient(wID);
	string sNick = NSClients[wID].NickName;
	int kB = FindItem(sBase);
	string sGrp = "";
	if (kB >= 0) { if (CheckAttribute(&Items[kB], "groupID")) { sGrp = Items[kB].groupID; } }
	string sR = "";
	string sGun = "";
	if (CheckAttribute(chr, "equip.gun")) { sGun = chr.equip.gun; }
	bool bDone = false;
	if (iAct == 1)
	{
		sR = CoopHost_OwnItem(chr, sBase, false);
		if (sR == "") { CoopHost_CmdAnswer(wID, "У офицера нет предмета " + sBase); }
		else
		{
			if (sGrp == BLADE_ITEM_TYPE || sGrp == GUN_ITEM_TYPE || sGrp == SPYGLASS_ITEM_TYPE || sGrp == CIRASS_ITEM_TYPE)
			{
				if (CoopHost_CanWear(wID, chr, sR, sGrp))
				{
					bool bWasMush = CoopLand_IsMush(sGun);
					if (bWasMush && sGrp == BLADE_ITEM_TYPE)
					{
						// s87: the blade waits on the belt while the musket is in the hands (single player keeps it too)
						chr.CoopWSw.blade = sR;
						bDone = true;
						CoopHost_CmdAnswer(wID, "Клинок готов: он будет в руках без мушкета (клавиша 2)");
					}
					else
					{
						if (CoopLand_IsMush(sR))
						{
							// s87: the pistol and the blade of the officer are kept for the set without the musket
							if (sGun != "" && !bWasMush) { chr.CoopWSw.gun = sGun; }
							if (CheckAttribute(chr, "equip.blade")) { if (chr.equip.blade != "" && chr.equip.blade != "unarmed") { chr.CoopWSw.blade = chr.equip.blade; } }
							CoopLand_GiveEq(chr, sR);
						}
						else
						{
							if (bWasMush && sGrp == GUN_ITEM_TYPE) { chr.equip.gun = sR; }		// the musket rule of single player
							else { EquipCharacterByItem(chr, sR); }
						}
						if (IsEquipCharacterByItem(chr, sR)) { bDone = true; }
						else { CoopHost_CmdAnswer(wID, "Офицер не может надеть: " + CoopHost_ItemName(sR)); }
					}
				}
			}
			else { CoopHost_CmdAnswer(wID, "Это не надевается: " + CoopHost_ItemName(sR)); }
		}
	}
	if (iAct == 2)
	{
		bool bBeltOff = false;		// s87: the pistol on the belt next to the musket is forgotten, the musket stays
		if (sGrp == GUN_ITEM_TYPE && CoopLand_IsMush(sGun) && !CoopLand_IsMush(sBase))
		{
			DeleteAttribute(chr, "CoopWSw.gun");
			bBeltOff = true;
			bDone = true;
		}
		if (sGrp == BLADE_ITEM_TYPE) { CoopHost_CmdAnswer(wID, "Клинок не снимается, только меняется на другой"); }
		else
		{
			if (sGrp != "" && !bBeltOff)
			{
				sR = GetCharacterEquipByGroup(chr, sGrp);
				if (sR != "")
				{
					RemoveCharacterEquip(chr, sGrp);
					bDone = true;
					if (CoopLand_IsMush(sR)) { CoopHost_WSwBelt(chr); }		// s87: the pistol of the belt in the hand again
				}
			}
		}
	}
	if (iAct == 3)
	{
		sR = CoopHost_OwnItem(chr, sBase, true);
		if (sR == "") { CoopHost_CmdAnswer(wID, "У офицера нет предмета " + sBase); }
		else
		{
			int iHas = GetCharacterItem(chr, sR);
			if (iQ > iHas) { iQ = iHas; }
			if (iQ < 1) { iQ = 1; }
			bool bWorn = IsEquipCharacterByItem(chr, sR);
			TakeNItems(chr, sR, -iQ);
			TakeNItems(pchar, sR, iQ);
			if (bWorn)
			{
				if (GetCharacterItem(chr, sR) < 1)
				{
					RemoveCharacterEquip(chr, sGrp);
					if (sGrp == BLADE_ITEM_TYPE) { EquipCharacterByItem(chr, FindCharacterItemByGroup(chr, BLADE_ITEM_TYPE)); }
				}
			}
			string sGave = CoopHost_ItemName(sR) + " x" + iQ;
			Log_Info("Кооп: " + sNick + " передал вам " + sGave);
			CoopHost_CmdAnswer(wID, "Передано хосту: " + sGave);
			bDone = true;
		}
	}
	if (iAct == 4)		// s51: the player has used it (a potion: the key, a revive)
	{
		sR = CoopHost_OwnItem(chr, sBase, true);
		if (sR != "")
		{
			int iHasU = GetCharacterItem(chr, sR);
			if (iQ > iHasU) { iQ = iHasU; }
			if (iQ > 0) { TakeNItems(chr, sR, -iQ); }
		}
	}
	// the list goes back in any case (the window waits for it)
	DeleteAttribute(rC, "Coop.ItSent0");
	DeleteAttribute(rC, "Coop.ItSent1");
	CoopHost_SendItems(wID, chr);
	if (bDone) { CoopLand_OffDress(wID); }
	PostEvent("CoopHost_ItemsAgain", 700, "l", wID);		// s67: once more (the pistol showed in F2 only at the next location)
	Trace("COOP s50z: the item act " + iAct + " of " + sNick + " (" + wID + "): " + sBase + " -> <" + sR + "> x" + iQ + ", done " + bDone);
}

// ------------------------------------------------------------------------------------------------
// s52: the F2 pages of a player (net\interfaces\CoopInfo.c): 1 the character of his officer with his perks, 2 the ship (his
// own one or the one of the host), 3 the journal of the host, 4 the nations, 5 the towns of the trade book, 6 the prices of a
// town. A page is records "path=value~" (the client: NetClient_CoopPgParse), sent in parts of 200 letters (CoopPg_Pump)
// ------------------------------------------------------------------------------------------------
// s53: a face number for the officer of the skin sModel (an NPC skin of the profile has none)
void CoopHost_FaceOfModel(ref chr, string sModel)
{
	string sM = NetLand_BaseModel(sModel);
	int i;
	for (i=1; i<=300; i++)
	{
		if (NetLand_FaceToModel(i) == sM) { chr.FaceId = i; return; }
	}
	// s54: the skins of the hero (Blad_N = Peter Blood) have no face of their own: FaceMaker gave 0 (a rat in the windows)
	if (findSubStr(sM, "Blad", 0) == 0) { chr.FaceId = 221; Trace("COOP s54: the officer " + chr.id + " of the skin " + sModel + " has the face 221"); return; }
	string sOldModel = "";
	if (CheckAttribute(chr, "model")) { sOldModel = chr.model; }
	chr.model = sM;
	DeleteAttribute(chr, "FaceId");
	FaceMaker(chr);
	chr.model = sOldModel;
	if (!CheckAttribute(chr, "FaceId")) { chr.FaceId = 1; }
	if (sti(chr.FaceId) == 0) { chr.FaceId = 1; }		// s54: 0 is the rat
	Trace("COOP s53: the officer " + chr.id + " of the skin " + sModel + " has the face " + chr.FaceId);
}

string sCoopPg = "";

string CoopPg_Clean(string s)
{
	if (s == "") { return s; }		// s56: findSubStr of "" is a runtime error
	string sR = "";
	string sC;
	int iL = strlen(s);		// s58: no findSubStr (it was a runtime error again: line 1994, "Invalid string argument")
	int k;
	for (k=0; k<iL; k++)
	{
		sC = strcut(s, k, k);
		if (sC == "~") { sC = "-"; }
		sR = sR + sC;
	}
	return sR;
}

void CoopPg_Kv(string sK, string sV)
{
	sCoopPg = sCoopPg + sK + "=" + CoopPg_Clean(sV) + "~";
}

int CoopPg_Off(int wID)
{
	if (wID < 0 || wID >= COOP_MAXCLIENTS) { return -1; }
	if (!CheckAttribute(&NSClients[wID], "Coop.Char")) { return -1; }
	int iC = sti(NSClients[wID].Coop.Char);
	if (iC < 0 || iC >= TOTAL_CHARACTERS) { return -1; }
	return iC;
}

// an attribute tree, 4 levels under the root
void CoopPg_Tree(aref arR, string sPre)
{
	int n1, n2, n3, n4, i1, i2, i3, i4;
	aref a1, a2, a3, a4;
	string p1, p2, p3, p4;
	n1 = GetAttributesNum(arR);
	for (i1=0; i1<n1; i1++)
	{
		a1 = GetAttributeN(arR, i1);
		p1 = sPre + GetAttributeName(a1);
		CoopPg_Kv(p1, GetAttributeValue(a1));
		n2 = GetAttributesNum(a1);
		for (i2=0; i2<n2; i2++)
		{
			a2 = GetAttributeN(a1, i2);
			p2 = p1 + "." + GetAttributeName(a2);
			CoopPg_Kv(p2, GetAttributeValue(a2));
			n3 = GetAttributesNum(a2);
			for (i3=0; i3<n3; i3++)
			{
				a3 = GetAttributeN(a2, i3);
				p3 = p2 + "." + GetAttributeName(a3);
				CoopPg_Kv(p3, GetAttributeValue(a3));
				n4 = GetAttributesNum(a3);
				for (i4=0; i4<n4; i4++)
				{
					a4 = GetAttributeN(a3, i4);
					p4 = p3 + "." + GetAttributeName(a4);
					CoopPg_Kv(p4, GetAttributeValue(a4));
				}
			}
		}
	}
}

bool bCoopPgOwn = true;		// s55: the page shows his own officer (the mine, the brander, the perks)

void CoopPg_Request(int wID, int iPage, string sArg)
{
	if (iPage < 1 || iPage > 7) { return; }
	int iOff = CoopPg_Off(wID);
	bCoopPgOwn = true;
	if (iPage == 1 || iPage == 2)		// s55: sArg = a character of the team of the host ("" his own officer)
	{
		if (sArg != "")
		{
			int iWho = sti(sArg);
			if (CoopPg_InTeam(iWho))
			{
				if (iWho != iOff) { bCoopPgOwn = false; }
				iOff = iWho;
			}
		}
	}
	aref arQ;
	sCoopPg = "";
	if (iPage == 1 || iPage == 2) { CoopPg_Kv("who", sArg); }		// s55
	if (iPage == 7) { CoopPg_Team(wID); }		// s55
	if (iPage == 1) { if (iOff >= 0) { CoopPg_Char(GetCharacter(iOff)); } CoopPg_Scroll(wID); }		// s56: the list of the team
	if (iPage == 2)		// s57: the ships of the squadron and the money of the host for the window of single player
	{
		if (iOff >= 0) { CoopPg_Ship(GetCharacter(iOff)); }
		CoopPg_ShipList(wID);
		CoopPg_Kv("hmon", MakeMoneyShow(sti(pchar.Money), MONEY_SIGN, MONEY_DELIVER));
	}
	if (iPage == 3)
	{
		CoopPg_Kv("d", GetQuestBookData());
		CoopPg_Kv("q", "");
		if (CheckAttribute(pchar, "QuestInfo"))
		{
			makearef(arQ, pchar.QuestInfo);
			CoopPg_Tree(arQ, "q.");
		}
	}
	if (iPage == 4) { CoopPg_Nations(); }
	if (iPage == 5) { CoopPg_Towns(); }
	if (iPage == 6) { CoopPg_Prices(sArg); }
	CoopPg_Kv("ok", "1");
	NSClients[wID].Coop.PgBuf = sCoopPg;
	NSClients[wID].Coop.PgPos = 0;
	NSClients[wID].Coop.PgId = iPage;
	Trace("COOP s52: the F2 page " + iPage + " <" + sArg + "> for " + wID + ": " + strlen(sCoopPg) + " letters");
	sCoopPg = "";
}

// 6 parts a frame
void CoopPg_Pump()
{
	int i, k, iLen, iPos, iPg, iEnd, iLast, iSMsg, iFirst;
	string sL, sPart;
	for (i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!sti(NSClients[i].Use)) { continue; }
		if (!CheckAttribute(&NSClients[i], "Coop.PgBuf")) { continue; }
		sL = NSClients[i].Coop.PgBuf;
		iLen = strlen(sL);
		iPos = sti(NSClients[i].Coop.PgPos);
		iPg = sti(NSClients[i].Coop.PgId);
		iLast = 0;
		for (k=0; k<2; k++)		// s63: 2 parts a frame (6 parts with the perks and the progress of the same frame stuck: no page, F2 hung)
		{
			iEnd = iPos + 199;
			if (iEnd > iLen - 1) { iEnd = iLen - 1; }
			sPart = "";
			if (iEnd >= iPos) { sPart = strcut(sL, iPos, iEnd); }
			iLast = 0;
			if (iEnd >= iLen - 1) { iLast = 1; }
			iFirst = 0;
			if (iPos == 0) { iFirst = 2; }		// s58: the first part (a new request began: the client drops the parts of the old one)
			iSMsg = NMCreate();
			NMAddByte(iSMsg, CH_NC_COOP);
			NMAddByte(iSMsg, CH_NSC_COOP_HPAGE);
			NMAddByte(iSMsg, iPg);
			NMAddString(iSMsg, sPart, 200);
			NMAddByte(iSMsg, iLast + iFirst);
			NetServer_SendMessage(i, iSMsg, true);
			NMDelete(iSMsg);
			iPos = iEnd + 1;
			if (iLast == 1) { break; }
		}
		if (iLast == 1) { DeleteAttribute(&NSClients[i], "Coop.PgBuf"); }
		else { NSClients[i].Coop.PgPos = iPos; }
	}
}

// the character of the officer as interface\character_all.c shows it
void CoopPg_Char(ref chr)
{
	int i, v, d, p, n;
	float fR;
	string s;
	aref arP;
	DelBakSkillAttr(chr);
	ClearCharacterExpRate(chr);
	RefreshCharacterSkillExpRate(chr);
	CoopPg_Kv("name", GetFullName(chr));
	CoopPg_Kv("hp", "" + MakeInt(LAi_GetCharacterHP(chr)) + " / " + MakeInt(LAi_GetCharacterMaxHP(chr)));		// s55
	CoopPg_Kv("rank", "" + sti(chr.rank));
	CoopPg_Kv("rexp", "" + GetCharacterRankRateCur(chr) + " / " + GetCharacterRankRate(chr));
	CoopPg_Kv("health", GetHealthName(chr));
	CoopPg_Kv("en", "" + makeint(LAi_GetCharacterMaxEnergy(chr)));
	s = "";
	if (CheckAttribute(chr, "reputation")) { s = XI_ConvertString(GetReputationName(sti(chr.reputation))); }
	CoopPg_Kv("rep", s);
	v = 0;
	if (CheckAttribute(chr, "perks.FreePoints_self")) { v = sti(chr.perks.FreePoints_self); }
	CoopPg_Kv("fps", "" + v);
	v = 0;
	if (CheckAttribute(chr, "perks.FreePoints_ship")) { v = sti(chr.perks.FreePoints_ship); }
	CoopPg_Kv("fpp", "" + v);
	for (i=1; i<=7; i++)
	{
		s = GetSkillNameByTRIdx("SPECIALType", i);
		v = GetSkillValue(chr, SPECIAL_TYPE, s);
		d = GetCharacterSPECIAL(chr, s) - v;
		CoopPg_Kv("sp.s" + i, s + "|" + v + "|" + d);
	}
	for (i=1; i<=14; i++)
	{
		if (i <= 7) { s = GetSkillNameByTRIdx("SelfType", i); }
		else { s = GetSkillNameByTRIdx("ShipType", i - 7); }
		v = GetSkillValue(chr, SKILL_TYPE, s);
		d = GetSummonSkillFromName(chr, s) - v;
		p = -1;
		if (v < SKILL_MAX)
		{
			fR = makefloat(v) * GetCharacterExpRate(chr, s);
			if (fR > 0.0) { p = makeint(GetSkillValueExp(chr, s) * 100.0 / fR); }
		}
		CoopPg_Kv("sk.k" + i, s + "|" + v + "|" + d + "|" + p);
	}
	CoopPg_Kv("pk", "");
	if (CheckAttribute(chr, "perks.list"))
	{
		makearef(arP, chr.perks.list);
		n = GetAttributesNum(arP);
		for (i=0; i<n; i++)
		{
			CoopPg_Kv("pk." + GetAttributeName(GetAttributeN(arP, i)), "1");
		}
	}
	CoopPg_CharSp(chr);		// s56
}

int CoopPg_Row(int n, string sL, string sV)
{
	CoopPg_Kv("r.r" + n, sL + "|" + sV);
	return n + 1;
}

// his own ship (a companion) or the ship of the host
void CoopPg_Ship(ref off)
{
	ref ch = GetMainCharacter();
	string sWho = "корабль хоста";
	if (IsCompanion(off))
	{
		if (CheckAttribute(off, "Ship.Type")) { if (sti(off.Ship.Type) != SHIP_NOTUSED) { ch = off; sWho = "ваш корабль"; } }
	}
	if (!CheckAttribute(ch, "Ship.Type")) { CoopPg_Kv("none", "1"); return; }
	if (sti(ch.Ship.Type) == SHIP_NOTUSED) { CoopPg_Kv("none", "1"); return; }
	// s55: the actions of the page: a mine (powder in the hold), the brander (his own ship with the perk)
	if (bSeaActive && !bAbordageStarted && bCoopPgOwn) { if (CoopEsc_Free(ch)) { CoopPg_Kv("am", "" + GetCargoGoods(ch, GOOD_POWDER)); } }
	if (bSeaActive && !bAbordageStarted && bCoopPgOwn && sti(ch.index) == sti(off.index)) { if (CoopEsc_HasPerk(off, "Brander")) { CoopPg_Kv("ab", "1"); } }
	int st = GetCharacterShipType(ch);
	ref rs = GetRealShip(st);
	int n = 1;
	int i, q, w;
	string s = "";
	if (CheckAttribute(ch, "Ship.Name")) { s = ch.Ship.Name; }
	n = CoopPg_Row(n, "Корабль", s + " (" + sWho + ")");
	s = "";
	if (CheckAttribute(rs, "BaseName")) { s = XI_ConvertString(rs.BaseName); }
	if (CheckAttribute(rs, "Class")) { s = s + ", класс " + rs.Class; }
	n = CoopPg_Row(n, "Тип", s);
	s = "" + GetCharacterShipHP(ch);
	if (CheckAttribute(rs, "HP")) { s = s + " / " + rs.HP; }
	n = CoopPg_Row(n, "Корпус", s + " (" + makeint(GetHullPercent(ch)) + "%)");
	n = CoopPg_Row(n, "Паруса", "" + makeint(GetSailPercent(ch)) + "%");
	n = CoopPg_Row(n, "Команда", "" + GetCrewQuantity(ch) + " (мин. " + GetMinCrewQuantity(ch) + ", норм. " + GetOptCrewQuantity(ch) + ", макс. " + GetMaxCrewQuantity(ch) + ")");
	if (CheckAttribute(ch, "Ship.Crew.Morale")) { n = CoopPg_Row(n, "Мораль", XI_ConvertString(GetMoraleName(sti(ch.Ship.Crew.Morale)))); }
	n = CoopPg_Row(n, "Скорость", FloatToString(FindShipSpeed(ch), 2));
	n = CoopPg_Row(n, "Манёвренность", FloatToString(FindShipTurnRate(ch), 2));
	n = CoopPg_Row(n, "Орудия", "" + GetCannonsNum(ch) + " / " + GetCannonsNumMax(ch));
	n = CoopPg_Row(n, "Трюм", "" + GetCargoLoad(ch) + " / " + GetCargoMaxSpace(ch));
	for (i=0; i<GOODS_QUANTITY; i++)
	{
		q = GetCargoGoods(ch, i);
		if (q <= 0) { continue; }
		w = 0;
		if (CheckAttribute(&Goods[i], "Units")) { if (sti(Goods[i].Units) > 0) { w = makeint(makefloat(q) * stf(Goods[i].Weight) / stf(Goods[i].Units) + 0.5); } }
		CoopPg_Kv("g.g" + i, Goods[i].Name + "|" + q + "|" + w);
	}
	CoopPg_ShipSp(ch);		// s57
}

void CoopPg_Nations()
{
	int i, j;
	CoopPg_Kv("hn", "" + GetBaseHeroNation());
	for (i=0; i<MAX_NATIONS; i++)
	{
		CoopPg_Kv("n.n" + i, Nations[i].Name + "|" + GetNationRelation2MainCharacter(i));
		if (i == ENGLAND || i == FRANCE || i == SPAIN || i == HOLLAND) { CoopPg_Kv("h.h" + i, GetNationReputation(pchar, i)); }
		for (j=0; j<MAX_NATIONS; j++)
		{
			if (j == i) { continue; }
			CoopPg_Kv("m.m" + i + "_" + j, "" + GetNationRelation(i, j));
		}
	}
}

// the trade book of the host (interface\tradebook.c): the towns
void CoopPg_Towns()
{
	ref nul = &NullCharacter;
	ref rCity;
	aref arR, arC;
	int i, cn, k, iN;
	string sC, sD;
	CoopPg_Kv("c", "");
	if (!CheckAttribute(nul, "PriceList")) { return; }
	makearef(arR, nul.PriceList);
	iN = GetAttributesNum(arR);
	k = 1;
	for (i=0; i<iN; i++)
	{
		arC = GetAttributeN(arR, i);
		sC = GetAttributeName(arC);
		cn = FindColony(sC);
		if (cn < 0) { continue; }
		rCity = GetColonyByIndex(cn);
		sD = "??.??.????";
		if (CheckAttribute(nul, "PriceList." + sC + ".AltDate")) { sD = nul.PriceList.(sC).AltDate; }
		CoopPg_Kv("c.c" + k, sC + "|" + Nations[sti(rCity.nation)].Name + "|" + GetConvertStr(sC + " Town", "LocLables.txt") + "|" + GetConvertStr(rCity.islandLable, "LocLables.txt") + "|" + sD);
		k++;
	}
}

// the prices of a town of the trade book
void CoopPg_Prices(string sC)
{
	ref nul = &NullCharacter;
	int i, tt;
	string sG, sB, sS, sQ;
	CoopPg_Kv("city", sC);
	CoopPg_Kv("g", "");
	if (sC == "") { return; }
	if (!CheckAttribute(nul, "PriceList." + sC)) { return; }
	for (i=0; i<GOODS_QUANTITY; i++)
	{
		sG = "Gidx" + i;
		if (!CheckAttribute(nul, "PriceList." + sC + "." + sG + ".TradeType")) { continue; }
		tt = sti(nul.PriceList.(sC).(sG).TradeType);
		if (tt == TRADE_TYPE_CANNONS) { if (!bBettaTestMode) { continue; } }
		sB = "???";
		sS = "???";
		sQ = "????";
		if (CheckAttribute(nul, "PriceList." + sC + "." + sG + ".Buy")) { sB = nul.PriceList.(sC).(sG).Buy; }
		if (CheckAttribute(nul, "PriceList." + sC + "." + sG + ".Sell")) { sS = nul.PriceList.(sC).(sG).Sell; }
		if (CheckAttribute(nul, "PriceList." + sC + "." + sG + ".Qty")) { sQ = nul.PriceList.(sC).(sG).Qty; }
		CoopPg_Kv("g.g" + i, Goods[i].Name + "|" + tt + "|" + sB + "|" + sS + "|" + sQ);
	}
}

// a perk of his officer by the rules of single player (interface\character_all.c AcceptPerk: an officer, no PlayerOnly)
void CoopPg_BuyPerk(int wID, string sPerk)
{
	int iOff = CoopPg_Off(wID);
	if (iOff < 0) { CoopHost_CmdAnswer(wID, "У хоста ещё нет вашего офицера"); return; }
	ref chr = GetCharacter(iOff);
	aref arC;
	int i, iN, iFP;
	string sC, sFP, sType;
	if (!CheckAttribute(&ChrPerksList, "list." + sPerk)) { CoopHost_CmdAnswer(wID, "Нет умения " + sPerk); return; }
	string sName = GetConvertStr(sPerk, "AbilityDescribe.txt");
	if (CheckCharacterPerk(chr, sPerk)) { CoopHost_CmdAnswer(wID, "Умение уже есть: " + sName); CoopPg_Request(wID, 1, ""); return; }
	if (CheckAttribute(&ChrPerksList, "list." + sPerk + ".PlayerOnly")) { CoopHost_CmdAnswer(wID, "Это умение только для главного героя"); return; }
	if (CheckAttribute(&ChrPerksList, "list." + sPerk + ".Hiden")) { CoopHost_CmdAnswer(wID, "Это умение нельзя взять"); return; }
	sType = "self";
	if (CheckAttribute(&ChrPerksList, "list." + sPerk + ".BaseType")) { sType = ChrPerksList.list.(sPerk).BaseType; }
	sFP = "FreePoints_self";
	if (sType == "ship") { sFP = "FreePoints_ship"; }
	iFP = 0;
	if (CheckAttribute(chr, "perks." + sFP)) { iFP = sti(chr.perks.(sFP)); }
	if (iFP <= 0) { CoopHost_CmdAnswer(wID, "Нет свободных очков для умения " + sName); CoopPg_Request(wID, 1, ""); return; }
	if (CheckAttribute(&ChrPerksList, "list." + sPerk + ".condition"))
	{
		makearef(arC, ChrPerksList.list.(sPerk).condition);
		iN = GetAttributesNum(arC);
		for (i=0; i<iN; i++)
		{
			sC = GetAttributeName(GetAttributeN(arC, i));
			if (!CheckCharacterPerk(chr, sC))
			{
				CoopHost_CmdAnswer(wID, "Сначала нужно умение " + GetConvertStr(sC, "AbilityDescribe.txt"));
				CoopPg_Request(wID, 1, "");
				return;
			}
		}
	}
	chr.perks.(sFP) = iFP - 1;
	SetCharacterPerk(chr, sPerk);
	CoopHost_CmdAnswer(wID, "Умение получено: " + sName + " (очков осталось: " + (iFP - 1) + ")");
	Log_Info("Кооп: " + NSClients[wID].NickName + " взял умение " + sName);
	Trace("COOP s52: the officer " + chr.id + " of " + wID + " takes the perk " + sPerk + " (" + sFP + " " + iFP + " -> " + (iFP - 1) + ")");
	CoopHost_SendProgress(wID);		// the perks to his coop profile
	CoopPg_Request(wID, 1, "");
}

// ------------------------------------------------------------------------------------------------
// s52: "/rain [on|off]" of the host or of an admin player: the rain of single player now (weather\WhrWeather.c starts it
// at a random hour of the day 5..15 with 5-35% a day; this one starts at once, its stages and its end are the ones of the game)
// ------------------------------------------------------------------------------------------------
bool CoopHost_CmdRain(int wID, string sMsg)
{
	int iLen = strlen(sMsg);
	if (iLen > 5) { if (strcut(sMsg, 5, 5) != " ") { return false; } }
	bool bHostCmd = (wID == CH_HOST_ID);
	if (!bHostCmd)
	{
		if (!NetServer_IsAdmin(wID)) { CoopHost_CmdAnswer(wID, "/rain - только для админа"); return true; }
	}
	string sArg = "";
	if (iLen > 6) { sArg = strcut(sMsg, 6, iLen - 1); }
	if (!CoopLand_HostReady()) { CoopHost_CmdAnswer(wID, "/rain: хост не на локации"); return true; }
	if (!isEntity(&Weather)) { CoopHost_CmdAnswer(wID, "/rain: погода ещё не создана"); return true; }
	if (!Whr_isRainEnable()) { CoopHost_CmdAnswer(wID, "/rain: в помещении дождя не бывает"); return true; }
	bool bNow = false;
	if (CheckAttribute(&WeatherParams, "Rain")) { if (sti(WeatherParams.Rain)) { bNow = true; } }
	bool bOn = true;
	if (bNow) { bOn = false; }
	if (sArg == "on" || sArg == "1") { bOn = true; }
	if (sArg == "off" || sArg == "0") { bOn = false; }
	CoopRain_Set(bOn);
	string sT = "Дождь выключен";
	if (bOn) { sT = "Дождь включён на " + WeatherParams.Rain.Duration + " мин. игрового времени"; }
	CoopHost_CmdAnswer(wID, sT);
	if (!bHostCmd) { Log_Info("Кооп: " + NSClients[wID].NickName + ": " + sT); }
	Trace("COOP s52: /rain of " + wID + ": " + bOn);
	return true;
}

// ------------------------------------------------------------------------------------------------
// s55: the team of the host for F2 of the players (page 7): the host as the captain, his companions, the officers of the posts,
// the coop officers; pages 1 and 2 show one of them (CoopPg_Request sArg)
// ------------------------------------------------------------------------------------------------
bool CoopPg_InTeam(int iC)
{
	if (iC < 0 || iC >= TOTAL_CHARACTERS) { return false; }
	if (iC == sti(pchar.index)) { return true; }
	ref ch;
	makeref(ch, Characters[iC]);
	if (IsCompanion(ch)) { return true; }
	int n = GetPassengersQuantity(pchar);
	for (int i=0; i<n; i++)
	{
		if (GetPassenger(pchar, i) != iC) { continue; }
		if (CheckAttribute(ch, "prisoned")) { if (sti(ch.prisoned) == 1) { return false; } }
		return true;
	}
	return false;
}

bool CoopPg_PostIs(string sP, int iC)
{
	if (!CheckAttribute(pchar, "Fellows.Passengers." + sP)) { return false; }
	return sti(pchar.Fellows.Passengers.(sP)) == iC;
}

string CoopPg_PostOf(int iC)
{
	string sR = "";
	if (CoopPg_PostIs("navigator", iC)) { sR = "Штурман"; }
	if (CoopPg_PostIs("boatswain", iC)) { sR = "Боцман"; }
	if (CoopPg_PostIs("cannoner", iC)) { sR = "Канонир"; }
	if (CoopPg_PostIs("doctor", iC)) { sR = "Врач"; }
	if (CoopPg_PostIs("treasurer", iC)) { sR = "Казначей"; }
	if (CoopPg_PostIs("carpenter", iC)) { sR = "Плотник"; }
	for (int k=1; k<=3; k++)
	{
		if (GetOfficersIndex(pchar, k) == iC) { sR = "Абордажник"; }
	}
	return sR;
}

// "id|name|post|ship|rank": id "own" = the officer of this player
void CoopPg_TeamRow(int k, int iC, string sRole, int wID)
{
	ref ch;
	makeref(ch, Characters[iC]);
	string sShip = "";
	bool bShip = false;
	if (iC == sti(pchar.index)) { bShip = true; }
	if (IsCompanion(ch)) { bShip = true; }
	if (bShip)
	{
		if (CheckAttribute(ch, "Ship.Type"))
		{
			if (sti(ch.Ship.Type) != SHIP_NOTUSED)
			{
				sShip = XI_ConvertString(RealShips[sti(ch.Ship.Type)].BaseName);
				if (CheckAttribute(ch, "Ship.Name")) { sShip = ch.Ship.Name + " (" + sShip + ")"; }
			}
		}
	}
	int wO = CoopEsc_WidOf(iC);
	if (wO >= 0) { sRole = sRole + ", кооп: " + NSClients[wO].NickName; }
	string sId = "" + iC;
	if (iC == CoopPg_Off(wID)) { sId = "own"; sRole = sRole + " (вы)"; }
	string sRank = "";
	if (CheckAttribute(ch, "rank")) { sRank = ch.rank; }
	CoopPg_Kv("t.t" + k, sId + "|" + GetFullName(ch) + "|" + sRole + "|" + sShip + "|" + sRank);
}

void CoopPg_Team(int wID)
{
	int i, iC, n;
	int k = 1;
	string sR;
	ref rC;
	CoopPg_Kv("t", "");
	CoopPg_TeamRow(k, sti(pchar.index), "Капитан эскадры (хост)", wID);
	k++;
	for (i=1; i<COMPANION_MAX; i++)
	{
		iC = GetCompanionIndex(pchar, i);
		if (iC < 0) { continue; }
		CoopPg_TeamRow(k, iC, "Капитан компаньона", wID);
		k++;
	}
	n = GetPassengersQuantity(pchar);
	for (i=0; i<n; i++)
	{
		iC = GetPassenger(pchar, i);
		if (!CoopPg_InTeam(iC)) { continue; }
		makeref(rC, Characters[iC]);
		if (IsCompanion(rC)) { continue; }
		sR = CoopPg_PostOf(iC);
		if (sR == "")
		{
			if (CoopEsc_WidOf(iC) < 0) { continue; }		// a passenger of a quest: not one of the team
			sR = "Пассажир";
		}
		CoopPg_TeamRow(k, iC, sR, wID);
		k++;
	}
}

// ================================================================================================
// s56: the page 1 for the window of single player on the client (net\interfaces\CoopChar.c on LSCchar_all.ini): what
// interface\character_all.c shows besides CoopPg_Char, and the list of the team in its order (character_all.h
// FillCharactersScroll): the host, the 6 posts, the 3 boarders, the companions, the passengers
// ================================================================================================
string CoopPg_A(ref ch, string sK)
{
	if (CheckAttribute(ch, sK)) { return ch.(sK); }
	return "";
}

void CoopPg_CharSp(ref chr)
{
	int i, n, v;
	string s, sTN;
	aref arL;
	bool bMain = false;
	if (sti(chr.index) == sti(pchar.index)) { bMain = true; }
	CoopPg_Kv("id", "" + sti(chr.index));
	s = CoopPg_A(chr, "FaceId");
	if (s == "") { s = "1"; }
	CoopPg_Kv("fid", s);
	if (bMain) { CoopPg_Kv("main", "1"); CoopPg_Kv("nat", GetNationNameByType(GetBaseHeroNation())); }
	else { CoopPg_Kv("main", "0"); CoopPg_Kv("nat", ""); }
	v = 0;
	if (CheckAttribute(chr, "Health.HP")) { v = makeint(stf(chr.Health.HP)); }
	CoopPg_Kv("hb", "" + v);
	if (GetHealthNum(chr) >= GetHealthMaxNum(chr)) { v = SetAlphaIntoColor(COLOR_MONEY, GetAlphaFromSkill(10)); }
	else { v = SetAlphaIntoColor(COLOR_NORMAL, GetAlphaFromSkill(makeint(GetHealthNum(chr) * 1.9))); }
	CoopPg_Kv("hc", "" + v);
	CoopPg_Kv("enc", "" + sti(Lai_CharacterGetEnergy(chr)) + " / " + sti(LAi_GetCharacterMaxEnergy(chr)));
	v = sti(LAi_GetCharacterMaxEnergy(chr) - GetCharacterMaxEnergyABSValue(chr));
	CoopPg_Kv("end", "" + v);
	v = 0;
	if (CheckAttribute(chr, "Money")) { v = sti(chr.Money); }
	CoopPg_Kv("mon", MakeMoneyShow(v, MONEY_SIGN, MONEY_DELIVER));
	CoopPg_Kv("wt", FloatToString(GetItemsWeight(chr), 1) + " / " + GetMaxItemsWeight(chr));
	s = "нет звания";
	sTN = "";
	if (bMain)
	{
		if (isMainCharacterPatented())
		{
			s = GetAddress_FormTitle(sti(Items[sti(pchar.EquipedPatentId)].Nation), sti(Items[sti(pchar.EquipedPatentId)].TitulCur));
			sTN = GetNationNameByType(sti(Items[sti(pchar.EquipedPatentId)].Nation));
		}
	}
	CoopPg_Kv("ttl", s);
	CoopPg_Kv("tnat", sTN);
	CoopPg_Kv("loy", "" + GetCharacterLoyality(chr));
	v = 0;
	if (CheckAttribute(chr, "reputation")) { v = sti(chr.reputation); }
	CoopPg_Kv("repv", "" + v);
	v = 0;
	if (CheckAttribute(chr, "Skill.FreeSkill")) { v = sti(chr.Skill.FreeSkill); }
	CoopPg_Kv("fsk", "" + v);
	v = 0;
	if (CheckAttribute(chr, "Skill.FreeSPECIAL")) { v = sti(chr.Skill.FreeSPECIAL); }
	CoopPg_Kv("fspc", "" + v);
	v = 0;
	if (CheckAttribute(chr, "perks.FreePoints_self_exp")) { v = sti(chr.perks.FreePoints_self_exp); }
	CoopPg_Kv("pse", "" + v + "/" + GetFreePoints_SelfRate(chr));
	v = 0;
	if (CheckAttribute(chr, "perks.FreePoints_ship_exp")) { v = sti(chr.perks.FreePoints_ship_exp); }
	CoopPg_Kv("ppe", "" + v + "/" + GetFreePoints_ShipRate(chr));
	for (i=1; i<=14; i++)
	{
		if (i <= 7) { s = GetSkillNameByTRIdx("SelfType", i); }
		else { s = GetSkillNameByTRIdx("ShipType", i - 7); }
		v = GetSkillValue(chr, SKILL_TYPE, s);
		if (v != SKILL_MAX && v != 0) { CoopPg_Kv("kx.k" + i, "" + sti(GetSkillValueExp(chr, s)) + "/" + makeint(v * GetCharacterExpRate(chr, s))); }
		else { CoopPg_Kv("kx.k" + i, ""); }
	}
	CoopPg_Kv("pko", "");
	if (bMain)
	{
		makearef(arL, ChrPerksList.list);
		n = GetAttributesNum(arL);
		for (i=0; i<n; i++)
		{
			s = GetAttributeName(GetAttributeN(arL, i));
			if (CheckCharacterPerk(chr, s)) { continue; }
			if (GetOfficersPerkUsing(pchar, s)) { CoopPg_Kv("pko." + s, "1"); }
		}
	}
}

// "id|face|role|name|lastname|rank|line4": id "own" = the officer of this player, "0" = nobody (a post, a prisoner)
void CoopPg_ScRow(int k, string sId, string sFace, string sRole, string sName, string sLast, string sRank, string s4)
{
	CoopPg_Kv("sc.c" + k, sId + "|" + sFace + "|" + sRole + "|" + sName + "|" + sLast + "|" + sRank + "|" + s4);
}

void CoopPg_ScChr(int k, int iC, string sRole, int iOwn)
{
	ref ch;
	makeref(ch, Characters[iC]);
	string s4 = "";
	int wO = CoopEsc_WidOf(iC);
	if (wO >= 0) { s4 = "кооп: " + NSClients[wO].NickName; }
	string sId = "" + iC;
	if (iC == iOwn) { sId = "own"; }
	if (CheckAttribute(ch, "prisoned"))
	{
		if (sti(ch.prisoned) == 1) { sId = "0"; sRole = "prisonership"; }
	}
	string sFace = CoopPg_A(ch, "FaceId");
	if (sFace == "") { sFace = "1"; }
	CoopPg_ScRow(k, sId, sFace, sRole, CoopPg_A(ch, "name"), CoopPg_A(ch, "lastname"), CoopPg_A(ch, "rank"), s4);
}

void CoopPg_Scroll(int wID)
{
	int iOwn = CoopPg_Off(wID);
	int k = 1;
	int i, iC, n;
	string sP;
	CoopPg_Kv("sc", "");
	CoopPg_ScChr(k, sti(pchar.index), "MainCharacter", iOwn);
	k++;
	for (i=0; i<6; i++)
	{
		sP = "navigator";
		if (i == 1) { sP = "boatswain"; }
		if (i == 2) { sP = "cannoner"; }
		if (i == 3) { sP = "doctor"; }
		if (i == 4) { sP = "treasurer"; }
		if (i == 5) { sP = "carpenter"; }
		iC = -1;
		if (CheckAttribute(pchar, "Fellows.Passengers." + sP)) { iC = sti(pchar.Fellows.Passengers.(sP)); }
		if (iC >= 0) { CoopPg_ScChr(k, iC, sP, iOwn); }
		else { CoopPg_ScRow(k, "0", sP, sP, "", "", "", "!na"); }
		k++;
	}
	for (i=1; i<4; i++)
	{
		iC = GetOfficersIndex(pchar, i);
		if (iC >= 0) { CoopPg_ScChr(k, iC, "fighter", iOwn); }
		else { CoopPg_ScRow(k, "0", "fighter", "fighter", "", "", "", "!na"); }
		k++;
	}
	if (GetCompanionQuantity(pchar) > 1)
	{
		for (i=1; i<COMPANION_MAX; i++)
		{
			iC = GetCompanionIndex(pchar, i);
			if (iC < 0) { continue; }
			CoopPg_ScChr(k, iC, "companionship", iOwn);
			k++;
		}
	}
	n = GetPassengersQuantity(pchar);
	for (i=0; i<n; i++)
	{
		iC = GetPassenger(pchar, i);
		if (iC < 0) { continue; }
		if (CheckAttribute(&Characters[iC], "isfree")) { continue; }
		CoopPg_ScChr(k, iC, "passengership", iOwn);
		k++;
	}
}


// ------------------------------------------------------------------------------------------------
// s57: the page 2 for the ship window of single player on the client (net\interfaces\CoopShip.c on ship.ini): what
// interface\ship.c OnShipScrollChange / SetShipOTHERTable / SetCrewExpTable / FillGoodsTable / ShowInfoWindow show, and
// the ships of the squadron of the host for the list (interface\ship.c FillShipsScroll)
// ------------------------------------------------------------------------------------------------
string CoopPg_Tun(int iShip, string sT)
{
	if (CheckAttribute(&RealShips[iShip], "Tuning." + sT)) { return "1"; }
	return "0";
}

string CoopPg_GoodDescr(int i)
{
	string sN = Goods[i].Name;
	int iLng = LanguageOpenFile("GoodsDescribe.txt");
	string s = GetAssembledString(LanguageConvertString(iLng, sN + "_descr"), &Goods[i]);
	LanguageCloseFile(iLng);
	s = s + NewStr() + XI_ConvertString("weight") + " " + Goods[i].Weight + " " + XI_ConvertString("cwt") + ", пачка " + Goods[i].Units + " " + XI_ConvertString("units");
	return s;
}

void CoopPg_ExpRow(ref ch, int k, string sT, int iCrew)
{
	if (iCrew <= 0) { CoopPg_Kv("ex" + k, "1|"); return; }
	int v = 1;
	if (CheckAttribute(ch, "Ship.Crew.Exp." + sT)) { v = sti(ch.Ship.Crew.Exp.(sT)); }
	CoopPg_Kv("ex" + k, "" + v + "|" + XI_ConvertString(GetExpName(v)));
}

void CoopPg_ShipSp(ref ch)
{
	int iShip = sti(ch.Ship.Type);
	ref rs = GetRealShip(iShip);
	int i, n, q, iDays, iCT;
	string s, s2;
	CoopPg_Kv("shc", "" + sti(ch.index));
	s = CoopPg_A(ch, "FaceId");
	if (s == "") { s = "1"; }
	CoopPg_Kv("cfid", s);
	CoopPg_Kv("cnm", GetFullName(ch));
	CoopPg_Kv("crk", CoopPg_A(ch, "rank"));
	CoopPg_Kv("sbn", CoopPg_A(rs, "BaseName"));
	CoopPg_Kv("shn", CoopPg_A(ch, "Ship.Name"));
	CoopPg_Kv("cls", CoopPg_A(rs, "Class"));
	ch.ship.sp = CalculateShipSP(ch);
	RecalculateCargoLoad(ch);
	// the table of single player (interface\interface_utils.c SetShipOTHERTable): "value|tuned"
	CoopPg_Kv("o1", "" + sti(ch.ship.hp) + " / " + sti(rs.hp) + "|" + CoopPg_Tun(iShip, "HP"));
	CoopPg_Kv("o2", "" + sti(ch.ship.sp) + " / " + sti(rs.sp) + "|0");
	if (IsCompanion(ch)) { s = FloatToString(FindShipSpeed(ch), 2) + " / " + FloatToString(stf(rs.SpeedRate), 2); }
	else { s = FloatToString(stf(rs.SpeedRate), 2); }
	CoopPg_Kv("o3", s + "|" + CoopPg_Tun(iShip, "SpeedRate"));
	if (IsCompanion(ch)) { s = FloatToString((stf(rs.turnrate) * FindShipTurnRate(ch)), 2) + " / " + FloatToString(stf(rs.TurnRate), 2); }
	else { s = FloatToString(stf(rs.TurnRate), 2); }
	CoopPg_Kv("o4", s + "|" + CoopPg_Tun(iShip, "TurnRate"));
	CoopPg_Kv("o5", FloatToString(stf(rs.WindAgainstSpeed), 2) + "|" + CoopPg_Tun(iShip, "WindAgainst"));
	CoopPg_Kv("o6", "" + GetCargoLoad(ch) + " / " + GetCargoMaxSpace(ch) + "|" + CoopPg_Tun(iShip, "Capacity"));
	CoopPg_Kv("o7", "" + GetCrewQuantity(ch) + " : " + sti(rs.MinCrew) + " / " + sti(rs.OptCrew) + "|" + CoopPg_Tun(iShip, "MaxCrew"));
	CoopPg_Kv("o8", XI_ConvertString("caliber" + rs.MaxCaliber) + " / " + sti(rs.CannonsQuantity) + "|" + CoopPg_Tun(iShip, "Cannon"));
	iCT = CANNON_TYPE_NONECANNON;
	if (CheckAttribute(ch, "Ship.Cannons.Type")) { iCT = sti(ch.Ship.Cannons.Type); }
	CoopPg_Kv("o9l", XI_ConvertString(GetCannonType(iCT) + "s2"));
	s = "";
	if (iCT != CANNON_TYPE_NONECANNON)
	{
		if (GetCannonsNum(ch) > 0) { s = XI_ConvertString("caliber" + GetCannonCaliber(iCT)) + " / " + GetCannonsNum(ch); }
		else { s = "" + GetCannonsNum(ch); }
	}
	CoopPg_Kv("o9", s + "|0");
	// the hints (interface\ship.c ShowInfoWindow): t2.<row> red, t3.<row> green
	s2 = "";
	if (GetHullPercent(ch) < 100.0) { s2 = "Ремонт " + FloatToString(GetHullRepairDay(ch, false), 2) + " % в день, расход " + makeint(GetHullRepairDay(ch, true)) + " шт. досок"; }
	CoopPg_Kv("t2.Hull", s2);
	CoopPg_Kv("t3.Hull", XI_ConvertString("Hull") + ": " + FloatToString(GetHullPercent(ch), 1) + " %");
	s2 = "";
	if (GetSailPercent(ch) < 100.0) { s2 = "Ремонт " + FloatToString(GetSailRepairDay(ch, false), 2) + " % в день, расход " + makeint(GetSailRepairDay(ch, true)) + " шт. парусины"; }
	CoopPg_Kv("t2.Sails", s2);
	CoopPg_Kv("t3.Sails", XI_ConvertString("Sails") + ": " + FloatToString(GetSailPercent(ch), 1) + " %");
	if (GetCargoMaxSpace(ch) > 0) { CoopPg_Kv("t3.Capacity", "Занято: " + FloatToString((stf(GetCargoLoad(ch)) / stf(GetCargoMaxSpace(ch))) * 100.0, 1) + " %"); }
	s2 = "Команды может быть больше максимальной, но это вызывает перегруз и условия жизни на корабле становятся ужасными, что влечет ежедневное падение морали. В среднем можно взять на борт до 25% больше матросов.";
	CoopPg_Kv("t2.Crew", s2 + NewStr() + "Максимальное количество экипажа с учетом перегруза: " + GetMaxCrewQuantity(ch));
	if (iCT != CANNON_TYPE_NONECANNON)
	{
		ref rCn = GetCannonByType(iCT);
		s2 = "Тип: " + XI_ConvertString(GetCannonType(iCT));
		s2 = s2 + NewStr() + "Калибр: " + XI_ConvertString("caliber" + GetCannonCaliber(iCT));
		s2 = s2 + NewStr() + "Дальность: " + sti(rCn.FireRange);
		s2 = s2 + NewStr() + "Урон: x" + FloatToString(stf(rCn.DamageMultiply), 1);
		s2 = s2 + NewStr() + "Перезарядка: " + sti(GetCannonReloadTime(rCn)) + " сек.";
		s2 = s2 + NewStr() + "Вес: " + sti(rCn.Weight) + " ц.";
		CoopPg_Kv("t2.CannonType", s2);
		CoopPg_Kv("tg.CannonType", GetCannonType(iCT) + "_" + GetCannonCaliber(iCT));
	}
	// the crew (interface\ship.c OnShipScrollChange, interface\interface_utils.c SetCrewExpTable)
	q = GetCrewQuantity(ch);
	CoopPg_Kv("crq", "" + q);
	n = 0;
	if (q > GetOptCrewQuantity(ch) || q < GetMinCrewQuantity(ch)) { n = 1; }
	CoopPg_Kv("crb", "" + n);
	n = 0;
	if (CheckAttribute(ch, "Ship.Crew.Morale")) { n = sti(ch.Ship.Crew.Morale); }
	CoopPg_Kv("mor", "" + n);
	CoopPg_Kv("morn", XI_ConvertString(GetMoraleName(n)));
	CoopPg_ExpRow(ch, 1, "Sailors", q);
	CoopPg_ExpRow(ch, 2, "Cannoners", q);
	CoopPg_ExpRow(ch, 3, "Soldiers", q);
	// the food and the pay: "text|days"
	if (GetCompanionQuantity(pchar) > 1)
	{
		iDays = CalculateFood();
		CoopPg_Kv("fd", "Провианта в эскадре на " + FindRussianDaysString(iDays) + "|" + iDays);
	}
	iDays = CalculateShipFood(ch);
	CoopPg_Kv("fds", "Провианта на корабле на " + FindRussianDaysString(iDays) + "|" + iDays);
	if (CoopEsc_Free(ch)) { CoopPg_Kv("msh", "Содержание корабля: " + NewStr() + FindRussianMoneyString(GetSalaryForShip(ch))); }
	// the hold: "index|good|qty|weight|units|weight of the units" and the description
	n = 1;
	for (i=0; i<GOODS_QUANTITY; i++)
	{
		q = GetCargoGoods(ch, i);
		if (q <= 0) { continue; }
		CoopPg_Kv("gs.g" + n, "" + i + "|" + Goods[i].Name + "|" + q + "|" + GetGoodWeightByType(i, q) + "|" + Goods[i].Units + "|" + Goods[i].Weight);
		CoopPg_Kv("gd.g" + n, CoopPg_GoodDescr(i));
		n++;
	}
}

// the ships of the squadron of the host: "id|ship type|class|line3", id "own" = the ship of this player (the ship of the
// host when his officer has none)
void CoopPg_ShipList(int wID)
{
	int iOwn = CoopPg_Off(wID);
	bool bOwnShip = false;
	ref ch;
	if (iOwn >= 0)
	{
		makeref(ch, Characters[iOwn]);
		if (IsCompanion(ch))
		{
			if (CheckAttribute(ch, "Ship.Type")) { if (sti(ch.Ship.Type) != SHIP_NOTUSED) { bOwnShip = true; } }
		}
	}
	int k = 1;
	int i, iC, iT, wO;
	string sId, s3;
	CoopPg_Kv("sh", "");
	for (i=0; i<COMPANION_MAX; i++)
	{
		iC = GetCompanionIndex(pchar, i);
		if (iC < 0) { continue; }
		makeref(ch, Characters[iC]);
		sId = "" + iC;
		if (iC == iOwn) { sId = "own"; }
		if (iC == sti(pchar.index))
		{
			if (!bOwnShip) { sId = "own"; }
		}
		iT = SHIP_NOTUSED;
		if (CheckAttribute(ch, "Ship.Type")) { iT = sti(ch.Ship.Type); }
		s3 = "";
		wO = CoopEsc_WidOf(iC);
		if (wO >= 0) { s3 = "кооп: " + NSClients[wO].NickName; }
		if (iT == SHIP_NOTUSED) { CoopPg_Kv("sh.c" + k, sId + "|||" + s3); }
		else
		{
			iT = sti(RealShips[iT].basetype);
			CoopPg_Kv("sh.c" + k, sId + "|" + ShipsTypes[iT].Name + "|" + ShipsTypes[iT].Class + "|" + s3);
		}
		k++;
	}
}

// ------------------------------------------------------------------------------------------------
// s58: the officer changed (the exchange of single player, a store, /addexp, a level): his player has it within a second (the
// progress went every 20 s only: the given blade came late, the F2 list had the old level)
// ------------------------------------------------------------------------------------------------
string CoopHost_PrgSig(ref chr)
{
	string s = "" + sti(chr.rank);
	int i;
	string sN;
	for (i=1; i<=21; i++)
	{
		sN = GetSkillNameByIdx(i);
		if (i <= 14)
		{
			if (CheckAttribute(chr, "Skill." + sN)) { s = s + "," + chr.Skill.(sN); }
		}
		else
		{
			if (CheckAttribute(chr, "SPECIAL." + sN)) { s = s + "," + chr.SPECIAL.(sN); }
		}
	}
	if (CheckAttribute(chr, "perks.FreePoints_self")) { s = s + "|" + chr.perks.FreePoints_self; }
	if (CheckAttribute(chr, "perks.FreePoints_ship")) { s = s + "|" + chr.perks.FreePoints_ship; }
	return s;
}

void CoopHost_SyncOff(int wID, int iChar)
{
	ref chr = GetCharacter(iChar);
	string sSig = CoopHost_PrgSig(chr);
	string sWas = "";
	if (CheckAttribute(&NSClients[wID], "Coop.PrgSig")) { sWas = NSClients[wID].Coop.PrgSig; }
	if (sSig != sWas)
	{
		NSClients[wID].Coop.PrgSig = sSig;
		if (sWas != "")
		{
			Trace("COOP s58: the officer " + chr.id + " has changed (rank " + chr.rank + "): his progress goes to " + wID);
			CoopHost_SendProgress(wID);		// the things with it
			return;
		}
	}
	CoopHost_SendItems(wID, chr);		// only when they changed
}

// s67: the list of the things once more after an act of the items window
void CoopHost_ItemsAgain()
{
	int wID = GetEventData();
	if (wID < 0 || wID >= COOP_MAXCLIENTS) { return; }
	int iOff = CoopLand_OffChr(wID);
	if (iOff < 0) { return; }
	ref rC = NetServer_GetClient(wID);
	DeleteAttribute(rC, "Coop.ItSent0");
	DeleteAttribute(rC, "Coop.ItSent1");
	CoopHost_SendItems(wID, GetCharacter(iOff));
}

// s67: the dialogs of the host in the chat of the players (dialog.c Dialog_CoopLater): 0 the answer of the host, 1 the NPC
void CoopHost_DlgEv()
{
	int iK = GetEventData();
	string sWho = GetEventData();
	string sT = GetEventData();
	if (!CoopHost_IsActive()) { return; }
	if (sT == "") { return; }
	if (iCoopDlgW >= 0) { CoopHost_DlgOwnChat(iK, sWho, sT); }		// s78: the host reads what a player says in his name
	int iLen = strlen(sT);
	int iPos = 0;
	int k = 0;
	while (iPos < iLen && k < 6)
	{
		int iEnd = iPos + 199;
		if (iEnd > iLen - 1) { iEnd = iLen - 1; }
		string sPart = strcut(sT, iPos, iEnd);
		if (k == 0) { sPart = "[" + sWho + "] " + sPart; }
		int iSMsg = NMCreate();
		NMAddByte(iSMsg, NC_SAY);
		NMAddByte(iSMsg, NSC_SAY_CHAT);
		NMAddClientID(iSMsg, CH_HOST_ID);
		NMAddString(iSMsg, sPart, 256);
		NetServer_SendMessage(DST_ALL, iSMsg, false);
		NMDelete(iSMsg);
		iPos = iEnd + 1;
		k++;
	}
}

// ================================================================================================
// s68: the dialogs in the name of the host (the switch "Игроки говорят за хоста" of the server window, a test). A player
// presses LMB at the copy of an NPC of the location of the host (net\coop\CoopClient.c NetClient_CoopDlgKey); the dialog
// runs in dialog.c (Dialog_CoopRemote, main segment: called by events, an old save has none) without a window, the texts go
// to the player as the page 9 (NSC_COOP_HPAGE), his choice comes back as the number of the link. One player at a time; the
// host himself does not talk meanwhile. The windows a dialog opens (the store, the crew, the shipyard) open here, for the host
// ================================================================================================
bool CoopHost_DlgOn()
{
	if (!CheckAttribute(&CoopHost, "DlgHost")) { return false; }
	if (sti(CoopHost.DlgHost) != 0) { return true; }
	return false;
}

void CoopHost_DlgPage(int wID, bool bEnd, string sWhy)
{
	if (wID < 0 || wID >= COOP_MAXCLIENTS) { return; }
	if (!sti(NSClients[wID].Use)) { return; }
	int i, n;
	aref arL, arO;
	sCoopPg = "";
	if (bEnd)
	{
		CoopPg_Kv("end", "1");
		CoopPg_Kv("why", sWhy);
	}
	else
	{
		string sT = "";
		if (CheckAttribute(&Dialog, "Text")) { sT = Dialog.Text; }
		CoopPg_Kv("text", sT);
		if (CheckAttribute(CharacterRef, "headModel")) { CoopPg_Kv("head", CharacterRef.headModel); }
		if (CheckAttribute(CharacterRef, "sex")) { CoopPg_Kv("sex", CharacterRef.sex); }
		CoopPg_Kv("name", GetFullName(CharacterRef));
		if (CheckAttribute(&Dialog, "Links"))
		{
			makearef(arL, Dialog.Links);
			n = GetAttributesNum(arL);
			if (n > 16) { n = 16; }
			for (i=0; i<n; i++)
			{
				arO = GetAttributeN(arL, i);
				CoopPg_Kv("l" + i, GetAttributeValue(arO));
			}
		}
	}
	CoopPg_Kv("ok", "1");
	NSClients[wID].Coop.PgBuf = sCoopPg;
	NSClients[wID].Coop.PgPos = 0;
	NSClients[wID].Coop.PgId = CH_DLG_PAGE;
	sCoopPg = "";
}

// dialog.c: iK 0 = not started (sWhy), 1 = the texts now, 2 = the end
void CoopHost_DlgRemote()
{
	int wID = GetEventData();
	int iK = GetEventData();
	string sWhy = GetEventData();
	bCoopDlgAns = true;
	if (iK == 1)
	{
		iCoopDlgAt = Net_GetTickCount();
		CoopHost_DlgPage(wID, false, "");
		return;
	}
	if (iCoopDlgW == wID) { iCoopDlgW = -1; }
	if (iK == 2) { iCoopDlgEndAt = Net_GetTickCount(); bCoopDlgIfTold = false; }
	CoopHost_DlgPage(wID, true, sWhy);
	Trace("COOP s68: remote dialog of " + wID + " ends (" + iK + ") " + sWhy);
}

void CoopHost_DlgReq(int wID, int iAct, int iGen, int iArg)
{
	if (wID < 0 || wID >= COOP_MAXCLIENTS) { return; }
	int iNow = Net_GetTickCount();
	if (iAct == 1 || iAct == 5)		// s73: 5 = the slot of the leader of an own location (CoopSolo_DlgChr)
	{
		if (iAct == 5) { if (CoopSolo_LDlgWant(wID, iGen, iArg)) { return; } }		// s74: an encounter: the leader runs the dialog
		CoopSolo_LDlgStop(wID);
		if (!CoopHost_DlgOn()) { CoopHost_DlgPage(wID, true, "Хост не разрешил говорить за него (галочка при создании сервера)"); return; }
		if (iCoopDlgW >= 0 && iCoopDlgW != wID) { CoopHost_DlgPage(wID, true, "За хоста сейчас говорит " + NSClients[iCoopDlgW].NickName); return; }
		if (iCoopDlgW == wID) { iCoopDlgW = -1; Event("Dialog_CoopRemote", "llll", 3, wID, 0, 0); CoopHost_DlgPage(wID, true, "Прежний разговор закрыт, нажми ещё раз"); return; }		// the old one of him; s87: no new start in the same frame (the dialog segment is unloaded: Invalid function call, dialogRun stuck)
		DeleteAttribute(&NSClients[wID], "Coop.Ps");		// s69
		if (bSeaActive && !bAbordageStarted && !CoopWalk_Is(wID)) { CoopHost_DlgPage(wID, true, "Хост в море"); return; }		// s77: the sailors of his deck talk
		if (IsEntity(&worldMap)) { CoopHost_DlgPage(wID, true, "Хост на карте"); return; }
		int iG = CoopPl_Gen(wID);		// s70: the set of the location of the player (s68 asked the list of a land duel: empty in the coop)
		if (iGen != iG) { CoopHost_DlgPage(wID, true, "Этот человек уже ушёл"); return; }
		int iC = -1;
		if (iAct == 5)
		{
			iC = CoopSolo_DlgChr(wID, iArg);
			if (iC < 0) { CoopHost_DlgPage(wID, true, sCoopSoloWhy); return; }
		}
		else { iC = CoopPl_NpcChr(wID, iArg); }
		if (iC < 0) { CoopHost_DlgPage(wID, true, "Этот человек уже ушёл"); return; }
		int iOff = CoopPg_Off(wID);
		iCoopDlgW = wID;
		iCoopDlgAt = iNow;
		iCoopDlgNpc = iC;
		iCoopDlgGen = iG;
		bCoopDlgAns = false;
		bCoopDlgSolo = CoopSolo_Is(wID);
		if (bCoopDlgSolo) { Characters[iC].CoopSoloTalk = 1; }		// s70: dialog.c talks with a character that is not loaded
		Event("Dialog_CoopRemote", "llll", 1, wID, iC, iOff);
		DeleteAttribute(&Characters[iC], "CoopSoloTalk");
		if (!bCoopDlgAns)		// s87: a script error in the start: dialog.c drops it (act 4) and tells the player
		{
			Event("Dialog_CoopRemote", "llll", 4, wID, 0, 0);
			if (bCoopDlgAns) { return; }
			iCoopDlgW = -1;
			CoopHost_DlgPage(wID, true, "Сохранение хоста старое: нужно «Обновить сохранения» или новая игра");
			Trace("COOP s68: dialog.c of the save has no Dialog_CoopRemote");
			return;
		}
		if (iCoopDlgW == wID) { Log_SetStringToLog(NSClients[wID].NickName + " говорит с " + GetFullName(&Characters[iC]) + " от вашего имени"); }
		return;
	}
	if (CheckAttribute(&NSClients[wID], "Coop.LDlg")) { CoopSolo_LDlgFwd(wID, iAct, iArg); return; }		// s74
	if (wID != iCoopDlgW) { return; }
	iCoopDlgAt = iNow;
	if (CheckAttribute(&NSClients[wID], "Coop.Ps"))		// s69: the crew / the shipyard as steps of the dialog
	{
		if (iAct == 2) { CoopPs_Pick(wID, iArg); }
		if (iAct == 3) { CoopPs_End(wID, ""); }
		return;
	}
	Event("Dialog_CoopRemote", "llll", iAct, wID, iArg, 0);
}

void CoopHost_DlgTick()
{
	int iNow = Net_GetTickCount();
	if (iCoopDlgW >= 0)
	{
		int w = iCoopDlgW;
		string sWhy = "";
		if (!sti(NSClients[w].Use)) { sWhy = "-"; }
		if (bSeaActive && !bAbordageStarted && !CoopWalk_Is(w)) { sWhy = "Хост ушёл в море"; }		// s77
		if (IsEntity(&worldMap)) { sWhy = "Хост на карте"; }
		if (iCoopDlgGen != CoopPl_Gen(w)) { sWhy = "Хост ушёл из локации"; }
		if (iCoopDlgNpc < 0 || iCoopDlgNpc >= TOTAL_CHARACTERS) { sWhy = "-"; }
		else { if (!bCoopDlgSolo && !IsEntity(&Characters[iCoopDlgNpc])) { sWhy = "Собеседник ушёл"; } }
		int iAgo = iNow - iCoopDlgAt;
		if (iAgo > 180000 || iAgo < 0) { sWhy = "Разговор закрыт: 3 минуты без ответа"; }
		if (sWhy != "")
		{
			iCoopDlgW = -1;
			DeleteAttribute(&NSClients[w], "Coop.Ps");		// s69
			Event("Dialog_CoopRemote", "llll", 3, w, 0, 0);
			CoopHost_DlgPage(w, true, sWhy);
			Trace("COOP s68: remote dialog of " + w + " closed: " + sWhy);
		}
	}
	if (iCoopDlgW >= 0) { Event("Dialog_CoopGuard"); }		// s77: the hero of the host stays free while a player talks for him
	CoopShop_Tick(iNow);		// s69
	CoopItw_Tick();		// s77
	CoopSolo_Tick(iNow);		// s70
	if (!bCoopDlgIfTold)		// a window the dialog opened is the host's (the trade / the crew / the shipyard)
	{
		int iEAgo = iNow - iCoopDlgEndAt;
		if (iEAgo > 3000 || iEAgo < 0) { bCoopDlgIfTold = true; return; }
		bool bL = false;
		if (CheckAttribute(&InterfaceStates, "Launched")) { bL = sti(InterfaceStates.Launched); }
		if (bL)
		{
			bCoopDlgIfTold = true;
			CoopHost_ChatSys("Кооп: окно после разговора (торговля, найм...) открылось у хоста");
		}
	}
}

// ================================================================================================
// s69: what a dialog in the name of the host opens is the player's (dialog.c Dialog_CoopRIf -> CoopHost_RemoteIf):
//  - the store of a colony: the page 10 for his window of single player (net\interfaces\CoopStore.c); the deals come as
//    NSC_COOP_REMOTE kind 1 and are done here as interface\store.c does them (the money and the prices of the host, the hold
//    of his own ship when he has one, else the one of the host);
//  - the crew of the tavern and the shipyard: the next steps of his dialog (the page 9 with links, Coop.Ps = the kind,
//    Coop.PsL.l<k> = the action of the link k);
//  - a door (NSC_COOP_REMOTE kind 2): the host goes through it as if he pressed the action there, everybody follows.
// ================================================================================================
int iCoopShopTickAt = 0;
int iCoopSoloGen = 61000;		// s70: the sets of the own locations of the players (the coop sets of the host go up to 60000)
int iCoopSoloOrd = 0;		// s73: the order of coming into an own location (the first one leads it: CoopSolo_Lead)
string sCoopSoloWhy = "";		// s73: why CoopSolo_DlgChr has no person
int iCoopSoloTickAt = 0;
int iCoopSoloAwayAt = 0;		// s90: since when the host is at sea / on the map (0 = he is not)
bool bCoopSoloPopOk = false;		// s79: CoopSolo_Scan of a tavern / a fort: the people there go to the player (CoopPop_LocIs)
bool bCoopDlgSolo = false;		// s70: the dialog of now is in the own location of its player

void CoopHost_RemoteIf()
{
	int wID = GetEventData();
	int iKind = GetEventData();
	int iArg = GetEventData();
	if (wID < 0 || wID >= COOP_MAXCLIENTS) { return; }
	if (!sti(NSClients[wID].Use)) { return; }
	if (!CoopHost_DlgOn()) { return; }
	bool bTaken = false;
	if (iKind == 1) { bTaken = CoopShop_Open(wID, iArg); }
	if (iKind == 2) { bTaken = CoopHire_Open(wID); }
	if (iKind == 3) { bTaken = CoopYard_Open(wID, iArg); }
	if (iKind == 4) { bTaken = CoopItw_Open(wID, iArg); }		// s70; s77: a window, no more steps of the dialog
	if (iKind == 5) { bTaken = CoopCann_Open(wID, iArg); }		// s70
	if (iKind == 6) { bTaken = CoopGerl_Open(wID, iArg); }		// s70
	if (iKind == 8) { bTaken = CoopGame_Open(wID, 1, iArg); }		// s78: cards with a sailor, on the machine of the player
	if (iKind == 9) { bTaken = CoopGame_Open(wID, 2, iArg); }		// s78: dice
	if (bTaken) { InterfaceStates.CoopIfTaken = 1; }
	Trace("COOP s69: the window " + iKind + " (" + iArg + ") of the remote dialog of " + wID + ": taken " + bTaken);
}

void CoopHost_Remote(int wID, int iKind, int iOp, int iArg, int iQ, string sS)
{
	if (wID < 0 || wID >= COOP_MAXCLIENTS) { return; }
	if (iKind == 1) { CoopShop_Op(wID, iOp, iArg, iQ); return; }
	if (iKind == 2) { CoopHost_Door(wID, sS); return; }
	if (iKind == 3) { CoopItw_Op(wID, iOp, iArg, iQ, sS); return; }		// s77
	if (iKind == 4) { CoopGame_Op(wID, iOp, iArg, iQ, sS); return; }		// s78
	if (iKind == 5) { CoopPop_Op(wID, iOp, iArg, sS); return; }		// s78
}

// the ship that trades / hires for the player: his own one (a companion of the host), else the one of the host
int CoopShop_Chr(int wID)
{
	if (CheckAttribute(&NSClients[wID], "Coop.StoreShip"))		// s77: the ship of the squadron the player has chosen in the store window
	{
		int iSel = CoopShop_SlotChr(sti(NSClients[wID].Coop.StoreShip));
		if (iSel >= 0) { return iSel; }
	}
	int iOff = CoopPg_Off(wID);
	if (iOff >= 0)
	{
		if (IsCompanion(&Characters[iOff]))
		{
			if (CheckAttribute(&Characters[iOff], "Ship.Type"))
			{
				if (sti(Characters[iOff].Ship.Type) != SHIP_NOTUSED) { return iOff; }
			}
		}
	}
	return nMainCharacterIndex;
}

bool CoopShop_Open(int wID, int iStore)
{
	if (iStore < 0 || iStore >= STORE_QUANTITY) { return false; }
	ref rS;
	makeref(rS, Stores[iStore]);
	if (!CheckAttribute(rS, "Colony")) { return false; }
	DeleteAttribute(&NSClients[wID], "Coop.StoreCap");
	DeleteAttribute(&NSClients[wID], "Coop.StoreShip");		// s77
	int iCapS = -1;
	if (rS.Colony == "none")		// s70: the trade with a captain at sea (dialogs\Capitans_dialog.c Trade_2: pchar.shiptrade.character)
	{
		if (!CheckAttribute(pchar, "shiptrade.character")) { return false; }
		iCapS = GetCharacterIndex(pchar.shiptrade.character);
		if (iCapS < 0) { return false; }
		NSClients[wID].Coop.StoreCap = iCapS;
	}
	SetQuestGoodsToStore(rS);
	if (CheckAttribute(pchar, "PriceList.StoreManIdx"))		// the price list of the colony, as the store window does at its exit
	{
		SetPriceListByStoreMan(&Colonies[sti(pchar.PriceList.StoreManIdx)]);
		DeleteAttribute(pchar, "PriceList.StoreManIdx");
	}
	NSClients[wID].Coop.Store = iStore;
	NSClients[wID].Coop.StoreGen = CoopPl_Gen(wID);
	CoopShop_Page(wID, "");
	Log_SetStringToLog(NSClients[wID].NickName + " торгует в магазине от вашего имени");
	return true;
}

void CoopShop_Page(int wID, string sMsg)
{
	if (!CheckAttribute(&NSClients[wID], "Coop.Store")) { return; }
	int iS = sti(NSClients[wID].Coop.Store);
	ref rS;
	makeref(rS, Stores[iS]);
	int iC = CoopShop_Chr(wID);
	ref rC;
	makeref(rC, Characters[iC]);
	int i, n, iSq, iTq, iTT, iPB, iPS, iCap;
	string sGood, sQ;
	sCoopPg = "";
	CoopPg_Kv("col", rS.Colony);
	CoopShop_CapKv(wID);		// s70
	CoopPg_Kv("money", "" + sti(pchar.money));
	sQ = "";
	if (CheckAttribute(rC, "Ship.Name")) { sQ = rC.Ship.Name; }
	CoopPg_Kv("ship", sQ);
	if (CheckAttribute(rC, "FaceId")) { CoopPg_Kv("face", "" + rC.FaceId); }
	iCap = 0;
	if (sti(rC.Ship.Type) != SHIP_NOTUSED) { iCap = sti(RealShips[sti(rC.Ship.Type)].Capacity); }
	CoopPg_Kv("cap", "" + iCap);
	CoopPg_Kv("load", "" + makeint(GetCargoLoad(rC) + 0.4));
	CoopShop_ShipsKv(iC);		// s77
	CoopPg_Kv("msg", sMsg);
	n = 1;
	for (i=0; i<GOODS_QUANTITY; i++)
	{
		sGood = Goods[i].name;
		if (!CheckAttribute(rS, "Goods." + sGood + ".TradeType")) { continue; }
		iTT = sti(rS.Goods.(sGood).TradeType);
		if (iTT == TRADE_TYPE_CANNONS) { continue; }
		iSq = GetCargoGoods(rC, i);
		iTq = CoopShop_StoreQ(wID, rS, i);
		if (iTq < 0) { iTq = 0; }
		if (iSq == 0 && iTq == 0) { continue; }
		iPB = CoopShop_PB(wID, rS, i, iTT);
		iPS = 0;
		if (iTT != TRADE_TYPE_CONTRABAND) { iPS = CoopShop_PS(wID, rS, i); }
		sQ = "0";
		if (CheckAttribute(rC, "Ship.Cargo.Goods." + sGood + ".isquest")) { sQ = "1"; }
		CoopPg_Kv("g" + n, "" + i + "|" + sGood + "|" + iSq + "|" + iTq + "|" + iPB + "|" + iPS + "|" + iTT + "|" + Goods[i].Units + "|" + Goods[i].Weight + "|" + sQ);
		n++;
	}
	CoopPg_Kv("ok", "1");
	NSClients[wID].Coop.PgBuf = sCoopPg;
	NSClients[wID].Coop.PgPos = 0;
	NSClients[wID].Coop.PgId = CH_STORE_PAGE;
	sCoopPg = "";
}

void CoopShop_End(int wID, string sWhy)
{
	DeleteAttribute(&NSClients[wID], "Coop.Store");
	DeleteAttribute(&NSClients[wID], "Coop.StoreShip");		// s77
	sCoopPg = "";
	CoopPg_Kv("end", "1");
	CoopPg_Kv("msg", sWhy);
	CoopPg_Kv("ok", "1");
	NSClients[wID].Coop.PgBuf = sCoopPg;
	NSClients[wID].Coop.PgPos = 0;
	NSClients[wID].Coop.PgId = CH_STORE_PAGE;
	sCoopPg = "";
}

// the store closes when the host leaves the location (twice a second)
void CoopShop_Tick(int iNow)
{
	int iAgo = iNow - iCoopShopTickAt;
	if (iAgo >= 0 && iAgo < 500) { return; }
	iCoopShopTickAt = iNow;
	string sWhy;
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CheckAttribute(&NSClients[i], "Coop.Store")) { continue; }
		sWhy = "";
		if (!sti(NSClients[i].Use)) { DeleteAttribute(&NSClients[i], "Coop.Store"); continue; }
		if (bSeaActive && !bAbordageStarted) { sWhy = "Хост ушёл в море"; }
		if (IsEntity(&worldMap)) { sWhy = "Хост на карте"; }
		if (CheckAttribute(&NSClients[i], "Coop.StoreGen")) { if (sti(NSClients[i].Coop.StoreGen) != CoopPl_Gen(i)) { sWhy = "Хост ушёл из локации"; } }
		if (sWhy != "") { CoopShop_End(i, sWhy); }
	}
}

// the goods into / out of the hold (interface\store.c CoopAddG_store / CoopRemG_store: the hold of a coop officer directly)
void CoopShop_AddG(ref rG, int iG, int iQ)
{
	if (!CheckAttribute(rG, "CoopOfficer")) { AddCharacterGoods(rG, iG, iQ); return; }
	string sGG = Goods[iG].name;
	int iHave = 0;
	if (CheckAttribute(rG, "Ship.Cargo.Goods." + sGG)) { iHave = sti(rG.Ship.Cargo.Goods.(sGG)); }
	rG.Ship.Cargo.Goods.(sGG) = iHave + iQ;
	RecalculateCargoLoad(rG);
}

void CoopShop_RemG(ref rG, int iG, int iQ)
{
	if (!CheckAttribute(rG, "CoopOfficer")) { RemoveCharacterGoods(rG, iG, iQ); return; }
	RemoveCharacterGoodsSelf(rG, iG, iQ);
}

// op 1 buy, 2 sell iQ pieces of the good iG; 3 the window is closed; 4 the page again
void CoopShop_Op(int wID, int iOp, int iG, int iQ)
{
	if (!CheckAttribute(&NSClients[wID], "Coop.Store")) { if (iOp != 3) { CoopShop_End(wID, "Магазин закрыт"); } return; }
	if (iOp == 3) { DeleteAttribute(&NSClients[wID], "Coop.Store"); DeleteAttribute(&NSClients[wID], "Coop.StoreShip"); return; }
	if (iOp == 5) { CoopShop_ShipSel(wID, iG); return; }		// s77: another ship of the squadron
	if (iOp != 1 && iOp != 2) { CoopShop_Page(wID, ""); return; }
	if (iG < 0 || iG >= GOODS_QUANTITY || iQ <= 0) { CoopShop_Page(wID, "Неверная сделка"); return; }
	int iS = sti(NSClients[wID].Coop.Store);
	ref rS;
	makeref(rS, Stores[iS]);
	int iC = CoopShop_Chr(wID);
	ref rC;
	makeref(rC, Characters[iC]);
	string sGood = Goods[iG].name;
	if (!CheckAttribute(rS, "Goods." + sGood + ".TradeType")) { CoopShop_Page(wID, "Этого товара здесь нет"); return; }
	int iTT = sti(rS.Goods.(sGood).TradeType);
	int iUnits = sti(Goods[iG].Units);
	if (iUnits < 1) { iUnits = 1; }
	int iShipQ = GetCargoGoods(rC, iG);
	int iStoreQ = CoopShop_StoreQ(wID, rS, iG);
	if (iStoreQ < 0) { iStoreQ = 0; }
	int iPrice, iMoney, iFree;
	string sMsg = "";
	if (iOp == 1)
	{
		if (iTT == TRADE_TYPE_CANNONS) { iQ = 0; }
		if (iQ > iStoreQ) { iQ = iStoreQ; }
		iFree = GetGoodQuantityByWeight(iG, GetCargoFreeSpace(rC));
		if (iFree < 0) { iFree = 0; }
		if (iQ > iFree) { iQ = iFree; }
		iPrice = CoopShop_PB(wID, rS, iG, iTT);
		if (iPrice <= 0) { if (CoopShop_Cap(wID) >= 0) { iQ = 0; } }		// s70: no ammunition from a captain (store.c)
		if (iPrice > 0)
		{
			if (makeint(iPrice * stf(iQ) / iUnits + 0.5) > sti(pchar.money)) { iQ = makeint(stf(pchar.money) * iUnits / iPrice); }
		}
		if (iQ <= 0) { CoopShop_Page(wID, "Купить нельзя: нет денег, места в трюме или товара"); return; }
		CoopShop_StoreSet(wID, rS, iG, iStoreQ, -iQ);
		CoopShop_AddG(rC, iG, iQ);
		iMoney = makeint(iPrice * stf(iQ) / iUnits + 0.5);
		pchar.money = sti(pchar.money) - iMoney;
		Statistic_AddValue(pchar, "Money_spend", iMoney);
		AddCharacterExpToSkill(pchar, "Commerce", iMoney / 800.0);
		WaitDate("", 0, 0, 0, 0, 15);
		sMsg = "Куплено: " + XI_ConvertString(sGood) + " " + iQ + " шт. за " + iMoney;
	}
	else
	{
		if (iTT == TRADE_TYPE_CONTRABAND) { iQ = 0; }
		if (iQ > iShipQ) { iQ = iShipQ; }
		iQ = CoopShop_CapRoom(wID, iG, iQ);		// s70: the hold of the captain
		if (iQ <= 0) { CoopShop_Page(wID, "Продать нельзя"); return; }
		iPrice = CoopShop_PS(wID, rS, iG);
		CoopShop_StoreSet(wID, rS, iG, iStoreQ, iQ);
		CoopShop_RemG(rC, iG, iQ);
		iMoney = makeint(iPrice * stf(iQ) / iUnits + 0.5);
		pchar.money = sti(pchar.money) + iMoney;
		Statistic_AddValue(pchar, "Money_get", iMoney);
		AddCharacterExpToSkill(pchar, "Commerce", iMoney / 1600.0);
		WaitDate("", 0, 0, 0, 0, 15);
		sMsg = "Продано: " + XI_ConvertString(sGood) + " " + iQ + " шт. за " + iMoney;
	}
	Log_SetStringToLog(NSClients[wID].NickName + ": " + sMsg);
	Trace("COOP s69: store deal of " + wID + ": " + sMsg);
	CoopShop_Page(wID, sMsg);
}

// ------------------------------------------------------------------------------------------------ the steps of the dialog
void CoopPs_Start(int wID, string sKind)
{
	DeleteAttribute(&NSClients[wID], "Coop.Ps");
	NSClients[wID].Coop.Ps = sKind;
	NSClients[wID].Coop.Ps.n = 0;
}

void CoopPs_Clear(int wID)
{
	DeleteAttribute(&NSClients[wID], "Coop.Ps.L");
	DeleteAttribute(&NSClients[wID], "Coop.Ps.T");
	NSClients[wID].Coop.Ps.n = 0;
}

void CoopPs_Link(int wID, string sLabel, string sAct)
{
	int n = sti(NSClients[wID].Coop.Ps.n);
	if (n >= 16) { return; }
	string sK = "l" + n;
	NSClients[wID].Coop.Ps.L.(sK) = sAct;
	NSClients[wID].Coop.Ps.T.(sK) = sLabel;
	NSClients[wID].Coop.Ps.n = n + 1;
}

// the page 9 (the dialog window of the player) with the text and the links of now
void CoopPs_Send(int wID, string sText)
{
	int k, n;
	string sK;
	sCoopPg = "";
	CoopPg_Kv("text", sText);
	if (iCoopDlgNpc >= 0 && iCoopDlgNpc < TOTAL_CHARACTERS)
	{
		if (CheckAttribute(&Characters[iCoopDlgNpc], "headModel")) { CoopPg_Kv("head", Characters[iCoopDlgNpc].headModel); }
		if (CheckAttribute(&Characters[iCoopDlgNpc], "sex")) { CoopPg_Kv("sex", Characters[iCoopDlgNpc].sex); }
	}
	n = sti(NSClients[wID].Coop.Ps.n);
	for (k=0; k<n; k++)
	{
		sK = "l" + k;
		CoopPg_Kv(sK, NSClients[wID].Coop.Ps.T.(sK));
	}
	CoopPg_Kv("ok", "1");
	NSClients[wID].Coop.PgBuf = sCoopPg;
	NSClients[wID].Coop.PgPos = 0;
	NSClients[wID].Coop.PgId = CH_DLG_PAGE;
	sCoopPg = "";
	iCoopDlgW = wID;
	iCoopDlgAt = Net_GetTickCount();
}

void CoopPs_End(int wID, string sWhy)
{
	DeleteAttribute(&NSClients[wID], "Coop.Ps");
	if (iCoopDlgW == wID) { iCoopDlgW = -1; }
	CoopHost_DlgPage(wID, true, sWhy);
}

void CoopPs_Pick(int wID, int k)
{
	string sK = "l" + k;
	if (!CheckAttribute(&NSClients[wID], "Coop.Ps.L." + sK)) { return; }
	string sAct = NSClients[wID].Coop.Ps.L.(sK);
	if (sAct == "end") { CoopPs_End(wID, ""); return; }
	string sKind = NSClients[wID].Coop.Ps;
	if (sKind == "hire") { CoopHire_Act(wID, sAct); return; }
	if (sKind == "yard") { CoopYard_Act(wID, sAct); return; }
	if (sKind == "itm") { CoopItm_Act(wID, sAct); return; }		// s70
	if (sKind == "cann") { CoopCann_Act(wID, sAct); return; }		// s70
	if (sKind == "gerl") { CoopGerl_Act(wID, sAct); return; }		// s70
}

// ------------------------------------------------------------------------------------------------ the crew of the tavern
// interface\hirecrew.c: the sailors of the town (its colony character) to the ship of the player (his own one, else the
// ship of the host), the money of the host
bool CoopHire_Open(int wID)
{
	int iHL = FindLocation(CoopPl_Loc(wID));		// s70: the location of the player (his own one too)
	if (iHL < 0) { return false; }
	if (!CheckAttribute(&Locations[iHL], "fastreload")) { return false; }
	int iCol = FindColony(Locations[iHL].fastreload);
	if (iCol < 0) { return false; }
	CoopPs_Start(wID, "hire");
	NSClients[wID].Coop.Ps.col = iCol;
	CoopHire_Page(wID, "");
	Log_SetStringToLog(NSClients[wID].NickName + " нанимает матросов от вашего имени");
	return true;
}

void CoopHire_Page(int wID, string sMsg)
{
	ref rT = GetColonyByIndex(sti(NSClients[wID].Coop.Ps.col));
	int iC = CoopShop_Chr(wID);
	ref rC;
	makeref(rC, Characters[iC]);
	string sT = "";
	if (sMsg != "") { sT = sMsg + ". "; }
	sT = sT + "Найм матросов (за хоста). В таверне: " + GetCrewQuantity(rT) + ", один стоит " + GetCrewPriceForTavern(rT.id) + ". ";
	if (sti(rC.Ship.Type) == SHIP_NOTUSED) { sT = sT + "Корабля нет."; }
	else
	{
		string sShn = "";
		if (CheckAttribute(rC, "Ship.Name")) { sShn = rC.Ship.Name; }
		sT = sT + "Корабль «" + sShn + "»: команда " + GetCrewQuantity(rC) + " (мин. " + GetMinCrewQuantity(rC) + ", норма " + GetOptCrewQuantity(rC) + ", макс. " + GetMaxCrewQuantity(rC) + "). ";
	}
	sT = sT + "Деньги хоста: " + sti(pchar.money) + ".";
	CoopPs_Clear(wID);
	CoopPs_Link(wID, "Нанять 10 матросов", "h10");
	CoopPs_Link(wID, "Нанять 50 матросов", "h50");
	CoopPs_Link(wID, "Нанять до нормы", "hopt");
	CoopPs_Link(wID, "Нанять до максимума", "hmax");
	CoopPs_Link(wID, "Уволить 10 матросов", "f10");
	CoopPs_Link(wID, "Хватит, спасибо", "end");
	CoopPs_Send(wID, sT);
}

void CoopHire_Act(int wID, string sAct)
{
	ref rT = GetColonyByIndex(sti(NSClients[wID].Coop.Ps.col));
	int iC = CoopShop_Chr(wID);
	ref rC;
	makeref(rC, Characters[iC]);
	if (sti(rC.Ship.Type) == SHIP_NOTUSED) { CoopHire_Page(wID, "Нет корабля"); return; }
	int iCur = GetCrewQuantity(rC);
	int q = 0;
	if (sAct == "h10") { q = 10; }
	if (sAct == "h50") { q = 50; }
	if (sAct == "hopt") { q = GetOptCrewQuantity(rC) - iCur; }
	if (sAct == "hmax") { q = GetMaxCrewQuantity(rC) - iCur; }
	if (sAct == "f10") { q = -10; }
	string sMsg = CoopHire_Do(rC, rT, q);
	Log_SetStringToLog(NSClients[wID].NickName + ": " + sMsg);
	CoopHire_Page(wID, sMsg);
}

// interface\hirecrew.c ChangeQTY_EDIT + TransactionOK: q > 0 hire, q < 0 fire
string CoopHire_Do(ref rC, ref rT, int q)
{
	int iPrice = GetCrewPriceForTavern(rT.id);
	int iCur = GetCrewQuantity(rC);
	int iTown = GetCrewQuantity(rT);
	float fQty;
	if (q > 0)
	{
		if (q > iTown) { q = iTown; }
		if (q > GetMaxCrewQuantity(rC) - iCur) { q = GetMaxCrewQuantity(rC) - iCur; }
		if (iPrice > 0) { if (iPrice * q > sti(pchar.money)) { q = sti(pchar.money) / iPrice; } }
		int iSpace = GetCargoFreeSpace(rC);
		if (iSpace <= 0) { q = 0; }
		if (q > iSpace) { q = iSpace; }
		if (q <= 0) { return "Нанять нельзя: нет людей, денег, места или команда полная"; }
		fQty = stf(iCur + q);
		rC.Ship.Crew.Exp.Sailors = (stf(rC.Ship.Crew.Exp.Sailors) * iCur + stf(rT.Ship.Crew.Exp.Sailors) * q) / fQty;
		rC.Ship.Crew.Exp.Cannoners = (stf(rC.Ship.Crew.Exp.Cannoners) * iCur + stf(rT.Ship.Crew.Exp.Cannoners) * q) / fQty;
		rC.Ship.Crew.Exp.Soldiers = (stf(rC.Ship.Crew.Exp.Soldiers) * iCur + stf(rT.Ship.Crew.Exp.Soldiers) * q) / fQty;
		rC.Ship.Crew.Morale = (stf(rC.Ship.Crew.Morale) * iCur + stf(rT.Ship.Crew.Morale) * q) / fQty;
		SetCrewQuantity(rC, iCur + q);
		rT.Ship.Crew.Quantity = iTown - q;
		pchar.money = sti(pchar.money) - iPrice * q;
		Statistic_AddValue(pchar, "Money", iPrice * q);
		RecalculateCargoLoad(rC);
		return "Нанято " + q + " матросов за " + (iPrice * q);
	}
	if (q < 0)
	{
		q = -q;
		if (q > iCur) { q = iCur; }
		if (q <= 0) { return "Увольнять некого"; }
		fQty = stf(iTown + q);
		rT.Ship.Crew.Exp.Sailors = (stf(rT.Ship.Crew.Exp.Sailors) * iTown + stf(rC.Ship.Crew.Exp.Sailors) * q) / fQty;
		rT.Ship.Crew.Exp.Cannoners = (stf(rT.Ship.Crew.Exp.Cannoners) * iTown + stf(rC.Ship.Crew.Exp.Cannoners) * q) / fQty;
		rT.Ship.Crew.Exp.Soldiers = (stf(rT.Ship.Crew.Exp.Soldiers) * iTown + stf(rC.Ship.Crew.Exp.Soldiers) * q) / fQty;
		rT.Ship.Crew.Morale = (stf(rT.Ship.Crew.Morale) * iTown + stf(rC.Ship.Crew.Morale) * q) / fQty;
		SetCrewQuantity(rC, iCur - q);
		rT.Ship.Crew.Quantity = iTown + q;
		RecalculateCargoLoad(rC);
		return "Уволено " + q + " матросов";
	}
	return "Ничего не сделано";
}

// ------------------------------------------------------------------------------------------------ the shipyard
// interface\shipyard.c DoBuyShip / DoSellShip for the officer of the player: a ship bought is his (the old one goes to the
// shipyard and is paid back); without a ship he becomes a captain of the squadron of the host. The money of the host.
bool CoopYard_Open(int wID, int iNpc)
{
	if (iNpc < 0 || iNpc >= TOTAL_CHARACTERS) { return false; }
	if (CoopPg_Off(wID) < 0) { return false; }
	ref rY;
	makeref(rY, Characters[iNpc]);
	SetShipyardStore(rY);
	CoopPs_Start(wID, "yard");
	NSClients[wID].Coop.Ps.npc = iNpc;
	NSClients[wID].Coop.Ps.pg = 0;
	CoopYard_Page(wID, "");
	Log_SetStringToLog(NSClients[wID].NickName + " на верфи от вашего имени");
	return true;
}

bool CoopYard_Has(ref rO)
{
	if (!IsCompanion(rO)) { return false; }
	if (!CheckAttribute(rO, "Ship.Type")) { return false; }
	if (sti(rO.Ship.Type) == SHIP_NOTUSED) { return false; }
	return true;
}

void CoopYard_Page(int wID, string sMsg)
{
	ref rY;
	makeref(rY, Characters[sti(NSClients[wID].Coop.Ps.npc)]);
	int iOff = CoopPg_Off(wID);
	if (iOff < 0) { CoopPs_End(wID, "Нет вашего офицера"); return; }
	ref rO;
	makeref(rO, Characters[iOff]);
	bool bHas = CoopYard_Has(rO);
	int iSell = 0;
	ref rB;
	string sT = "";
	if (sMsg != "") { sT = sMsg + ". "; }
	sT = sT + "Верфь (за хоста). Деньги хоста: " + sti(pchar.money) + ". ";
	if (bHas)
	{
		iSell = GetShipSellPrice(rO, rY);
		makeref(rB, RealShips[sti(rO.Ship.Type)]);
		string sOn = "";
		if (CheckAttribute(rO, "Ship.Name")) { sOn = rO.Ship.Name; }
		sT = sT + "Ваш корабль: " + XI_ConvertString(rB.BaseName) + " «" + sOn + "», при покупке нового он уходит на верфь за " + iSell + ".";
	}
	else { sT = sT + "У вас нет корабля: купленный станет вашим, вы будете его капитаном."; }
	CoopPs_Clear(wID);
	aref arD, arI;
	makearef(arD, rY.shipyard);
	int n = GetAttributesNum(arD);
	int iPg = sti(NSClients[wID].Coop.Ps.pg);
	if (iPg * 10 >= n) { iPg = 0; NSClients[wID].Coop.Ps.pg = 0; }
	int i, iType, iPrice;
	string sAttr, sSn;
	for (i=iPg*10; i<n && i<iPg*10+10; i++)
	{
		arI = GetAttributeN(arD, i);
		sAttr = GetAttributeName(arI);
		FillShipyardShip(rY, sAttr);
		iType = sti(rY.Ship.Type);
		makeref(rB, RealShips[iType]);
		iPrice = GetShipBuyPrice(iType, rY);
		sSn = "";
		if (CheckAttribute(rY, "Ship.Name")) { sSn = rY.Ship.Name; }
		CoopPs_Link(wID, "Купить: " + XI_ConvertString(rB.BaseName) + " «" + sSn + "», класс " + rB.Class + ", орудий " + rB.CannonsQuantity + ", трюм " + GetCargoMaxSpace(rY) + " - " + iPrice, "b:" + sAttr);
	}
	CoopYard_RepLinks(wID, rY);		// s70
	if (n > 10) { CoopPs_Link(wID, "Другие корабли верфи...", "next"); }
	if (bHas) { CoopPs_Link(wID, "Продать мой корабль (+" + iSell + ")", "sell"); }
	CoopPs_Link(wID, "Хватит, спасибо", "end");
	CoopPs_Send(wID, sT);
}

void CoopYard_Act(int wID, string sAct)
{
	if (sAct == "next") { NSClients[wID].Coop.Ps.pg = sti(NSClients[wID].Coop.Ps.pg) + 1; CoopYard_Page(wID, ""); return; }
	if (sAct == "rep0" || sAct == "rep1") { CoopYard_RepAct(wID, sAct); return; }		// s70
	string sMsg = "";
	if (sAct == "sell") { sMsg = CoopYard_Sell(wID); }
	if (strlen(sAct) > 2)
	{
		if (strcut(sAct, 0, 1) == "b:") { sMsg = CoopYard_Buy(wID, strcut(sAct, 2, strlen(sAct) - 1)); }
	}
	if (sMsg != "") { Log_SetStringToLog(NSClients[wID].NickName + ": " + sMsg); }
	CoopYard_Page(wID, sMsg);
}

// interface\shipyard.c AddShip2Shipyard: the old ship into the list of the shipyard, its cargo and crew kept for the new one
void CoopYard_AddShip(ref rY, ref rO)
{
	aref arTo, arFrom, arD, arI;
	int iShip = sti(rO.Ship.Type);
	RealShips[iShip].StoreShip = true;
	RealShips[iShip].Stolen = 0;
	makearef(arD, rY.shipyard);
	int iNum = GetAttributesNum(arD);
	string sAttr = "ship1";
	if (iNum > 0) { arI = GetAttributeN(arD, iNum - 1); sAttr = GetAttributeName(arI) + "2"; }
	DeleteAttribute(rY, "Ship");
	rY.Ship = "";
	makearef(arTo, rY.Ship);
	makearef(arFrom, rO.Ship);
	CopyAttributes(arTo, arFrom);
	SetCrewQuantity(rY, 0);
	DeleteAttribute(rY, "Ship.Cargo");
	SetGoodsInitNull(rY);
	RecalculateCargoLoad(rY);
	FillShipyardShipBack(rY, sAttr);
	DeleteAttribute(rY, "BakCargo");
	DeleteAttribute(rY, "BakCrew");
	rY.BakCargo = "";
	makearef(arTo, rY.BakCargo);
	makearef(arFrom, rO.Ship.Cargo);
	CopyAttributes(arTo, arFrom);
	rY.BakCrew = "";
	makearef(arTo, rY.BakCrew);
	makearef(arFrom, rO.Ship.Crew);
	CopyAttributes(arTo, arFrom);
}

string CoopYard_Sell(int wID)
{
	ref rY;
	makeref(rY, Characters[sti(NSClients[wID].Coop.Ps.npc)]);
	int iOff = CoopPg_Off(wID);
	if (iOff < 0) { return "Нет вашего офицера"; }
	ref rO;
	makeref(rO, Characters[iOff]);
	if (!CoopYard_Has(rO)) { return "У вас нет корабля"; }
	int iSell = GetShipSellPrice(rO, rY);
	AddMoneyToCharacter(pchar, iSell);
	AddCharacterExpToSkill(pchar, "Commerce", iSell / 1600.0);
	WaitDate("", 0, 0, 0, 0, 30);
	Statistic_AddValue(pchar, "SellShip", 1);
	DeleteAttribute(rO, "ship.sails");
	DeleteAttribute(rO, "ship.blots");
	DeleteAttribute(rO, "ship.masts");
	CoopYard_AddShip(rY, rO);
	DeleteAttribute(rY, "BakCargo");		// the cargo and the crew of a ship sold go with it, as in single player
	DeleteAttribute(rY, "BakCrew");
	rO.Ship.Type = SHIP_NOTUSED;
	RemoveCharacterCompanion(pchar, rO);
	AddPassenger(pchar, rO, false);
	Trace("COOP s69: shipyard: " + wID + " sold his ship for " + iSell);
	return "Корабль продан за " + iSell;
}

string CoopYard_Buy(int wID, string sShipId)
{
	ref rY;
	makeref(rY, Characters[sti(NSClients[wID].Coop.Ps.npc)]);
	if (!CheckAttribute(rY, "shipyard." + sShipId)) { return "Этого корабля уже нет"; }
	int iOff = CoopPg_Off(wID);
	if (iOff < 0) { return "Нет вашего офицера"; }
	ref rO;
	makeref(rO, Characters[iOff]);
	bool bHas = CoopYard_Has(rO);
	aref arTo, arFrom;
	FillShipyardShip(rY, sShipId);
	int iBuy = GetShipBuyPrice(sti(rY.Ship.Type), rY);
	int iSell = 0;
	if (bHas) { iSell = GetShipSellPrice(rO, rY); }
	if (sti(pchar.money) + iSell < iBuy) { return "Не хватает денег: нужно " + iBuy; }
	DeleteAttribute(rY, "BakCargo");
	DeleteAttribute(rY, "BakCrew");
	if (bHas)		// interface\shipyard.c DoSellShip(false)
	{
		AddMoneyToCharacter(pchar, iSell);
		AddCharacterExpToSkill(pchar, "Commerce", iSell / 1600.0);
		Statistic_AddValue(pchar, "SellShip", 1);
		DeleteAttribute(rO, "ship.sails");
		DeleteAttribute(rO, "ship.blots");
		DeleteAttribute(rO, "ship.masts");
		CoopYard_AddShip(rY, rO);
		rO.Ship.Type = SHIP_NOTUSED;
	}
	else		// interface\shipyard.c AcceptAddOfficer: the officer becomes a captain
	{
		DeleteAttribute(rO, "ship");
		rO.Ship.Type = SHIP_NOTUSED;
		CheckForReleaseOfficer(iOff);
		RemovePassenger(pchar, rO);
		SetCompanionIndex(pchar, -1, iOff);
	}
	AddMoneyToCharacter(pchar, -iBuy);
	AddCharacterExpToSkill(pchar, "Commerce", iBuy / 700.0);
	WaitDate("", 0, 0, 0, 0, 30);
	Statistic_AddValue(pchar, "BuyShip", 1);
	FillShipyardShip(rY, sShipId);
	DeleteAttribute(rO, "Ship");
	rO.Ship = "";
	makearef(arTo, rO.Ship);
	makearef(arFrom, rY.Ship);
	CopyAttributes(arTo, arFrom);
	DeleteAttribute(rY, "shipyard." + sShipId);
	DeleteAttribute(&RealShips[sti(rO.Ship.Type)], "StoreShip");
	if (CheckAttribute(rY, "BakCargo"))		// the cargo and the crew of the old ship
	{
		DeleteAttribute(rO, "Ship.Cargo");
		DeleteAttribute(rO, "Ship.Crew");
		rO.Ship.Cargo = "";
		makearef(arTo, rO.Ship.Cargo);
		makearef(arFrom, rY.BakCargo);
		CopyAttributes(arTo, arFrom);
		rO.Ship.Crew = "";
		makearef(arTo, rO.Ship.Crew);
		makearef(arFrom, rY.BakCrew);
		CopyAttributes(arTo, arFrom);
		AddCharacterCrew(rO, 0);
		RecalculateCargoLoad(rO);
	}
	string sNm = "";
	if (CheckAttribute(rO, "Ship.Name")) { sNm = rO.Ship.Name; }
	Trace("COOP s69: shipyard: " + wID + " bought " + sShipId + " for " + iBuy + " (old one " + iSell + ")");
	return "Куплен корабль «" + sNm + "» за " + iBuy;
}

// ------------------------------------------------------------------------------------------------ the doors
// LMB of a player at a reload locator (net\coop\CoopClient.c NetClient_CoopDoorKey): "location|locator". The host goes
// through it (characters\characters_events.c chrCharacterKeys), the players follow him as always
void CoopHost_Door(int wID, string sS)
{
	if (!CoopHost_DlgOn() && !CoopWalk_Is(wID)) { return; }		// s76: the walker of the ship goes through its doors any way
	string sNick = NSClients[wID].NickName;
	bool bSolo = CoopSolo_Is(wID);
	int iLen = strlen(sS);
	int iBar = findSubStr(sS, "|", 0);
	if (iBar < 1 || iBar >= iLen - 1) { return; }
	string sLoc = strcut(sS, 0, iBar - 1);
	string sLct = strcut(sS, iBar + 1, iLen - 1);
	string sWhy = "";
	if (bSeaActive && !bAbordageStarted) { if (!CoopWalk_Is(wID)) { sWhy = "хост в море"; } }		// s75: a walker of his ship goes on
	if (IsEntity(&worldMap)) { sWhy = "хост на карте"; }
	if (sWhy == "" && bSolo && CoopPl_Loc(wID) != sLoc)		// s78: out of step: he is with the host in fact
	{
		if (CoopLand_HostReady()) { if (pchar.location == sLoc) { CoopSolo_Leave(wID, "", true); bSolo = false; Trace("COOP s78: " + sNick + " was with the host in fact"); } }
	}
	if (sWhy == "") { if (CoopPl_Loc(wID) != sLoc) { sWhy = "-"; } }
	int iFrom = FindLocation(sLoc);
	if (sWhy == "") { if (iFrom < 0) { sWhy = "-"; } }
	aref arRl, arO;
	int iFound = -1;
	int i, n;
	if (sWhy == "")
	{
		if (!CheckAttribute(&Locations[iFrom], "reload")) { sWhy = "эта дверь никуда не ведёт"; }
		else
		{
			makearef(arRl, Locations[iFrom].reload);
			n = GetAttributesNum(arRl);
			for (i=0; i<n; i++)
			{
				arO = GetAttributeN(arRl, i);
				if (!CheckAttribute(arO, "name")) { continue; }
				if (arO.name == sLct) { iFound = i; break; }
			}
			if (iFound < 0) { sWhy = "эта дверь никуда не ведёт"; }
		}
	}
	if (sWhy == "") { if (!chrCheckReload(&Locations[iFrom], sLct)) { sWhy = "дверь закрыта"; } }
	string sGo = "";
	string sEm = "";
	int iTo = -1;
	if (sWhy == "")
	{
		arO = GetAttributeN(arRl, iFound);
		if (CheckAttribute(arO, "go")) { sGo = arO.go; }
		if (CheckAttribute(arO, "emerge")) { sEm = arO.emerge; }
		iTo = FindLocation(sGo);
	}
	// s70: a location behind the door: the player goes there alone (the host stays where he is)
	if (sWhy == "" && iTo >= 0)
	{
		bool bShipGo = false;		// s78: the host in his cabin: the player goes through the ship alone (deck, hold, gun deck)
		if (bCabinStarted)
		{
			if (CheckAttribute(&Locations[iTo], "boarding")) { if (Locations[iTo].boarding == "true") { bShipGo = true; } }
		}
		if (!bSolo && !bShipGo)
		{
			if (bCabinStarted || bDeckBoatStarted || bAbordageStarted) { sWhy = "отсюда - только вместе с хостом"; }
			if (sWhy == "") { if (chrDisableReloadToLocation) { sWhy = "сейчас уйти нельзя"; } }
		}
		if (sWhy == "")
		{
			if (!CoopWalk_Is(wID) && !bShipGo)		// s75: a walker goes through the ship (cabin, hold, deck); s78: the host in the cabin
			{
				if (CheckAttribute(&Locations[iTo], "boarding")) { if (Locations[iTo].boarding == "true") { sWhy = "туда - только вместе с хостом"; } }
			}
		}
		if (sWhy == "")
		{
			bool bHostThere = false;
			if (CoopLand_HostReady()) { if (pchar.location == sGo) { bHostThere = true; } }
			if (bHostThere)
			{
				if (bSolo)
				{
					CoopSolo_Leave(wID, sEm, true);
					CoopHost_ChatSys(sNick + " вернулся к хосту");
				}
				return;
			}
			if (CoopSolo_QuestAt(sGo))		// s71: the quest starts only with the host there: he goes too
			{
				if (CoopSolo_HostFree())
				{
					if (!bSolo)
					{
						CoopHost_ChatSys(sNick + " открыл дверь: там ждёт квест, хост идёт со всеми");
						Trace("COOP s71: door " + sS + " of " + wID + ": a quest waits in " + sGo + ", the host goes");
						Reload(arO, sLct, pchar.location);
						return;
					}
					if (sEm != "")
					{
						CoopSolo_Enter(wID, sGo, sEm);
						CoopHost_ChatSys(sNick + " зашёл в " + sGo + ": там ждёт квест, хост идёт туда же");
						Trace("COOP s71: door " + sS + " of " + wID + ": a quest waits in " + sGo + ", the host goes after him");
						DoReloadCharacterToLocation(sGo, "reload", sEm);
						return;
					}
				}
				CoopSolo_Enter(wID, sGo, sEm);
				CoopHost_ChatSys(sNick + " ушёл сам: " + sGo + " - там квест хоста, он начнётся, когда придёт хост");
				return;
			}
			CoopSolo_Enter(wID, sGo, sEm);
			CoopHost_ChatSys(sNick + " ушёл сам: " + sGo + " (вернуться к хосту: дверь в его локацию или /host)");
			return;
		}
	}
	// s69: no location behind it (the ship, the sea): the host goes, everybody follows
	if (sWhy == "" && iTo < 0)
	{
		if (bSolo) { sWhy = "к кораблю - только вместе с хостом (/host)"; }
		if (sWhy == "") { if (dialogRun) { sWhy = "хост занят разговором"; } }
		if (sWhy == "")
		{
			if (CheckAttribute(&InterfaceStates, "Launched")) { if (sti(InterfaceStates.Launched)) { sWhy = "у хоста открыто окно"; } }
		}
		if (sWhy == "") { if (chrDisableReloadToLocation) { sWhy = "сейчас выйти нельзя"; } }
		if (sWhy == "") { if (bCabinStarted) { sWhy = "это каюта"; } }
		if (sWhy == "") { if (!chrIsEnableReload()) { sWhy = "выход закрыт"; } }
		if (sWhy == "")
		{
			CoopHost_ChatSys(sNick + " открыл выход, хост идёт");
			Trace("COOP s69: door " + sS + " of " + wID + ": the host goes");
			Reload(arO, sLct, pchar.location);
			return;
		}
	}
	if (sWhy != "" && sWhy != "-") { CoopHost_ChatSys(sNick + ": дверь не открылась - " + sWhy); }
	Trace("COOP s70: door " + sS + " of " + wID + " refused: " + sWhy);
}

// ================================================================================================
// s70: the own locations of the players (the switch "Игроки говорят за хоста"). LMB at a door (CoopHost_Door): the player
// goes alone into the location behind it (NSC_COOP_SOLO: his machine loads it, net\coop\CoopClient.c NetClient_CoopSolo).
// The host has one location loaded: the NPC of the location of the player are the characters of the save of the host that
// live there (their location, locator, time of the day), sent as copies at their locators (NSC_COOP_SOLONPC every 3 s, the
// numbers k of the list of the player: NSClients[w].Coop.Solo.k.k<k>). A dialog with them runs in dialog.c like the others
// (the character is not loaded: CoopSoloTalk). His officer leaves the location of the host meanwhile; the relays of the
// location of the host do not go to him (CoopLand_InGen). Back: a door into the location of the host, "/host", the host
// coming into his location, the host going to the sea / the map.
// ================================================================================================
bool CoopSolo_Is(int wID)
{
	if (wID < 0 || wID >= COOP_MAXCLIENTS) { return false; }
	return CheckAttribute(&NSClients[wID], "Coop.Solo");
}

string CoopPl_Loc(int wID)
{
	if (CoopSolo_Is(wID)) { return NSClients[wID].Coop.Solo; }
	if (!CheckAttribute(pchar, "location")) { return ""; }
	return pchar.location;
}

int CoopPl_Gen(int wID)
{
	if (CoopSolo_Is(wID)) { return sti(NSClients[wID].Coop.Solo.gen); }
	return CoopLand_Gen();
}

int CoopPl_NpcChr(int wID, int k)
{
	if (!CoopSolo_Is(wID)) { return CoopLand_NpcChr(k); }
	string sK = "k" + k;
	if (!CheckAttribute(&NSClients[wID], "Coop.Solo.k." + sK)) { return -1; }
	int iC = sti(NSClients[wID].Coop.Solo.k.(sK));
	if (iC < 0 || iC >= TOTAL_CHARACTERS) { return -1; }
	if (!CheckAttribute(&Characters[iC], "location")) { return -1; }
	if (Characters[iC].location != NSClients[wID].Coop.Solo) { return -1; }
	return iC;
}

void CoopSolo_Msg(int wID, string sLoc, string sLct, int iGen)
{
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_COOP);
	NMAddByte(iSMsg, CH_NSC_COOP_SOLO);
	NMAddString(iSMsg, sLoc, 32);
	NMAddString(iSMsg, sLct, 32);
	NMAddWord(iSMsg, iGen);
	NetServer_SendMessage(wID, iSMsg, true);
	NMDelete(iSMsg);
}

void CoopSolo_Enter(int wID, string sLoc, string sLct)
{
	iCoopSoloGen++;
	if (iCoopSoloGen > 65000 || iCoopSoloGen < 61000) { iCoopSoloGen = 61000; }
	bool bWalkWas = CoopWalk_Is(wID);		// s75
	DeleteAttribute(&NSClients[wID], "Coop.Solo");
	DeleteAttribute(&NSClients[wID], "Coop.NoTp");
	NSClients[wID].Coop.Solo = sLoc;
	if (bWalkWas) { NSClients[wID].Coop.Solo.Ship = 1; }
	NSClients[wID].Coop.Solo.gen = iCoopSoloGen;
	iCoopSoloOrd++;
	NSClients[wID].Coop.Solo.ord = iCoopSoloOrd;		// s73
	NSClients[wID].Coop.LandGen = 0;
	NSClients[wID].Coop.Loaded = -1;
	CoopLand_OffRelease(wID, true);		// his officer leaves the location of the host
	CoopSolo_Msg(wID, sLoc, sLct, iCoopSoloGen);
	// the other players lose his puppet
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_COOP);
	NMAddByte(iSMsg, CH_NSC_COOP_AWAY);
	NMAddClientID(iSMsg, wID);
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (i == wID) { continue; }
		if (!CoopLand_IsMember(i)) { continue; }
		NetServer_SendMessage(i, iSMsg, true);
	}
	NMDelete(iSMsg);
	CoopSolo_Scan(wID);
	CoopSolo_LoSwap(wID);		// s71: the players already there
	CoopSolo_LeadSync(sLoc);		// s73: who leads the location (after NSC_COOP_SOLO)
	iCoopSoloTickAt = 0;
	Trace("COOP s70: " + NSClients[wID].NickName + " goes alone to " + sLoc + " at " + sLct + ", set " + iCoopSoloGen);
}

// back to the location of the host (it comes with NSC_COOP_LAND of CoopLand_SendStart); bNoTp: he stays where he comes in
void CoopSolo_Leave(int wID, string sLct, bool bNoTp)
{
	if (!CoopSolo_Is(wID)) { return; }
	CoopSolo_AwayPeers(wID);		// s71: the players of his own location lose his puppet
	CoopSolo_LDlgStop(wID);		// s74
	string sSoloWas = NSClients[wID].Coop.Solo;		// s73
	if (CheckAttribute(&NSClients[wID], "Coop.SoloDead"))		// s72: he was dead there: the others have carried him to the host
	{
		DeleteAttribute(&NSClients[wID], "Coop.SoloDead");
		CoopLand_SendAdm(wID, NET_LANDADM_HEAL);
		CoopLand_SendAdmAgain(wID, NET_LANDADM_HEAL);
		CoopHost_ChatSys(NSClients[wID].NickName + " вернулся к хосту и снова в строю");
	}
	DeleteAttribute(&NSClients[wID], "Coop.Solo");
	CoopSolo_LeadSync(sSoloWas);		// s73: another player there may lead it now
	NSClients[wID].Coop.LandGen = 0;
	DeleteAttribute(&NSClients[wID], "Coop.NoTp");
	if (bNoTp) { NSClients[wID].Coop.NoTp = 1; }
	CoopSolo_Msg(wID, "", sLct, 0);
	if (iCoopDlgW == wID) { Event("Dialog_CoopRemote", "llll", 3, wID, 0, 0); iCoopDlgW = -1; }
	DeleteAttribute(&NSClients[wID], "Coop.Ps");
	Trace("COOP s70: " + NSClients[wID].NickName + " goes back to the host (" + sLct + ", no tp " + bNoTp + ")");
}

// the host has gone to the sea / the map: the players of their own locations go with him (CoopLand_End has told the others)
void CoopSolo_Back(int wID)
{
	CoopSolo_Leave(wID, "", false);
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_COOP);
	NMAddByte(iSMsg, CH_NSC_COOP_LANDEND);
	NetServer_SendMessage(wID, iSMsg, true);
	NMDelete(iSMsg);
}

// CoopLand_Begin: the host has come into the location of a player: he is with the host again where he stands
void CoopSolo_HostIn(string sLoc)
{
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopSolo_Is(i)) { continue; }
		if (NSClients[i].Coop.Solo != sLoc) { continue; }
		CoopSolo_Leave(i, "", true);
		CoopHost_ChatSys("Хост пришёл к " + NSClients[i].NickName);
	}
}

bool CoopSolo_NpcOk(int i)
{
	if (i == nMainCharacterIndex) { return false; }
	ref ch;
	makeref(ch, Characters[i]);
	if (!CheckAttribute(ch, "id")) { return false; }
	if (ch.id == "0") { return false; }
	if (CheckAttribute(ch, "CoopNick")) { return false; }
	if (CheckAttribute(ch, "CoopOfficer")) { return false; }
	if (CheckAttribute(ch, "NetLandSkin")) { return false; }
	if (CheckAttribute(ch, "NetLandNpcPup")) { return false; }
	if (CheckAttribute(ch, "location.follower")) { return false; }
	if (CheckAttribute(ch, "CoopSoloTmp")) { return false; }		// s73: a person of the game of a player (CoopSolo_TmpChr)
	if (CheckAttribute(ch, "CityType")) { if (!bCoopSoloPopOk) { return false; } }		// s72: the townsfolk / the soldiers: the game of the player makes its own; s79: not in a tavern / a fort (CoopPop)
	if (!CheckAttribute(ch, "model")) { return false; }
	if (ch.model == "") { return false; }
	if (!CheckAttribute(ch, "location.group")) { return false; }
	if (!CheckAttribute(ch, "location.locator")) { return false; }
	if (ch.location.group == "") { return false; }
	if (ch.location.locator == "") { return false; }
	if (CheckAttribute(ch, "chr_ai.hp")) { if (stf(ch.chr_ai.hp) < 1.0) { return false; } }
	if (CheckAttribute(ch, "location.stime"))
	{
		if (CheckAttribute(ch, "location.etime"))
		{
			if (!LAi_login_CheckTime(stf(ch.location.stime), stf(ch.location.etime))) { return false; }
		}
	}
	return true;
}

// the characters of the save that live in his location (characters\characters_login.c LoginCharacter / LAi_CharacterLogin)
void CoopSolo_Scan(int wID)
{
	string sLoc = NSClients[wID].Coop.Solo;
	DeleteAttribute(&NSClients[wID], "Coop.Solo.k");
	bCoopSoloPopOk = CoopPop_LocIs(sLoc);		// s79
	int n = 0;
	string sK;
	for (int i=0; i<TOTAL_CHARACTERS; i++)
	{
		if (n >= CH_NPC_MAX) { break; }
		if (!CheckAttribute(&Characters[i], "location")) { continue; }
		if (Characters[i].location != sLoc) { continue; }
		if (!CoopSolo_NpcOk(i)) { continue; }
		sK = "k" + n;
		NSClients[wID].Coop.Solo.k.(sK) = i;
		n++;
	}
	bCoopSoloPopOk = false;
	NSClients[wID].Coop.Solo.n = n;
	Trace("COOP s70: " + n + " NPC live in " + sLoc + " (the location of " + NSClients[wID].NickName + ")");
}

void CoopSolo_SendList(int wID)
{
	if (!CoopSolo_Is(wID)) { return; }
	int iNum = 0;
	if (CheckAttribute(&NSClients[wID], "Coop.Solo.n")) { iNum = sti(NSClients[wID].Coop.Solo.n); }
	int iGen = sti(NSClients[wID].Coop.Solo.gen);
	int k, j, iEnd, iCnt, iChr, iSMsg;
	string sAni, sSex, sType, sGrp;
	float fH;
	int iHp, iHpM, iRank, iNat;
	ref ch;
	if (iNum <= 0)		// an empty list still tells the set (the client puts no copy)
	{
		iSMsg = NMCreate();
		NMAddByte(iSMsg, CH_NC_COOP);
		NMAddByte(iSMsg, CH_NSC_COOP_SOLONPC);
		NMAddWord(iSMsg, iGen);
		NMAddByte(iSMsg, 0);
		NetServer_SendMessage(wID, iSMsg, false);
		NMDelete(iSMsg);
		return;
	}
	k = 0;
	while (k < iNum)
	{
		iEnd = k + 2;		// s72: 2 per message (the records are longer)
		if (iEnd > iNum) { iEnd = iNum; }
		iCnt = 0;
		for (j=k; j<iEnd; j++) { if (CoopPl_NpcChr(wID, j) >= 0) { iCnt++; } }
		if (iCnt > 0)
		{
			iSMsg = NMCreate();
			NMAddByte(iSMsg, CH_NC_COOP);
			NMAddByte(iSMsg, CH_NSC_COOP_SOLONPC);
			NMAddWord(iSMsg, iGen);
			NMAddByte(iSMsg, iCnt);
			for (j=k; j<iEnd; j++)
			{
				iChr = CoopPl_NpcChr(wID, j);
				if (iChr < 0) { continue; }
				makeref(ch, Characters[iChr]);
				sAni = "man";
				if (CheckAttribute(ch, "model.animation")) { sAni = ch.model.animation; }
				sSex = "man";
				if (CheckAttribute(ch, "sex")) { sSex = ch.sex; }
				fH = 1.8;
				if (CheckAttribute(ch, "model.height")) { fH = stf(ch.model.height); }
				sType = "stay";
				if (CheckAttribute(ch, "chr_ai.type")) { sType = ch.chr_ai.type; }
				sGrp = "";
				if (CheckAttribute(ch, "chr_ai.group")) { sGrp = ch.chr_ai.group; }
				iHpM = makeint(LAi_GetCharacterMaxHP(ch));
				iHp = makeint(LAi_GetCharacterHP(ch));
				if (iHpM < 1) { iHpM = 1; }
				if (iHpM > 60000) { iHpM = 60000; }
				if (iHp < 1) { iHp = 1; }
				if (iHp > iHpM) { iHp = iHpM; }
				iRank = 1;
				if (CheckAttribute(ch, "rank")) { iRank = sti(ch.rank); }
				if (iRank < 1) { iRank = 1; }
				if (iRank > 250) { iRank = 250; }
				iNat = 4;
				if (CheckAttribute(ch, "nation")) { iNat = sti(ch.nation); }
				if (iNat < 0 || iNat > 250) { iNat = 4; }
				NMAddByte(iSMsg, j);
				NMAddString(iSMsg, ch.model, 24);
				NMAddString(iSMsg, sAni, 16);
				NMAddString(iSMsg, sSex, 8);
				NMAddString(iSMsg, CoopLand_NpcBlade(ch), 20);
				NMAddFloat(iSMsg, fH);
				NMAddString(iSMsg, ch.location.group, 16);
				NMAddString(iSMsg, ch.location.locator, 32);
				NMAddString(iSMsg, sType, 12);		// s72
				NMAddString(iSMsg, sGrp, 24);
				NMAddString(iSMsg, GetFullName(ch), 40);
				NMAddWord(iSMsg, iHp);
				NMAddWord(iSMsg, iHpM);
				NMAddByte(iSMsg, iRank);
				NMAddByte(iSMsg, iNat);
			}
			NetServer_SendMessage(wID, iSMsg, false);
			NMDelete(iSMsg);
		}
		k = iEnd;
	}
}

// every 3 s (CoopHost_DlgTick): the list again, the officers out of the location of the host, back when the host sails
void CoopSolo_Tick(int iNow)
{
	int iAgo = iNow - iCoopSoloTickAt;
	if (iAgo >= 0 && iAgo < 3000) { return; }
	iCoopSoloTickAt = iNow;
	CoopSolo_LDlgTick(iNow);		// s74
	bool bHostAway = false;
	if (IsEntity(&worldMap)) { bHostAway = true; }
	if (bSeaActive && !bCabinStarted && !bDeckBoatStarted && !bAbordageStarted) { bHostAway = true; }
	// s90: the host going from the deck to the gun deck is at sea a moment: the players of their own locations stay
	if (bHostAway)
	{
		if (iCoopSoloAwayAt == 0) { iCoopSoloAwayAt = iNow; }
		if (iCoopSoloAwayAt == 0) { iCoopSoloAwayAt = 1; }
		int iAwayMs = iNow - iCoopSoloAwayAt;
		if (iAwayMs >= 0 && iAwayMs < 6000) { bHostAway = false; }
	}
	else { iCoopSoloAwayAt = 0; }
	int iOff;
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopSolo_Is(i)) { continue; }
		if (!CoopLand_IsMember(i)) { DeleteAttribute(&NSClients[i], "Coop.Solo"); continue; }
		if (bHostAway)
		{
			if (!CoopWalk_Is(i) || !CoopWalk_HostSea()) { CoopSolo_Back(i); CoopHost_ChatSys(NSClients[i].NickName + " идёт с хостом в море"); continue; }
		}
		if (CoopWalk_Is(i) && !bSeaActive) { CoopSolo_Leave(i, "", false); CoopHost_ChatSys(NSClients[i].NickName + " сошёл с корабля вместе с хостом"); continue; }		// s75
		iOff = CoopLand_OffChr(i);
		if (iOff >= 0)
		{
			if (IsEntity(&Characters[iOff])) { CoopLand_OffRelease(i, true); }
		}
		CoopSolo_SendList(i);
		CoopSolo_LeadSend(i);		// s73: the leader and the relations again
	}
	CoopSolo_TmpPark();		// s73
}

// "/host": back to the host
bool CoopSolo_Cmd(int wID)
{
	if (wID == CH_HOST_ID || wID < 0 || wID >= COOP_MAXCLIENTS) { CoopHost_CmdAnswer(wID, "/host - для игроков: вернуться в локацию хоста"); return true; }
	if (!CoopSolo_Is(wID)) { CoopHost_CmdAnswer(wID, "Вы и так в локации хоста"); return true; }
	if (bSeaActive && !bCabinStarted && !bDeckBoatStarted && !bAbordageStarted) { CoopSolo_Back(wID); return true; }
	CoopSolo_Leave(wID, "", false);
	CoopHost_ChatSys(NSClients[wID].NickName + " вернулся к хосту");
	return true;
}

// ------------------------------------------------------------------------------------------------ s71: players together
// the players of one own location see each other: their land packets go to the players there (CoopLand_SendOthers)
bool CoopSolo_Peer(int wID, int i)
{
	if (i == wID) { return false; }
	if (!CoopSolo_Is(wID)) { return false; }
	if (!CoopSolo_Is(i)) { return false; }
	if (!CoopLand_IsMember(i)) { return false; }
	string sMine = NSClients[wID].Coop.Solo;
	string sHis = NSClients[i].Coop.Solo;
	return sMine == sHis;
}

void CoopSolo_SendPeers(int wID, int iSMsg, bool bGar)
{
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopSolo_Peer(wID, i)) { continue; }
		NetServer_SendMessage(i, iSMsg, bGar);
	}
}

// he leaves his own location: the players there lose his puppet (net\coop\CoopClient.c NSC_COOP_AWAY)
void CoopSolo_AwayPeers(int wID)
{
	if (!CoopSolo_Is(wID)) { return; }
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_COOP);
	NMAddByte(iSMsg, CH_NSC_COOP_AWAY);
	NMAddClientID(iSMsg, wID);
	CoopSolo_SendPeers(wID, iSMsg, true);
	NMDelete(iSMsg);
}

// he comes into a location where other players are: the loadouts both ways (the puppets hold the right weapons)
void CoopSolo_LoSwap(int wID)
{
	int iSMsg;
	int n = 0;
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopSolo_Peer(wID, i)) { continue; }
		n++;
		if (CheckAttribute(&NSClients[i], "Coop.Lo.Blade"))
		{
			iSMsg = CoopLand_LoMsg(i);
			NetServer_SendMessage(wID, iSMsg, true);
			NMDelete(iSMsg);
		}
		if (CheckAttribute(&NSClients[wID], "Coop.Lo.Blade"))
		{
			iSMsg = CoopLand_LoMsg(wID);
			NetServer_SendMessage(i, iSMsg, true);
			NMDelete(iSMsg);
		}
	}
	if (n > 0)
	{
		Trace("COOP s71: " + NSClients[wID].NickName + " meets " + n + " players in " + NSClients[wID].Coop.Solo);
		CoopHost_ChatSys(NSClients[wID].NickName + " пришёл к игрокам в " + NSClients[wID].Coop.Solo);
	}
}

// a quest of the host waits for him in that location (quests\quests_check.c QuestsCheck): it starts only with the host there
// (its code works on pchar and the loaded location). s72: every condition of the quest counts (ProcessCondition), the
// "location" / "locator" of the main character in that location as reached; the others as they are now
bool CoopSolo_QuestAt(string sLoc)
{
	if (!CheckAttribute(pchar, "quest")) { return false; }
	aref arQs, arQ, arCs, arC;
	makearef(arQs, pchar.quest);
	int n = GetAttributesNum(arQs);
	int i, j, m, iWho;
	string sCn, sCl;
	bool bHere, bAll, bMine;
	bool bEncWas = bLandEncountersGen;		// ProcessCondition "location" clears it
	bool bFound = false;
	for (i=0; i<n; i++)
	{
		arQ = GetAttributeN(arQs, i);
		if (CheckAttribute(arQ, "over")) { if (arQ.over == "yes") { continue; } }
		if (!CheckAttribute(arQ, "win_condition")) { continue; }
		makearef(arCs, arQ.win_condition);
		m = GetAttributesNum(arCs);
		if (m <= 0) { continue; }
		bHere = false;
		bAll = true;
		for (j=0; j<m; j++)
		{
			arC = GetAttributeN(arCs, j);
			sCn = GetAttributeValue(arC);
			bMine = false;
			if (sCn == "location" || sCn == "locator")
			{
				sCl = "";
				if (CheckAttribute(arC, "location")) { sCl = arC.location; }
				if (sCl == sLoc)
				{
					iWho = nMainCharacterIndex;
					if (CheckAttribute(arC, "characterIdx")) { iWho = sti(arC.characterIdx); }
					if (CheckAttribute(arC, "character")) { iWho = GetCharacterIndex(arC.character); }
					if (iWho == nMainCharacterIndex) { bMine = true; }
				}
			}
			if (bMine) { bHere = true; continue; }
			if (!ProcessCondition(arC)) { bAll = false; break; }
		}
		if (bHere && bAll)
		{
			Trace("COOP s72: the quest " + GetAttributeName(arQ) + " waits for the host in " + sLoc + " (every condition is met)");
			bFound = true;
			break;
		}
		if (bHere) { Trace("COOP s72: the quest " + GetAttributeName(arQ) + " has " + sLoc + " but another condition is not met"); }
	}
	bLandEncountersGen = bEncWas;
	return bFound;
}

// the host can go through a door now
bool CoopSolo_HostFree()
{
	if (!CoopLand_HostReady()) { return false; }
	if (bSeaActive) { return false; }
	if (IsEntity(&worldMap)) { return false; }
	if (dialogRun) { return false; }
	if (CheckAttribute(&InterfaceStates, "Launched")) { if (sti(InterfaceStates.Launched)) { return false; } }
	if (chrDisableReloadToLocation) { return false; }
	if (!chrIsEnableReload()) { return false; }
	return true;
}

// ------------------------------------------------------------------------------------------------ s72: life in an own location
// the client of the player sends it (net\coop\CoopClient.c NetClient_CoopSoloEv): 1 an NPC of the host died there
void CoopSolo_Ev(int wID, int iKind, int iGen, int k)
{
	if (!CoopSolo_Is(wID)) { return; }
	if (iKind == 4) { CoopSolo_KillRes(wID, iGen, k); return; }		// s73: iGen = nation + 16 town + 32 armed, k = the killer (255 he)
	if (iGen != CoopPl_Gen(wID)) { return; }
	if (iKind == 3) { CoopSolo_LootAsk(wID, k); return; }		// s73: the body k of the leader
	int iC = CoopPl_NpcChr(wID, k);
	if (iC < 0) { return; }
	if (iKind == 1) { CoopSolo_NpcDied(wID, iC); }
}

// the death of the single player (Loc_ai\LAi_utils.c LAi_CheckKillCharacter) without the parts of a loaded character: the
// health 0, the quest flag off, EventCharacterDead (characters of the squadron, QuestsCheck: "NPC_Death" and the others)
void CoopSolo_NpcDied(int wID, int iC)
{
	ref ch;
	makeref(ch, Characters[iC]);
	if (LAi_IsDead(ch)) { return; }
	string sNm = GetFullName(ch);
	string sNick = NSClients[wID].NickName;
	if (CheckAttribute(ch, "chr_ai.immortal"))
	{
		if (sti(ch.chr_ai.immortal) != 0)
		{
			Trace("COOP s72: " + sNick + " killed the immortal " + ch.id + ": he lives on the host");
			CoopHost_ChatSys(sNick + ": " + sNm + " у хоста бессмертен (квест) - он жив");
			return;
		}
	}
	DeleteAttribute(ch, "quest.questflag");
	ch.chr_ai.hp = 0.0;
	Trace("COOP s72: " + sNick + " killed " + ch.id + " (" + sNm + ") in " + NSClients[wID].Coop.Solo);
	CoopHost_ChatSys(sNick + " убил: " + sNm);
	PostEvent("EventCharacterDead", 1, "a", ch);
}

// he died in his own location (NSC_LAND_DEAD): a player there with a healing potion gets him up, or he goes back to the host
void CoopSolo_Died(int wID)
{
	NSClients[wID].Coop.SoloDead = 1;
	CoopHost_ChatSys(NSClients[wID].NickName + " погиб (" + NSClients[wID].Coop.Solo + "): поднять может игрок рядом с лечебным зельем, или /host");
	Trace("COOP s72: " + NSClients[wID].NickName + " died in his own location " + NSClients[wID].Coop.Solo);
}

void CoopSolo_Revive(int wBy, int wT)
{
	if (!CoopSolo_Peer(wBy, wT)) { return; }
	if (!CheckAttribute(&NSClients[wT], "Coop.SoloDead")) { return; }
	DeleteAttribute(&NSClients[wT], "Coop.SoloDead");
	CoopLand_SendAdm(wT, NET_LANDADM_HEAL);
	CoopLand_SendAdmAgain(wT, NET_LANDADM_HEAL);
	CoopHost_ChatSys("Кооп: " + NSClients[wBy].NickName + " поднял " + NSClients[wT].NickName);
	Trace("COOP s72: " + NSClients[wBy].NickName + " got " + NSClients[wT].NickName + " up in their own location");
}

// ------------------------------------------------------------------------------------------------ s73: one world for the players there
// the first player who came into an own location leads it: his game makes its people for the others there
int CoopSolo_Lead(int wID)
{
	if (!CoopSolo_Is(wID)) { return -1; }
	int wBest = wID;
	int iBest = 0;
	if (CheckAttribute(&NSClients[wID], "Coop.Solo.ord")) { iBest = sti(NSClients[wID].Coop.Solo.ord); }
	int iO;
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopSolo_Peer(wID, i)) { continue; }
		iO = 0;
		if (CheckAttribute(&NSClients[i], "Coop.Solo.ord")) { iO = sti(NSClients[i].Coop.Solo.ord); }
		if (iO < iBest) { iBest = iO; wBest = i; }
	}
	return wBest;
}

// NSC_COOP_SOLOLEAD: byte 1 = he leads, the leader, the relations of the host to the 5 nations (the soldiers of his game)
void CoopSolo_LeadSend(int i)
{
	if (!CoopSolo_Is(i)) { return; }
	int wL = CoopSolo_Lead(i);
	int iLead = 0;
	if (wL == i) { iLead = 1; }
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_COOP);
	NMAddByte(iSMsg, CH_NSC_COOP_SOLOLEAD);
	NMAddByte(iSMsg, iLead);
	NMAddClientID(iSMsg, wL);
	int n, r;
	for (n=0; n<5; n++)
	{
		r = GetNationRelation2MainCharacter(n);
		if (r < 0 || r > 250) { r = 0; }
		NMAddByte(iSMsg, r);
	}
	int iPeers = 0;
	for (n=0; n<COOP_MAXCLIENTS; n++) { if (CoopSolo_Peer(i, n)) { iPeers++; } }
	NMAddByte(iSMsg, iPeers);
	NMAddDword(iSMsg, CoopSolo_HostMoney());		// s74: for the dialogs in the game of the leader
	NMAddByte(iSMsg, CoopSolo_HostRep());
	NetServer_SendMessage(i, iSMsg, true);
	NMDelete(iSMsg);
	string sWas = "";
	if (CheckAttribute(&NSClients[i], "Coop.Solo.ld")) { sWas = NSClients[i].Coop.Solo.ld; }
	if (sWas != ("" + wL))
	{
		NSClients[i].Coop.Solo.ld = wL;
		Trace("COOP s73: " + NSClients[i].NickName + " in " + NSClients[i].Coop.Solo + ": the leader is " + wL + " (was " + sWas + ")");
	}
}

void CoopSolo_LeadSync(string sLoc)
{
	if (sLoc == "") { return; }
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopSolo_Is(i)) { continue; }
		if (NSClients[i].Coop.Solo != sLoc) { continue; }
		CoopSolo_LeadSend(i);
	}
}

void CoopSolo_RelAll()
{
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopSolo_Is(i)) { continue; }
		CoopSolo_LeadSend(i);
	}
}

// the leader tells who is in the slot j of his NPC (net\coop\CoopClient.c NetClient_CoopSoloMapOne)
void CoopSolo_MapIn(int wID, int iMsg)
{
	int j = NMGetByte(iMsg);
	int iPart = NMGetByte(iMsg);
	if (!CoopSolo_Is(wID)) { return; }
	string sJ = "j" + j;
	if (iPart == 0)
	{
		int iK = NMGetByte(iMsg);
		NSClients[wID].Coop.Solo.m.(sJ) = iK;
		if (iK != 255) { DeleteAttribute(&NSClients[wID], "Coop.Solo.d." + sJ); }
		return;
	}
	if (iPart == 1)
	{
		NSClients[wID].Coop.Solo.d.(sJ).model = NMGetString(iMsg);
		NSClients[wID].Coop.Solo.d.(sJ).sex = NMGetString(iMsg);
		NSClients[wID].Coop.Solo.d.(sJ).ani = NMGetString(iMsg);
		NSClients[wID].Coop.Solo.d.(sJ).nat = NMGetByte(iMsg);
		NSClients[wID].Coop.Solo.d.(sJ).rank = NMGetByte(iMsg);
		NSClients[wID].Coop.Solo.d.(sJ).ctype = NMGetString(iMsg);
		NSClients[wID].Coop.Solo.d.(sJ).city = NMGetString(iMsg);
		DeleteAttribute(&NSClients[wID], "Coop.Solo.d." + sJ + ".ok");
		return;
	}
	if (iPart == 2)
	{
		NSClients[wID].Coop.Solo.d.(sJ).dlg = NMGetString(iMsg);
		NSClients[wID].Coop.Solo.d.(sJ).name = NMGetString(iMsg);
		NSClients[wID].Coop.Solo.d.(sJ).last = NMGetString(iMsg);
		if (CheckAttribute(&NSClients[wID], "Coop.Solo.d." + sJ + ".model")) { NSClients[wID].Coop.Solo.d.(sJ).ok = 1; }
	}
}

// the person of the slot j of the leader of the location of the player for a dialog (CoopHost_DlgReq act 5), -1: sCoopSoloWhy
int CoopSolo_DlgChr(int wID, int j)
{
	sCoopSoloWhy = "этот человек ещё не известен хосту: подождите пару секунд";
	int wL = CoopSolo_Lead(wID);
	if (wL < 0) { sCoopSoloWhy = "вы не в отдельной локации"; return -1; }
	string sJ = "j" + j;
	if (!CheckAttribute(&NSClients[wL], "Coop.Solo.m." + sJ)) { return -1; }
	int iK = sti(NSClients[wL].Coop.Solo.m.(sJ));
	int iC = -1;
	if (iK < 250)
	{
		iC = CoopPl_NpcChr(wL, iK);
		if (iC < 0) { sCoopSoloWhy = "этого человека у хоста уже нет"; }
		return iC;
	}
	if (iK != 255) { sCoopSoloWhy = "с этим человеком через хоста не поговорить"; return -1; }
	if (!CheckAttribute(&NSClients[wL], "Coop.Solo.d." + sJ + ".ok")) { return -1; }
	return CoopSolo_TmpChr(wL, j);
}

// a person of the game of the leader (a townsman, a soldier) on the host: his dialog file, town, nation, name. The dialog runs
// with the quests and the money of the host (dialog.c Dialog_CoopRStart: CoopSoloTalk, not loaded)
int CoopSolo_TmpChr(int wL, int j)
{
	string sJ = "j" + j;
	aref aD;
	makearef(aD, NSClients[wL].Coop.Solo.d.(sJ));
	string sLoc = NSClients[wL].Coop.Solo;
	string sId = "CoopSoloL_" + wL + "_" + j;
	string sSig = aD.model + "|" + aD.name + "|" + aD.last + "|" + aD.dlg + "|" + sLoc;
	int iC = GetCharacterIndex(sId);
	ref ch;
	if (iC >= 0)
	{
		makeref(ch, Characters[iC]);
		if (CheckAttribute(ch, "CoopSoloSig"))
		{
			if (ch.CoopSoloSig == sSig)
			{
				ch.location = sLoc;
				ch.location.group = "goto";
				ch.location.locator = "goto1";
				return iC;
			}
		}
	}
	int iNat = sti(aD.nat);
	if (iNat < 0 || iNat >= 5) { iNat = 4; }
	int iRank = sti(aD.rank);
	if (iRank < 1) { iRank = 1; }
	string sSex = aD.sex;
	if (sSex == "") { sSex = "man"; }
	string sAni = aD.ani;
	if (sAni == "") { sAni = "man"; }
	iC = NPC_GenerateCharacter(sId, aD.model, sSex, sAni, iRank, iNat, 2, false);
	if (iC < 0) { sCoopSoloWhy = "у хоста нет места для этого человека"; return -1; }
	makeref(ch, Characters[iC]);
	ch.CoopSoloTmp = 1;
	ch.CoopSoloSig = sSig;
	ch.name = aD.name;
	ch.lastname = aD.last;
	ch.Dialog.Filename = aD.dlg;
	ch.Dialog.CurrentNode = "First time";
	if (aD.city != "") { ch.city = aD.city; }
	if (aD.ctype != "") { ch.CityType = aD.ctype; }
	ch.location = sLoc;
	ch.location.group = "goto";
	ch.location.locator = "goto1";
	Trace("COOP s73: the person " + j + " of the game of " + NSClients[wL].NickName + " is " + sId + " on the host (" + aD.model + ", " + aD.dlg + ", " + aD.city + ")");
	return iC;
}

// every 3 s: the persons of the games of the players stand nowhere between the dialogs (the host coming into that location
// would see them at goto1)
void CoopSolo_TmpPark()
{
	int iBusy = -1;
	if (iCoopDlgW >= 0) { iBusy = iCoopDlgNpc; }
	for (int i=0; i<TOTAL_CHARACTERS; i++)
	{
		if (!CheckAttribute(&Characters[i], "CoopSoloTmp")) { continue; }
		if (i == iBusy) { continue; }
		if (!CheckAttribute(&Characters[i], "location")) { continue; }
		if (Characters[i].location == "none") { continue; }
		if (IsEntity(&Characters[i])) { continue; }
		Characters[i].location = "none";
	}
}

// a player asks the things of a body of the leader (the copy lies there): the leader sends them (NSC_COOP_LOOT for him)
void CoopSolo_LootAsk(int wID, int j)
{
	int wL = CoopSolo_Lead(wID);
	if (wL < 0 || wL == wID) { return; }
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_COOP);
	NMAddByte(iSMsg, CH_NSC_COOP_SOLOLOOT);
	NMAddByte(iSMsg, wID);
	NMAddByte(iSMsg, j);
	NetServer_SendMessage(wL, iSMsg, true);
	NMDelete(iSMsg);
}

// NSC_COOP_LOOT: the things to the officer of the player (the profile), the money to the host
void CoopSolo_LootIn(int wID, int iMsg)
{
	int wFor = NMGetByte(iMsg);
	int n = NMGetByte(iMsg);
	int wTo = wID;
	bool bOk = true;
	bool bBox = false;		// s74: 254 = from the box of the host that he has asked (CoopSolo_BoxAsk): it leaves that box
	if (wFor == 254) { bBox = true; wFor = 255; }
	if (wFor != 255 && wFor != wID)
	{
		wTo = wFor;
		if (!CoopSolo_Peer(wID, wFor)) { bOk = false; }
		else { if (CoopSolo_Lead(wID) != wID) { bOk = false; } }
	}
	if (wTo < 0 || wTo >= COOP_MAXCLIENTS) { return; }
	int iOff = CoopLand_OffChr(wTo);
	if (iOff < 0) { bOk = false; }
	string sTxt = "";
	string sId;
	int i, q;
	int iMon = 0;
	for (i=0; i<n; i++)
	{
		sId = NMGetString(iMsg);
		q = NMGetWord(iMsg);
		if (!bOk) { continue; }
		if (q <= 0) { continue; }
		if (sId == "$")
		{
			if (bBox) { q = CoopSolo_BoxMoney(wID, q); }
			iMon = iMon + q;
			continue;
		}
		if (FindItem(sId) < 0) { Trace("COOP s73: the loot of " + wTo + " has an item unknown here: " + sId); continue; }
		if (bBox)
		{
			q = CoopSolo_BoxTake(wID, sId, q);
			if (q <= 0) { continue; }
		}
		TakeNItems(&Characters[iOff], sId, q);
		if (sTxt != "") { sTxt = sTxt + ", "; }
		sTxt = sTxt + CoopHost_ItemName(sId) + " x" + q;
	}
	if (!bOk) { Trace("COOP s73: the loot from " + wID + " for " + wFor + " is refused"); return; }
	if (n == 0) { CoopHost_CmdAnswer(wTo, "На теле ничего не нашлось"); return; }
	if (iMon > 0)
	{
		AddMoneyToCharacter(pchar, iMon);
		if (sTxt != "") { sTxt = sTxt + ", "; }
		sTxt = sTxt + "деньги " + iMon + " (в казну хоста)";
	}
	if (sTxt == "")
	{
		if (bBox) { CoopHost_CmdAnswer(wTo, "Сундук уже пуст: его успели обчистить"); }		// s74
		return;
	}
	ref rC = NetServer_GetClient(wTo);
	DeleteAttribute(rC, "Coop.ItSent0");
	DeleteAttribute(rC, "Coop.ItSent1");
	ref chO = GetCharacter(iOff);
	CoopHost_SendItems(wTo, chO);
	CoopHost_CmdAnswer(wTo, "Взято: " + sTxt);
	Log_Info("Кооп: " + NSClients[wTo].NickName + " нашёл: " + sTxt);
	Trace("COOP s73: the loot of " + NSClients[wTo].NickName + " (sent by " + wID + "): " + sTxt);
}

// a man died in an own location (his game: LAi_SetResultOfDeath): the host takes it as single player (the reputation, the
// hunters, the nation that may become an enemy); iW = nation + 16 town + 32 armed, wBy = the killer (255 the sender)
void CoopSolo_KillRes(int wID, int iW, int wBy)
{
	int iNat = iW - (iW / 16) * 16;
	int iFl = iW / 16;
	bool bCity = false;
	bool bArm = false;
	if (iFl - (iFl / 2) * 2 == 1) { bCity = true; }
	iFl = iFl / 2;
	if (iFl - (iFl / 2) * 2 == 1) { bArm = true; }
	if (iNat < 0 || iNat >= 5) { return; }
	int wK = wID;
	if (wBy != 255 && wBy != wID)
	{
		if (!CoopSolo_Peer(wID, wBy)) { return; }
		wK = wBy;
	}
	object oKE;
	oKE.nation = iNat;
	oKE.index = -1;
	if (bCity) { oKE.City = NSClients[wID].Coop.Solo; }
	ref rKE;
	makeref(rKE, oKE);
	int iRelWas = GetNationRelation2MainCharacter(iNat);
	LAi_SetResultOfDeath(pchar, rKE, bArm);
	int iRelNow = GetNationRelation2MainCharacter(iNat);
	Trace("COOP s73: " + NSClients[wK].NickName + " killed a man of the nation " + iNat + " in " + NSClients[wID].Coop.Solo + " (town " + bCity + ", armed " + bArm + "): the relation " + iRelWas + " -> " + iRelNow);
	if (iRelNow == iRelWas) { return; }
	if (iRelNow == RELATION_ENEMY) { CoopHost_ChatSys(NSClients[wK].NickName + " убил человека (" + XI_ConvertString(GetNationNameByType(iNat)) + "): эта нация теперь враждебна хосту"); }
	CoopSolo_RelAll();
}

// ------------------------------------------------------------------------------------------------ s70: the store of a captain
int CoopShop_Cap(int wID)
{
	if (!CheckAttribute(&NSClients[wID], "Coop.StoreCap")) { return -1; }
	int iCp = sti(NSClients[wID].Coop.StoreCap);
	if (iCp < 0 || iCp >= TOTAL_CHARACTERS) { return -1; }
	return iCp;
}

int CoopShop_StoreQ(int wID, ref rS, int iG)
{
	int iCp = CoopShop_Cap(wID);
	if (iCp >= 0) { return GetCargoGoods(&Characters[iCp], iG); }
	return GetStoreGoodsQuantity(rS, iG);
}

// what the player pays (interface\store.c iShipPrice): a captain sells no ammunition
int CoopShop_PB(int wID, ref rS, int iG, int iTT)
{
	if (CoopShop_Cap(wID) >= 0)
	{
		if (iTT == TRADE_TYPE_AMMUNITION) { return 0; }
	}
	return GetStoreGoodsPrice(rS, iG, PRICE_TYPE_BUY, pchar, 1);
}

// what the player gets (iStorePrice): a captain pays half
int CoopShop_PS(int wID, ref rS, int iG)
{
	int iP = GetStoreGoodsPrice(rS, iG, PRICE_TYPE_SELL, pchar, 1);
	if (CoopShop_Cap(wID) >= 0)
	{
		iP = iP / 2;
		if (iP < 1) { iP = 1; }
	}
	return iP;
}

void CoopShop_StoreSet(int wID, ref rS, int iG, int iWas, int iDelta)
{
	int iCp = CoopShop_Cap(wID);
	if (iCp < 0) { SetStoreGoods(rS, iG, iWas + iDelta); return; }
	if (iDelta > 0) { AddCharacterGoods(&Characters[iCp], iG, iDelta); }
	if (iDelta < 0) { RemoveCharacterGoods(&Characters[iCp], iG, -iDelta); }
}

int CoopShop_CapRoom(int wID, int iG, int iQ)
{
	int iCp = CoopShop_Cap(wID);
	if (iCp < 0) { return iQ; }
	int iRoom = GetGoodQuantityByWeight(iG, GetCargoFreeSpace(&Characters[iCp]));
	if (iRoom < 0) { iRoom = 0; }
	if (iQ > iRoom) { return iRoom; }
	return iQ;
}

void CoopShop_CapKv(int wID)
{
	int iCp = CoopShop_Cap(wID);
	if (iCp < 0) { return; }
	string sTs = "";
	if (CheckAttribute(&Characters[iCp], "Ship.Name")) { sTs = Characters[iCp].Ship.Name; }
	CoopPg_Kv("tship", sTs);
}

// ------------------------------------------------------------------------------------------------ s70: the item trader
// interface\itemstrade.c for the officer of the player: the things he buys are his, the money is the host's
bool CoopItm_Open(int wID, int iNpc)
{
	if (iNpc < 0 || iNpc >= TOTAL_CHARACTERS) { return false; }
	if (CoopPg_Off(wID) < 0) { return false; }
	CoopPs_Start(wID, "itm");
	NSClients[wID].Coop.Ps.npc = iNpc;
	NSClients[wID].Coop.Ps.pg = 0;
	NSClients[wID].Coop.Ps.sell = 0;
	CoopItm_Page(wID, "");
	Log_SetStringToLog(NSClients[wID].NickName + " торгует вещами за хоста");
	return true;
}

// interface\itemstrade.c GetTradeItemPrice
int CoopItm_Price(int i, int iType)
{
	int iP = 0;
	if (CheckAttribute(&Items[i], "price")) { iP = sti(Items[i].price); }
	float fSk = GetSummonSkillFromNameToOld(pchar, SKILL_COMMERCE);
	float fM = 1.0;
	if (iType == PRICE_TYPE_BUY)
	{
		fM = 1.4 - fSk * 0.019;
		if (CheckAttribute(&Items[i], "groupID"))
		{
			if (Items[i].groupID == BLADE_ITEM_TYPE) { fM = fM * 10.0; }
			if (Items[i].groupID == GUN_ITEM_TYPE) { fM = fM * 10.0; }
		}
		if (CheckOfficersPerk(pchar, "AdvancedCommerce")) { fM = fM - 0.2; }
		else
		{
			if (CheckOfficersPerk(pchar, "BasicCommerce")) { fM = fM - 0.1; }
		}
	}
	else
	{
		fM = 0.75 + fSk * 0.019;
		if (CheckOfficersPerk(pchar, "AdvancedCommerce")) { fM = fM + 0.05; }
	}
	return makeint(makefloat(iP) * fM);
}

void CoopItm_Page(int wID, string sMsg)
{
	ref rT;
	makeref(rT, Characters[sti(NSClients[wID].Coop.Ps.npc)]);
	int iOff = CoopPg_Off(wID);
	if (iOff < 0) { CoopPs_End(wID, "Нет вашего офицера"); return; }
	ref rO;
	makeref(rO, Characters[iOff]);
	int iSell = sti(NSClients[wID].Coop.Ps.sell);
	ref rF;
	makeref(rF, Characters[sti(NSClients[wID].Coop.Ps.npc)]);
	if (iSell != 0) { makeref(rF, Characters[iOff]); }
	string sT = "";
	if (sMsg != "") { sT = sMsg + ". "; }
	sT = sT + "Торговля вещами (за хоста). Деньги хоста: " + sti(pchar.money) + ". Вес вещей вашего офицера " + makeint(GetItemsWeight(rO) + 0.5) + " из " + GetMaxItemsWeight(rO) + ". ";
	if (iSell != 0) { sT = sT + "Что продать? (надетое не продаётся)"; }
	else { sT = sT + "Что купить?"; }
	CoopPs_Clear(wID);
	int iLng = LanguageOpenFile("ItemsDescribe.txt");
	int iPg = sti(NSClients[wID].Coop.Ps.pg);
	int n = 0;
	int iShown = 0;
	int i, j, iQ;
	string sId, sNm;
	for (j=0; j<TOTAL_ITEMS; j++)
	{
		// as the window of single player: the generated things first
		i = j + ITEMS_QUANTITY;
		if (i >= TOTAL_ITEMS) { i = j - (TOTAL_ITEMS - ITEMS_QUANTITY); }
		if (!CheckAttribute(&Items[i], "ID")) { continue; }
		sId = Items[i].id;
		iQ = GetCharacterFreeItem(rF, sId);
		if (iQ <= 0) { continue; }
		if (n >= iPg * 9 && n < iPg * 9 + 9)
		{
			sNm = sId;
			if (CheckAttribute(&Items[i], "name")) { sNm = LanguageConvertString(iLng, Items[i].name); }
			if (iSell != 0) { CoopPs_Link(wID, "Продать: " + sNm + " (у вас " + iQ + ") - " + CoopItm_Price(i, PRICE_TYPE_SELL), "s:" + i); }
			else { CoopPs_Link(wID, "Купить: " + sNm + " (есть " + iQ + ") - " + CoopItm_Price(i, PRICE_TYPE_BUY), "b:" + i); }
			iShown++;
		}
		n++;
	}
	LanguageCloseFile(iLng);
	if (iShown == 0 && n > 0 && iPg > 0)
	{
		NSClients[wID].Coop.Ps.pg = 0;
		CoopItm_Page(wID, sMsg);
		return;
	}
	if (n == 0) { sT = sT + " Пусто."; }
	if (n > 9) { CoopPs_Link(wID, "Дальше... (страница " + (iPg + 1) + " из " + ((n + 8) / 9) + ")", "next"); }
	if (iSell != 0) { CoopPs_Link(wID, "Купить у торговца...", "mode"); }
	else { CoopPs_Link(wID, "Продать свои вещи...", "mode"); }
	CoopPs_Link(wID, "Хватит, спасибо", "end");
	CoopPs_Send(wID, sT);
}

void CoopItm_Act(int wID, string sAct)
{
	if (sAct == "next") { NSClients[wID].Coop.Ps.pg = sti(NSClients[wID].Coop.Ps.pg) + 1; CoopItm_Page(wID, ""); return; }
	if (sAct == "mode")
	{
		NSClients[wID].Coop.Ps.sell = 1 - sti(NSClients[wID].Coop.Ps.sell);
		NSClients[wID].Coop.Ps.pg = 0;
		CoopItm_Page(wID, "");
		return;
	}
	string sMsg = "";
	if (strlen(sAct) > 2)
	{
		string sHead = strcut(sAct, 0, 1);
		int iIt = sti(strcut(sAct, 2, strlen(sAct) - 1));
		if (sHead == "b:") { sMsg = CoopItm_Deal(wID, iIt, true); }
		if (sHead == "s:") { sMsg = CoopItm_Deal(wID, iIt, false); }
	}
	if (sMsg != "") { Log_SetStringToLog(NSClients[wID].NickName + ": " + sMsg); }
	CoopItm_Page(wID, sMsg);
}

string CoopItm_Deal(int wID, int i, bool bBuy)
{
	if (i < 0 || i >= TOTAL_ITEMS) { return "Нет такой вещи"; }
	if (!CheckAttribute(&Items[i], "ID")) { return "Нет такой вещи"; }
	int iOff = CoopPg_Off(wID);
	if (iOff < 0) { return "Нет вашего офицера"; }
	ref rT;
	makeref(rT, Characters[sti(NSClients[wID].Coop.Ps.npc)]);
	ref rO;
	makeref(rO, Characters[iOff]);
	string sId = Items[i].id;
	string sNm = sId;
	int iLng = LanguageOpenFile("ItemsDescribe.txt");
	if (CheckAttribute(&Items[i], "name")) { sNm = LanguageConvertString(iLng, Items[i].name); }
	LanguageCloseFile(iLng);
	float fW = 0.0;
	if (CheckAttribute(&Items[i], "Weight")) { fW = stf(Items[i].Weight); }
	int iP = 0;
	string sRes = "";
	if (bBuy)
	{
		if (GetCharacterFreeItem(rT, sId) <= 0) { return "Этого у торговца больше нет"; }
		iP = CoopItm_Price(i, PRICE_TYPE_BUY);
		if (iP > sti(pchar.money)) { return "Не хватает денег хоста: нужно " + iP; }
		if (GetItemsWeight(rO) + fW > makefloat(GetMaxItemsWeight(rO))) { return "Офицер столько не унесёт"; }
		TakeNItems(rT, sId, -1);
		TakeNItems(rO, sId, 1);
		pchar.money = sti(pchar.money) - iP;
		Statistic_AddValue(pchar, "Money_spend", iP);
		AddCharacterExpToSkill(pchar, "Commerce", iP / 700.0);
		WaitDate("", 0, 0, 0, 0, 5);
		sRes = "Куплено: " + sNm + " за " + iP;
	}
	else
	{
		if (GetCharacterFreeItem(rO, sId) <= 0) { return "Этого у вас нет (или оно надето)"; }
		iP = CoopItm_Price(i, PRICE_TYPE_SELL);
		TakeNItems(rO, sId, -1);
		TakeNItems(rT, sId, 1);
		pchar.money = sti(pchar.money) + iP;
		Statistic_AddValue(pchar, "Money_get", iP);
		AddCharacterExpToSkill(pchar, "Commerce", iP / 1000.0);
		WaitDate("", 0, 0, 0, 0, 5);
		sRes = "Продано: " + sNm + " за " + iP;
	}
	ref rCl = NetServer_GetClient(wID);		// the things of the officer go to his player (CoopHost_ItemsAgain)
	DeleteAttribute(rCl, "Coop.ItSent0");
	DeleteAttribute(rCl, "Coop.ItSent1");
	CoopHost_SendItems(wID, rO);
	Trace("COOP s70: item deal of " + wID + ": " + sRes);
	return sRes;
}

// ------------------------------------------------------------------------------------------------ s70: the cannons
// interface\cannons.c + interface\ship.c CanonsSetAll as one step: the cannons of a kind on every port of the ship of the
// player (his own one, else the one of the host); the old ones of another kind are sold
bool CoopCann_Open(int wID, int iStore)
{
	if (iStore < 0 || iStore >= STORE_QUANTITY) { return false; }
	CoopPs_Start(wID, "cann");
	NSClients[wID].Coop.Ps.store = iStore;
	CoopCann_Page(wID, "");
	Log_SetStringToLog(NSClients[wID].NickName + " меняет пушки за хоста");
	return true;
}

int CoopCann_Max(ref rC)
{
	return GetBortCannonsMaxQty(rC, "fcannon") + GetBortCannonsMaxQty(rC, "bcannon") + GetBortCannonsMaxQty(rC, "rcannon") + GetBortCannonsMaxQty(rC, "lcannon");
}

void CoopCann_Page(int wID, string sMsg)
{
	ref rS;
	makeref(rS, Stores[sti(NSClients[wID].Coop.Ps.store)]);
	int iC = CoopShop_Chr(wID);
	ref rC;
	makeref(rC, Characters[iC]);
	string sT = "";
	if (sMsg != "") { sT = sMsg + ". "; }
	sT = sT + "Пушки (за хоста). Деньги хоста: " + sti(pchar.money) + ". ";
	CoopPs_Clear(wID);
	if (sti(rC.Ship.Type) == SHIP_NOTUSED) { CoopPs_Link(wID, "Хватит, спасибо", "end"); CoopPs_Send(wID, sT + "Корабля нет."); return; }
	int iMax = CoopCann_Max(rC);
	int iNum = GetCannonsNum(rC);
	int iCT = sti(rC.Ship.Cannons.Type);
	string sShn = "";
	if (CheckAttribute(rC, "Ship.Name")) { sShn = rC.Ship.Name; }
	sT = sT + "Корабль «" + sShn + "»: ";
	if (iCT != CANNON_TYPE_NONECANNON && iNum > 0) { sT = sT + XI_ConvertString(GetCannonType(iCT)) + " " + GetCannonCaliber(iCT) + " фунтов, "; }
	sT = sT + iNum + " из " + iMax + " пушек, калибр до " + GetMaximumCaliber(rC) + ".";
	int i, iT, iHave, iNeed, iSQ, iPB, iCost, iUnits;
	string sGood;
	for (i=0; i<GOODS_QUANTITY; i++)
	{
		sGood = Goods[i].name;
		if (!CheckAttribute(rS, "Goods." + sGood + ".TradeType")) { continue; }
		if (sti(rS.Goods.(sGood).TradeType) != TRADE_TYPE_CANNONS) { continue; }
		if (!CheckAttribute(&Goods[i], "CannonIdx")) { continue; }
		iT = sti(Goods[i].CannonIdx);
		if (GetCannonCaliber(iT) > GetMaximumCaliber(rC)) { continue; }
		iSQ = GetStoreGoodsQuantity(rS, i);
		if (iSQ < 0) { iSQ = 0; }
		iHave = GetCargoGoods(rC, i);
		if (iT == iCT) { iHave = iHave + iNum; }
		iNeed = iMax - iHave;
		if (iNeed < 0) { iNeed = 0; }
		if (iNeed > iSQ && iHave < iMax) { if (iSQ + iHave <= 0) { continue; } }
		iUnits = sti(Goods[i].Units);
		if (iUnits < 1) { iUnits = 1; }
		iPB = GetStoreGoodsPrice(rS, i, PRICE_TYPE_BUY, pchar, 1);
		iCost = makeint(iPB * stf(iNeed) / iUnits + 0.5);
		CoopPs_Link(wID, "Поставить: " + XI_ConvertString(sGood) + " (в магазине " + iSQ + ", докупить " + iNeed + " - " + iCost + ")", "c:" + i);
	}
	if (iNum > 0) { CoopPs_Link(wID, "Снять и продать все пушки", "sellall"); }
	CoopPs_Link(wID, "Хватит, спасибо", "end");
	CoopPs_Send(wID, sT);
}

void CoopCann_Act(int wID, string sAct)
{
	string sMsg = "";
	if (sAct == "sellall") { sMsg = CoopCann_SellAll(wID); }
	if (strlen(sAct) > 2)
	{
		if (strcut(sAct, 0, 1) == "c:") { sMsg = CoopCann_Set(wID, sti(strcut(sAct, 2, strlen(sAct) - 1))); }
	}
	if (sMsg != "") { Log_SetStringToLog(NSClients[wID].NickName + ": " + sMsg); }
	CoopCann_Page(wID, sMsg);
}

// interface\ship.c SetCannonsToBort
void CoopCann_SetBort(ref chr, string sBort, int iQty)
{
	int iCur = GetBortCannonsQty(chr, sBort);
	int iMaxQ = GetBortCannonsMaxQty(chr, sBort);
	int i, iCenter, iLeft, iRight;
	string sAttr;
	bool bLeft;
	string sReal = "cannonr";
	if (sBort == "lcannon") { sReal = "cannonl"; }
	if (sBort == "fcannon") { sReal = "cannonf"; }
	if (sBort == "bcannon") { sReal = "cannonb"; }
	if (iQty > iMaxQ) { iQty = iMaxQ; }
	if (iQty < 0) { iQty = 0; }
	int idx = GetCannonGoodsIdxByType(sti(chr.Ship.Cannons.Type));
	if (idx < 0) { return; }
	int iDelta = iQty - iCur;
	if (iDelta > 0) { if (GetCargoGoods(chr, idx) < iDelta) { iQty = iCur + GetCargoGoods(chr, idx); } }
	if (iQty > iCur) { RemoveCharacterGoodsSelf(chr, idx, iQty - iCur); }
	else
	{
		if (iQty < iCur) { SetCharacterGoods(chr, idx, GetCargoGoods(chr, idx) + (iCur - iQty)); }
	}
	for (i=0; i<iMaxQ; i++)
	{
		sAttr = "c" + i;
		chr.Ship.Cannons.borts.(sBort).damages.(sAttr) = 1.0;
		chr.Ship.Cannons.borts.(sReal).damages.(sAttr) = 1.0;
	}
	if (iQty > 0)
	{
		iCenter = makeint(iMaxQ / 2);
		iLeft = iCenter - 1;
		iRight = iCenter;
		i = 0;
		bLeft = true;
		while (i < iQty)
		{
			if (bLeft)
			{
				if (iLeft >= 0) { sAttr = "c" + iLeft; iLeft--; }
				else { sAttr = "c" + iRight; iRight++; }
				if (iRight < iMaxQ) { bLeft = false; }
			}
			else
			{
				if (iRight < iMaxQ) { sAttr = "c" + iRight; iRight++; }
				else { sAttr = "c" + iLeft; iLeft--; }
				if (iLeft >= 0) { bLeft = true; }
			}
			chr.Ship.Cannons.borts.(sBort).damages.(sAttr) = 0.0;
			chr.Ship.Cannons.borts.(sReal).damages.(sAttr) = 0.0;
			i++;
		}
	}
	RecalculateCargoLoad(chr);
}

void CoopCann_AllOff(ref rC)
{
	CoopCann_SetBort(rC, "fcannon", 0);
	CoopCann_SetBort(rC, "bcannon", 0);
	CoopCann_SetBort(rC, "rcannon", 0);
	CoopCann_SetBort(rC, "lcannon", 0);
}

// interface\ship.c CanonsSetAll: the cannons of the hold onto the ports (the half of them on the right side first)
void CoopCann_SetAll(ref rC)
{
	int idx = GetCannonGoodsIdxByType(sti(rC.Ship.Cannons.Type));
	if (idx < 0) { return; }
	int iQty = GetCargoGoods(rC, idx);
	int iRb = GetBortCannonsMaxQty(rC, "rcannon");
	if (iRb > iQty / 2) { iRb = iQty / 2; }
	iQty = iQty - iRb;
	if (iQty < 0) { iQty = 0; }
	int iLb = GetBortCannonsMaxQty(rC, "lcannon");
	if (iLb > iQty) { iLb = iQty; }
	iQty = iQty - iLb;
	if (iQty < 0) { iQty = 0; }
	int iBb = GetBortCannonsMaxQty(rC, "bcannon");
	if (iBb > iQty) { iBb = iQty; }
	iQty = iQty - iBb;
	if (iQty < 0) { iQty = 0; }
	int iFb = GetBortCannonsMaxQty(rC, "fcannon");
	if (iFb > iQty) { iFb = iQty; }
	CoopCann_SetBort(rC, "fcannon", iFb);
	CoopCann_SetBort(rC, "bcannon", iBb);
	CoopCann_SetBort(rC, "rcannon", iRb);
	CoopCann_SetBort(rC, "lcannon", iLb);
}

// iQ cannons of the good iG out of the hold of rC into the store, the money to the host
int CoopCann_Sell(ref rS, ref rC, int iG, int iQ)
{
	if (iQ <= 0) { return 0; }
	if (iQ > GetCargoGoods(rC, iG)) { iQ = GetCargoGoods(rC, iG); }
	if (iQ <= 0) { return 0; }
	string sGood = Goods[iG].name;
	int iPS = 0;
	if (CheckAttribute(rS, "Goods." + sGood + ".TradeType")) { iPS = GetStoreGoodsPrice(rS, iG, PRICE_TYPE_SELL, pchar, 1); }
	int iUnits = sti(Goods[iG].Units);
	if (iUnits < 1) { iUnits = 1; }
	int iM = makeint(iPS * stf(iQ) / iUnits + 0.5);
	RemoveCharacterGoodsSelf(rC, iG, iQ);
	if (CheckAttribute(rS, "Goods." + sGood + ".TradeType"))
	{
		int iSQ = GetStoreGoodsQuantity(rS, iG);
		if (iSQ < 0) { iSQ = 0; }
		SetStoreGoods(rS, iG, iSQ + iQ);
	}
	pchar.money = sti(pchar.money) + iM;
	Statistic_AddValue(pchar, "Money_get", iM);
	AddCharacterExpToSkill(pchar, "Commerce", iM / 1200.0);
	RecalculateCargoLoad(rC);
	return iM;
}

string CoopCann_Set(int wID, int iG)
{
	if (iG < 0 || iG >= GOODS_QUANTITY) { return "Нет таких пушек"; }
	if (!CheckAttribute(&Goods[iG], "CannonIdx")) { return "Нет таких пушек"; }
	ref rS;
	makeref(rS, Stores[sti(NSClients[wID].Coop.Ps.store)]);
	int iC = CoopShop_Chr(wID);
	ref rC;
	makeref(rC, Characters[iC]);
	if (sti(rC.Ship.Type) == SHIP_NOTUSED) { return "Корабля нет"; }
	int iT = sti(Goods[iG].CannonIdx);
	if (GetCannonCaliber(iT) > GetMaximumCaliber(rC)) { return "Такой калибр корабль не несёт"; }
	int iMax = CoopCann_Max(rC);
	if (iMax <= 0) { return "У корабля нет орудийных портов"; }
	int iOldT = sti(rC.Ship.Cannons.Type);
	int iMounted = GetCannonsNum(rC);
	CoopCann_AllOff(rC);
	int iSold = 0;
	if (iOldT != iT && iOldT != CANNON_TYPE_NONECANNON)		// the old ones go to the store
	{
		int iOG = GetCannonGoodsIdxByType(iOldT);
		if (iOG >= 0) { iSold = CoopCann_Sell(rS, rC, iOG, iMounted); }
	}
	string sGood = Goods[iG].name;
	int iHave = GetCargoGoods(rC, iG);
	int iNeed = iMax - iHave;
	if (iNeed < 0) { iNeed = 0; }
	int iSQ = GetStoreGoodsQuantity(rS, iG);
	if (iSQ < 0) { iSQ = 0; }
	if (iNeed > iSQ) { iNeed = iSQ; }
	int iUnits = sti(Goods[iG].Units);
	if (iUnits < 1) { iUnits = 1; }
	int iPB = GetStoreGoodsPrice(rS, iG, PRICE_TYPE_BUY, pchar, 1);
	if (iPB > 0)
	{
		int iCan = makeint(stf(pchar.money) * iUnits / iPB);
		if (iNeed > iCan) { iNeed = iCan; }
	}
	int iCost = makeint(iPB * stf(iNeed) / iUnits + 0.5);
	if (iNeed > 0)
	{
		SetStoreGoods(rS, iG, iSQ - iNeed);
		rC.Ship.Cargo.Goods.(sGood) = iHave + iNeed;		// into this hold (not spread over the squadron)
		RecalculateCargoLoad(rC);
		pchar.money = sti(pchar.money) - iCost;
		Statistic_AddValue(pchar, "Money_spend", iCost);
		AddCharacterExpToSkill(pchar, "Commerce", iCost / 600.0);
	}
	rC.Ship.Cannons.Type = iT;
	CoopCann_SetAll(rC);
	WaitDate("", 0, 0, 0, 0, 30);
	string sRes = "Поставлено " + GetCannonsNum(rC) + " из " + iMax + ": " + XI_ConvertString(sGood) + ", куплено " + iNeed + " за " + iCost;
	if (iSold > 0) { sRes = sRes + ", старые проданы за " + iSold; }
	Trace("COOP s70: cannons of " + wID + ": " + sRes);
	return sRes;
}

string CoopCann_SellAll(int wID)
{
	ref rS;
	makeref(rS, Stores[sti(NSClients[wID].Coop.Ps.store)]);
	int iC = CoopShop_Chr(wID);
	ref rC;
	makeref(rC, Characters[iC]);
	if (sti(rC.Ship.Type) == SHIP_NOTUSED) { return "Корабля нет"; }
	int iT = sti(rC.Ship.Cannons.Type);
	int iMounted = GetCannonsNum(rC);
	if (iT == CANNON_TYPE_NONECANNON || iMounted <= 0) { return "Пушек нет"; }
	CoopCann_AllOff(rC);
	int iG = GetCannonGoodsIdxByType(iT);
	int iM = 0;
	if (iG >= 0) { iM = CoopCann_Sell(rS, rC, iG, iMounted); }
	WaitDate("", 0, 0, 0, 0, 30);
	return "Сняты и проданы " + iMounted + " пушек за " + iM;
}

// ------------------------------------------------------------------------------------------------ s70: the emblem of the sails
// interface\SailsGerald.c for the ship of the host (the shipyard dialog checks his ship)
bool CoopGerl_Open(int wID, int iNpc)
{
	if (iNpc < 0 || iNpc >= TOTAL_CHARACTERS) { return false; }
	if (sti(pchar.Ship.Type) == SHIP_NOTUSED) { return false; }
	CoopPs_Start(wID, "gerl");
	NSClients[wID].Coop.Ps.npc = iNpc;
	NSClients[wID].Coop.Ps.pg = 0;
	object oGf;
	int n = NFFindFiles(&oGf, "resource\textures\ships\gerald\", "*.tga.tx", false);
	int i;
	string sF;
	for (i=0; i<n; i++)
	{
		if (i >= 200) { break; }
		sF = "f" + i;
		NSClients[wID].Coop.Ps.F.(sF) = oGf.(sF).Name;
	}
	NSClients[wID].Coop.Ps.fn = i;
	CoopGerl_Page(wID, "");
	Log_SetStringToLog(NSClients[wID].NickName + " выбирает герб на паруса хоста");
	return true;
}

void CoopGerl_Page(int wID, string sMsg)
{
	ref rY;
	makeref(rY, Characters[sti(NSClients[wID].Coop.Ps.npc)]);
	int iPrice = GetSailsTuningPrice(pchar, rY, SAILSGERALD_PRICE_RATE);
	ref shref = GetRealShip(GetCharacterShipType(pchar));
	string sNow = "нет";
	if (CheckAttribute(shref, "ShipSails.Gerald_Name")) { sNow = shref.ShipSails.Gerald_Name; }
	string sT = "";
	if (sMsg != "") { sT = sMsg + ". "; }
	sT = sT + "Герб на паруса корабля хоста (за хоста). Цена " + iPrice + ", деньги хоста " + sti(pchar.money) + ". Сейчас: " + sNow + ".";
	CoopPs_Clear(wID);
	int n = sti(NSClients[wID].Coop.Ps.fn);
	int iPg = sti(NSClients[wID].Coop.Ps.pg);
	if (iPg * 12 >= n) { iPg = 0; NSClients[wID].Coop.Ps.pg = 0; }
	int i;
	string sF;
	for (i=iPg*12; i<n && i<iPg*12+12; i++)
	{
		sF = "f" + i;
		CoopPs_Link(wID, "Герб " + NSClients[wID].Coop.Ps.F.(sF), "g:" + i);
	}
	if (n > 12) { CoopPs_Link(wID, "Другие гербы...", "next"); }
	if (sNow != "нет") { CoopPs_Link(wID, "Убрать герб - " + iPrice, "clear"); }
	CoopPs_Link(wID, "Хватит, спасибо", "end");
	CoopPs_Send(wID, sT);
}

void CoopGerl_Act(int wID, string sAct)
{
	if (sAct == "next") { NSClients[wID].Coop.Ps.pg = sti(NSClients[wID].Coop.Ps.pg) + 1; CoopGerl_Page(wID, ""); return; }
	ref rY;
	makeref(rY, Characters[sti(NSClients[wID].Coop.Ps.npc)]);
	int iPrice = GetSailsTuningPrice(pchar, rY, SAILSGERALD_PRICE_RATE);
	string sMsg = "";
	if (sti(pchar.Ship.Type) == SHIP_NOTUSED) { CoopPs_End(wID, "У хоста нет корабля"); return; }
	ref shref = GetRealShip(GetCharacterShipType(pchar));
	if (iPrice > sti(pchar.money)) { sMsg = "Не хватает денег хоста"; }
	if (sMsg == "")
	{
		if (sAct == "clear")
		{
			AddMoneyToCharacter(pchar, -iPrice);
			DeleteAttribute(shref, "ShipSails.Gerald_Name");
			WaitDate("", 0, 0, 0, 1, 30);
			sMsg = "Герб убран";
		}
		if (strlen(sAct) > 2)
		{
			if (strcut(sAct, 0, 1) == "g:")
			{
				string sF = "f" + sti(strcut(sAct, 2, strlen(sAct) - 1));
				if (CheckAttribute(&NSClients[wID], "Coop.Ps.F." + sF))
				{
					shref.ShipSails.Gerald_Name = NSClients[wID].Coop.Ps.F.(sF);
					AddMoneyToCharacter(pchar, -iPrice);
					WaitDate("", 0, 0, 0, 1, 30);
					sMsg = "Герб " + shref.ShipSails.Gerald_Name + " на парусах";
				}
			}
		}
	}
	if (sMsg != "") { Log_SetStringToLog(NSClients[wID].NickName + ": " + sMsg); }
	CoopGerl_Page(wID, sMsg);
}

// ------------------------------------------------------------------------------------------------ s70: the repair at the shipyard
void CoopYard_RepLinks(int wID, ref rY)
{
	int iOff = CoopPg_Off(wID);
	if (iOff >= 0)
	{
		if (CoopYard_Has(&Characters[iOff])) { CoopYard_RepLink(wID, rY, &Characters[iOff], "rep0", "Починить свой корабль"); }
	}
	CoopYard_RepLink(wID, rY, pchar, "rep1", "Починить корабль хоста");
}

void CoopYard_RepLink(int wID, ref rY, ref rR, string sAct, string sLabel)
{
	if (!CheckAttribute(rR, "Ship.Type")) { return; }
	if (sti(rR.Ship.Type) == SHIP_NOTUSED) { return; }
	int iHp = makeint(GetHullPercent(rR));
	int iSp = makeint(GetSailPercent(rR));
	if (iHp >= 100 && iSp >= 100) { return; }
	int iRH = 100 - iHp;
	int iRS = 100 - iSp;
	if (iRH < 0) { iRH = 0; }
	if (iRS < 0) { iRS = 0; }
	int st = GetCharacterShipType(rR);
	int iCost = GetHullRepairCost(st, iRH, rY) + GetSailRepairCost(st, iRS, rY);
	CoopPs_Link(wID, sLabel + " (корпус " + iHp + "%, паруса " + iSp + "%) - " + iCost, sAct);
}

void CoopYard_RepAct(int wID, string sAct)
{
	ref rY;
	makeref(rY, Characters[sti(NSClients[wID].Coop.Ps.npc)]);
	string sRm = "";
	if (sAct == "rep1") { sRm = CoopYard_Repair(rY, pchar); }
	else
	{
		int iRO = CoopPg_Off(wID);
		if (iRO >= 0) { sRm = CoopYard_Repair(rY, &Characters[iRO]); }
	}
	if (sRm != "") { Log_SetStringToLog(NSClients[wID].NickName + ": " + sRm); }
	CoopYard_Page(wID, sRm);
}

// interface\shipyard.c ClickRepairArror (the sails first, then the hull, as far as the money goes) + RepairOk
string CoopYard_Repair(ref rY, ref rR)
{
	if (sti(rR.Ship.Type) == SHIP_NOTUSED) { return "Корабля нет"; }
	int st = GetCharacterShipType(rR);
	int iHp = makeint(GetHullPercent(rR));
	int iSp = makeint(GetSailPercent(rR));
	int iRH = 100 - iHp;
	int iRS = 100 - iSp;
	if (iRH < 0) { iRH = 0; }
	if (iRS < 0) { iRS = 0; }
	if (iRH == 0 && iRS == 0) { return "Корабль цел"; }
	int iMoney = sti(pchar.money);
	int iOne = 0;
	int iCS = GetSailRepairCost(st, iRS, rY);
	if (iCS > iMoney)
	{
		iOne = GetSailRepairCost(st, 1, rY);
		if (iOne < 1) { iOne = 1; }
		iRS = iMoney / iOne;
		iCS = GetSailRepairCost(st, iRS, rY);
	}
	int iCH = GetHullRepairCost(st, iRH, rY);
	if (iCS + iCH > iMoney)
	{
		iOne = GetHullRepairCost(st, 1, rY);
		if (iOne < 1) { iOne = 1; }
		iRH = (iMoney - iCS) / iOne;
		if (iRH < 0) { iRH = 0; }
		iCH = GetHullRepairCost(st, iRH, rY);
	}
	if (iRH <= 0 && iRS <= 0) { return "Не хватает денег хоста на ремонт"; }
	int iCls = GetCharacterShipClass(rR);
	float fRet = 0.0;
	if (iRH > 0)
	{
		AddCharacterExpToSkill(pchar, "Repair", (iRH * (7 - iCls) / 2.5));
		AddMoneyToCharacter(pchar, -iCH);
		fRet = ProcessHullRepair(rR, stf(iRH));
	}
	if (iRS > 0)
	{
		AddCharacterExpToSkill(pchar, "Repair", (iRS * (7 - iCls) / 3.5));
		AddMoneyToCharacter(pchar, -iCS);
		fRet = ProcessSailRepair(rR, stf(iRS));
	}
	if (iHp + iRH >= 100)
	{
		rR.ship.hp = GetCharacterShipHP(rR);
		DeleteAttribute(rR, "ship.blots");
	}
	if (iSp + iRS >= 100)
	{
		rR.ship.sp = GetCharacterShipSP(rR);
		DeleteAttribute(rR, "ship.sails");
		DeleteAttribute(rR, "ship.masts");
	}
	int iMin = (iRH + iRS) * (8 - iCls);
	if (iMin > 720) { iMin = 720; }
	if (iMin < 10) { iMin = 10; }
	WaitDate("", 0, 0, 0, iMin / 60, iMin - (iMin / 60) * 60);
	return "Ремонт: корпус +" + iRH + "%, паруса +" + iRS + "% за " + (iCH + iCS);
}

// ------------------------------------------------------------------------------------------------ s74
// the money / the reputation of the host for the dialogs in the game of a player (NSC_COOP_SOLOLEAD, NSC_COOP_LDLGREQ)
int CoopSolo_HostMoney()
{
	if (!CheckAttribute(pchar, "money")) { return 0; }
	int iM = sti(pchar.money);
	if (iM < 0) { iM = 0; }
	return iM;
}

int CoopSolo_HostRep()
{
	if (!CheckAttribute(pchar, "reputation")) { return 50; }
	int iR = makeint(stf(pchar.reputation));
	if (iR < 0) { iR = 0; }
	if (iR > 250) { iR = 250; }
	return iR;
}

// a player asks a dialog with the slot j of the leader of his own location: an encounter of the game of the leader (252,
// net\coop\CoopClient.c NetClient_CoopSoloEncTalk) talks there, the leader runs the dialog for him (dialog.c Dialog_CoopRemote
// act 11) and its pages come back here (CoopSolo_LDlgIn). True = taken
bool CoopSolo_LDlgWant(int wID, int iGen, int j)
{
	int wL = CoopSolo_Lead(wID);
	if (wL < 0 || wL == wID) { return false; }
	string sJ = "j" + j;
	if (!CheckAttribute(&NSClients[wL], "Coop.Solo.m." + sJ)) { return false; }
	if (sti(NSClients[wL].Coop.Solo.m.(sJ)) != 252) { return false; }
	if (!CoopHost_DlgOn()) { CoopHost_DlgPage(wID, true, "Хост не разрешил говорить за него (галочка при создании сервера)"); return true; }
	if (iGen != CoopPl_Gen(wID)) { CoopHost_DlgPage(wID, true, "Этот человек уже ушёл"); return true; }
	CoopSolo_LDlgStop(wID);
	if (iCoopDlgW == wID) { iCoopDlgW = -1; Event("Dialog_CoopRemote", "llll", 3, wID, 0, 0); }
	DeleteAttribute(&NSClients[wID], "Coop.Ps");
	NSClients[wID].Coop.LDlg = wL;
	NSClients[wID].Coop.LDlgAt = Net_GetTickCount();
	CoopSolo_LDlgSend(wL, 1, wID, j);
	Trace("COOP s74: " + NSClients[wID].NickName + " talks to the person " + j + " of the game of " + NSClients[wL].NickName + " (the leader runs the dialog)");
	return true;
}

void CoopSolo_LDlgSend(int wL, int iAct, int wFor, int iArg)
{
	if (wL < 0 || wL >= COOP_MAXCLIENTS) { return; }
	if (!sti(NSClients[wL].Use)) { return; }
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_COOP);
	NMAddByte(iSMsg, CH_NSC_COOP_LDLGREQ);
	NMAddByte(iSMsg, iAct);
	NMAddByte(iSMsg, wFor);
	NMAddByte(iSMsg, iArg);
	NMAddDword(iSMsg, CoopSolo_HostMoney());
	NMAddByte(iSMsg, CoopSolo_HostRep());
	NetServer_SendMessage(wL, iSMsg, true);
	NMDelete(iSMsg);
}

// a link / the end of the player goes to the leader that runs his dialog
void CoopSolo_LDlgFwd(int wID, int iAct, int iArg)
{
	int wL = sti(NSClients[wID].Coop.LDlg);
	NSClients[wID].Coop.LDlgAt = Net_GetTickCount();
	if (iAct == 3) { DeleteAttribute(&NSClients[wID], "Coop.LDlg"); }
	CoopSolo_LDlgSend(wL, iAct, wID, iArg);
}

void CoopSolo_LDlgStop(int wID)
{
	if (wID < 0 || wID >= COOP_MAXCLIENTS) { return; }
	if (!CheckAttribute(&NSClients[wID], "Coop.LDlg")) { return; }
	int wL = sti(NSClients[wID].Coop.LDlg);
	DeleteAttribute(&NSClients[wID], "Coop.LDlg");
	DeleteAttribute(&NSClients[wID], "Coop.LDlgBuf");
	CoopSolo_LDlgSend(wL, 3, wID, 0);
}

// a page of the leader (the records of CoopHost_DlgPage, in parts of 90): it goes to the player as a page of the host
void CoopSolo_LDlgIn(int wL, int iMsg)
{
	int wFor = NMGetByte(iMsg);
	int iFirst = NMGetByte(iMsg);
	int iLast = NMGetByte(iMsg);
	string sPart = NMGetString(iMsg);
	if (wFor < 0 || wFor >= COOP_MAXCLIENTS) { return; }
	if (!CheckAttribute(&NSClients[wFor], "Coop.LDlg")) { return; }
	if (sti(NSClients[wFor].Coop.LDlg) != wL) { return; }
	if (iFirst == 1 || !CheckAttribute(&NSClients[wFor], "Coop.LDlgBuf")) { NSClients[wFor].Coop.LDlgBuf = ""; }
	NSClients[wFor].Coop.LDlgBuf = NSClients[wFor].Coop.LDlgBuf + sPart;
	NSClients[wFor].Coop.LDlgAt = Net_GetTickCount();
	if (iLast != 1) { return; }
	string sPg = NSClients[wFor].Coop.LDlgBuf;
	DeleteAttribute(&NSClients[wFor], "Coop.LDlgBuf");
	if (sPg == "") { return; }
	if (findSubStr(sPg, "end=1~", 0) == 0)
	{
		DeleteAttribute(&NSClients[wFor], "Coop.LDlg");
		Trace("COOP s74: the dialog of " + NSClients[wFor].NickName + " in the game of " + NSClients[wL].NickName + " ends");
	}
	NSClients[wFor].Coop.PgBuf = sPg;
	NSClients[wFor].Coop.PgPos = 0;
	NSClients[wFor].Coop.PgId = CH_DLG_PAGE;
}

// the leader has gone (another one leads, the player has left) / 3 minutes without a word: the dialog ends
void CoopSolo_LDlgTick(int iNow)
{
	int wL, iAgo;
	string sWhy;
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CheckAttribute(&NSClients[i], "Coop.LDlg")) { continue; }
		wL = sti(NSClients[i].Coop.LDlg);
		sWhy = "";
		if (!CoopSolo_Is(i)) { sWhy = "Собеседник ушёл"; }
		else { if (CoopSolo_Lead(i) != wL) { sWhy = "Собеседник ушёл"; } }
		iAgo = iNow - sti(NSClients[i].Coop.LDlgAt);
		if (iAgo > 180000 || iAgo < 0) { sWhy = "Разговор закрыт: 3 минуты без ответа"; }
		if (sWhy == "") { continue; }
		CoopSolo_LDlgStop(i);
		if (sti(NSClients[i].Use)) { CoopHost_DlgPage(i, true, sWhy); }
		Trace("COOP s74: the dialog of " + i + " through the leader " + wL + " closed: " + sWhy);
	}
}

// what a dialog in the game of a player has changed besides the things he got (those come in NSC_COOP_LOOT): kind 1 the money
// the host gives, 2 the reputation of the host (+100), 3 a thing of the officer given away, 4 a thing put into the box asked
void CoopSolo_FxIn(int wID, int iMsg)
{
	int wFor = NMGetByte(iMsg);
	int iK = NMGetByte(iMsg);
	int iV = NMGetDword(iMsg);
	string sId = NMGetString(iMsg);
	int wTo = wID;
	if (wFor != 255 && wFor != wID)
	{
		if (!CoopSolo_Peer(wID, wFor)) { return; }
		if (CoopSolo_Lead(wID) != wID) { return; }
		wTo = wFor;
	}
	if (wTo < 0 || wTo >= COOP_MAXCLIENTS) { return; }
	int q, iH, iOff;
	if (iK == 1)
	{
		q = iV;
		iH = CoopSolo_HostMoney();
		if (q > iH) { q = iH; }
		if (q <= 0) { return; }
		AddMoneyToCharacter(pchar, -q);
		CoopHost_CmdAnswer(wTo, "Отдано из казны хоста: " + q);
		Log_Info("Кооп: " + NSClients[wTo].NickName + " отдал в разговоре " + q + " из вашей казны");
		Trace("COOP s74: the dialog of " + NSClients[wTo].NickName + " takes " + q + " of the money of the host");
		return;
	}
	if (iK == 2)
	{
		q = iV - 100;
		if (q == 0) { return; }
		ChangeCharacterReputation(pchar, makefloat(q));
		Log_Info("Кооп: репутация хоста изменилась на " + q + " (разговор " + NSClients[wTo].NickName + ")");
		Trace("COOP s74: the dialog of " + NSClients[wTo].NickName + " changes the reputation of the host by " + q);
		return;
	}
	if (iK != 3 && iK != 4) { return; }
	iOff = CoopLand_OffChr(wTo);
	if (iOff < 0) { return; }
	if (FindItem(sId) < 0) { return; }
	ref chO = GetCharacter(iOff);
	iH = GetCharacterItem(chO, sId);
	q = iV;
	if (q > iH) { q = iH; }
	if (q <= 0) { return; }
	TakeNItems(chO, sId, -q);
	if (iK == 4) { CoopSolo_BoxPut(wTo, sId, q); }
	ref rC = NetServer_GetClient(wTo);
	DeleteAttribute(rC, "Coop.ItSent0");
	DeleteAttribute(rC, "Coop.ItSent1");
	CoopHost_SendItems(wTo, chO);
	if (iK == 3) { CoopHost_CmdAnswer(wTo, "Отдано в разговоре: " + CoopHost_ItemName(sId) + " x" + q); }
	else { CoopHost_CmdAnswer(wTo, "Положено в сундук: " + CoopHost_ItemName(sId) + " x" + q); }
	Trace("COOP s74: " + NSClients[wTo].NickName + " gives " + sId + " x" + q + " (kind " + iK + ")");
}

// ---------------------------------------------------------------- s74: the boxes of the host
// the host has the contents of that box: he stands there (his boxes are live), a quest box of his, a box filled before and its
// time of a new filling has not come (single player fills the boxes at the load of the location, itemLogic.c Box_OnLoadLocation)
bool CoopSolo_BoxHas(int idx, string sB)
{
	if (FindLoadedLocation() == idx) { return true; }
	ref rL;
	makeref(rL, Locations[idx]);
	if (SetLocationQuestBox(rL, sB)) { return true; }
	if (!CheckAttribute(rL, sB)) { return false; }
	if (findSubStr(sB, "private", 0) == 0) { return CheckAttribute(rL, sB + ".items"); }
	string sT = rL.(sB);
	if (sT == "") { return false; }
	float fNow = Items_MakeTime(GetTime(), GetDataDay(), GetDataMonth(), GetDataYear());
	if ((stf(sT) + SPAWN_TIME) < fNow) { return false; }
	return true;
}

void CoopSolo_BoxHead(int iSMsg, int idx, string sB, int iKind, int iFirst, int iLast, int iMon, int n)
{
	NMAddByte(iSMsg, CH_NC_COOP);
	NMAddByte(iSMsg, CH_NSC_COOP_BOXC);
	NMAddWord(iSMsg, idx);
	NMAddString(iSMsg, sB, 16);
	NMAddByte(iSMsg, iKind);
	NMAddByte(iSMsg, iFirst);
	NMAddByte(iSMsg, iLast);
	NMAddDword(iSMsg, iMon);
	NMAddByte(iSMsg, n);
}

void CoopSolo_BoxAsk(int wID, int iMsg)
{
	int idx = NMGetWord(iMsg);
	string sB = NMGetString(iMsg);
	if (wID < 0 || wID >= COOP_MAXCLIENTS) { return; }
	DeleteAttribute(&NSClients[wID], "Coop.Box");
	int iSMsg;
	string sPl = "";
	if (CoopSolo_Is(wID)) { sPl = NSClients[wID].Coop.Solo; }
	else { if (CheckAttribute(pchar, "location")) { sPl = pchar.location; } }
	bool bOk = true;
	if (sB == "" || idx < 0 || idx >= nLocationsNum) { bOk = false; }
	if (bOk) { if (Locations[idx].id != sPl) { bOk = false; } }
	if (!bOk)
	{
		iSMsg = NMCreate();
		CoopSolo_BoxHead(iSMsg, idx, sB, 2, 1, 1, 0, 0);
		NetServer_SendMessage(wID, iSMsg, true);
		NMDelete(iSMsg);
		Trace("COOP s74: the box " + sB + " of the location " + idx + " is not where " + NSClients[wID].NickName + " is (" + sPl + ")");
		return;
	}
	NSClients[wID].Coop.Box.loc = idx;
	NSClients[wID].Coop.Box.name = sB;
	if (!CoopSolo_BoxHas(idx, sB))
	{
		iSMsg = NMCreate();
		CoopSolo_BoxHead(iSMsg, idx, sB, 1, 1, 1, 0, 0);
		NetServer_SendMessage(wID, iSMsg, true);
		NMDelete(iSMsg);
		Trace("COOP s74: the host has nothing for the box " + sB + " of " + Locations[idx].id + ": the game of " + NSClients[wID].NickName + " fills it");
		return;
	}
	CoopSolo_BoxSend(wID, idx, sB);
}

// the contents of the box of the host (the made things as their base items: the game of the player has no such)
void CoopSolo_BoxSend(int wID, int idx, string sB)
{
	object oRw;
	int nR = 0;
	int i, n, q, qP, k, iEnd, iItm, iSMsg, iFirst, iLast;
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
			iItm = GetItemIndex(sId);
			if (iItm < 0) { continue; }
			sBase = sId;
			if (CheckAttribute(&Items[iItm], "DefItemID")) { sBase = Items[iItm].DefItemID; }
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
		iSMsg = NMCreate();
		CoopSolo_BoxHead(iSMsg, idx, sB, 0, 1, 1, iMon, 0);
		NetServer_SendMessage(wID, iSMsg, true);
		NMDelete(iSMsg);
	}
	k = 0;
	while (k < nR)
	{
		iEnd = k + 4;
		if (iEnd > nR) { iEnd = nR; }
		iFirst = 0;
		if (k == 0) { iFirst = 1; }
		iLast = 0;
		if (iEnd == nR) { iLast = 1; }
		iSMsg = NMCreate();
		CoopSolo_BoxHead(iSMsg, idx, sB, 0, iFirst, iLast, iMon, iEnd - k);
		for (i=k; i<iEnd; i++)
		{
			sR = "r" + i;
			NMAddString(iSMsg, oRw.(sR).id, 24);
			NMAddWord(iSMsg, sti(oRw.(sR).q));
		}
		NetServer_SendMessage(wID, iSMsg, true);
		NMDelete(iSMsg);
		k = iEnd;
	}
	Trace("COOP s74: the box " + sB + " of " + Locations[idx].id + " to " + NSClients[wID].NickName + ": " + nR + " records, money " + iMon);
}

// the contents the game of the player has made for a box the host had none for: now they are the ones of the host
void CoopSolo_BoxUp(int wID, int iMsg)
{
	int idx = NMGetWord(iMsg);
	string sB = NMGetString(iMsg);
	int iFirst = NMGetByte(iMsg);
	int iLast = NMGetByte(iMsg);
	int iMon = NMGetDword(iMsg);
	int n = NMGetByte(iMsg);
	if (wID < 0 || wID >= COOP_MAXCLIENTS) { return; }
	bool bOk = true;
	if (!CheckAttribute(&NSClients[wID], "Coop.Box.name")) { bOk = false; }
	else
	{
		if (sti(NSClients[wID].Coop.Box.loc) != idx) { bOk = false; }
		if (NSClients[wID].Coop.Box.name != sB) { bOk = false; }
	}
	if (bOk && iFirst == 1)
	{
		DeleteAttribute(&Locations[idx], sB + ".items");
		Locations[idx].(sB).items = "";
		Locations[idx].(sB).money = iMon;
	}
	int i, q;
	string sId;
	for (i=0; i<n; i++)
	{
		sId = NMGetString(iMsg);
		q = NMGetWord(iMsg);
		if (!bOk) { continue; }
		if (q <= 0) { continue; }
		if (FindItem(sId) < 0) { continue; }
		if (!CheckAttribute(&Locations[idx], sB + ".items")) { Locations[idx].(sB).items = ""; }
		if (CheckAttribute(&Locations[idx], sB + ".items." + sId)) { Locations[idx].(sB).items.(sId) = sti(Locations[idx].(sB).items.(sId)) + q; }
		else { Locations[idx].(sB).items.(sId) = q; }
	}
	if (!bOk) { return; }
	if (iLast != 1) { return; }
	if (findSubStr(sB, "private", 0) != 0) { Locations[idx].(sB) = Items_MakeTime(GetTime(), GetDataDay(), GetDataMonth(), GetDataYear()); }
	Trace("COOP s74: the box " + sB + " of " + Locations[idx].id + " is filled by the game of " + NSClients[wID].NickName);
	CoopSolo_BoxSend(wID, idx, sB);
}

// things of the box a player has asked leave it (the made things of the host count by their base items): what was there
int CoopSolo_BoxTake(int wID, string sBase, int q)
{
	if (!CheckAttribute(&NSClients[wID], "Coop.Box.name")) { return 0; }
	int idx = sti(NSClients[wID].Coop.Box.loc);
	string sB = NSClients[wID].Coop.Box.name;
	if (!CheckAttribute(&Locations[idx], sB + ".items")) { return 0; }
	aref arI, arA;
	makearef(arI, Locations[idx].(sB).items);
	int iGot = 0;
	int n = GetAttributesNum(arI);
	int i, iH, iT, iItm;
	string sId, sB2;
	for (i=n-1; i>=0; i--)
	{
		if (iGot >= q) { break; }
		arA = GetAttributeN(arI, i);
		sId = GetAttributeName(arA);
		sB2 = sId;
		iItm = GetItemIndex(sId);
		if (iItm >= 0) { if (CheckAttribute(&Items[iItm], "DefItemID")) { sB2 = Items[iItm].DefItemID; } }
		if (sB2 != sBase) { continue; }
		iH = sti(GetAttributeValue(arA));
		iT = q - iGot;
		if (iT > iH) { iT = iH; }
		iGot = iGot + iT;
		if (iH - iT <= 0) { DeleteAttribute(arI, sId); }
		else { arI.(sId) = iH - iT; }
	}
	return iGot;
}

int CoopSolo_BoxMoney(int wID, int q)
{
	if (!CheckAttribute(&NSClients[wID], "Coop.Box.name")) { return 0; }
	int idx = sti(NSClients[wID].Coop.Box.loc);
	string sB = NSClients[wID].Coop.Box.name;
	if (!CheckAttribute(&Locations[idx], sB + ".money")) { return 0; }
	int iH = sti(Locations[idx].(sB).money);
	if (q > iH) { q = iH; }
	if (q < 0) { q = 0; }
	Locations[idx].(sB).money = iH - q;
	return q;
}

void CoopSolo_BoxPut(int wID, string sId, int q)
{
	if (!CheckAttribute(&NSClients[wID], "Coop.Box.name")) { return; }
	int idx = sti(NSClients[wID].Coop.Box.loc);
	string sB = NSClients[wID].Coop.Box.name;
	if (!CheckAttribute(&Locations[idx], sB + ".items")) { Locations[idx].(sB).items = ""; }
	if (CheckAttribute(&Locations[idx], sB + ".items." + sId)) { Locations[idx].(sB).items.(sId) = sti(Locations[idx].(sB).items.(sId)) + q; }
	else { Locations[idx].(sB).items.(sId) = q; }
}

// ================================================================================================
// s75: a player without a ship of his own walks the ship of the host while the host sails (net\coop\CoopClient.c
// NetClient_CoopWalk*): the cabin of the host is his own location (Coop.Solo.Ship); the hold has a ladder to the deck with
// the sailors of the crew (GPK\ShipWalk.c, called by Event: an old main segment has no ShipWalk_*). The host at the map /
// ashore takes them back; the host coming into the cabin / the hold / the deck meets them there (CoopSolo_HostIn)
// ================================================================================================
bool CoopWalk_Is(int wID)
{
	if (!CoopSolo_Is(wID)) { return false; }
	return CheckAttribute(&NSClients[wID], "Coop.Solo.Ship");
}

bool CoopWalk_HostSea()
{
	if (IsEntity(&worldMap)) { return false; }
	return bSeaActive;
}

void CoopWalk_Req(int wID, int iAct)
{
	if (wID < 0 || wID >= COOP_MAXCLIENTS) { return; }
	string sNick = NSClients[wID].NickName;
	if (iAct == 2)
	{
		if (!CoopSolo_Is(wID)) { return; }
		if (bSeaActive && !bCabinStarted && !bDeckBoatStarted && !bAbordageStarted) { CoopSolo_Back(wID); }
		else { CoopSolo_Leave(wID, "", false); }
		CoopHost_ChatSys(sNick + " поднялся к хосту");
		return;
	}
	string sWhy = "";
	if (!CoopWalk_HostSea()) { sWhy = "хост не в море"; }
	if (sWhy == "") { if (bAbordageStarted || bDeckBoatStarted) { sWhy = "хост сейчас не у руля"; } }
	if (sWhy == "") { if (CoopSolo_Is(wID)) { sWhy = "-"; } }
	if (sWhy == "") { if (GetCharacterShipType(pchar) == SHIP_NOTUSED) { sWhy = "у хоста нет корабля"; } }
	if (sWhy == "") { if (CoopSea_OwnSlot(wID) != 255) { sWhy = "у вас свой корабль"; } }
	string sCab = "";
	if (sWhy == "")
	{
		Set_My_Cabin();
		sCab = Get_My_Cabin();
		if (FindLocation(sCab) < 0) { sWhy = "у корабля нет каюты"; }
	}
	if (sWhy != "")
	{
		if (sWhy != "-") { CoopHost_ChatSys(sNick + ": в каюту нельзя - " + sWhy); }
		Trace("COOP s75: ship walk of " + wID + " refused: " + sWhy);
		return;
	}
	SetEventHandler("ShipWalk_PrepareEv", "ShipWalk_PrepareEv", 0);
	Event("ShipWalk_PrepareEv");		// GPK\ShipWalk.c: the ladder of the hold, the sailors on the deck
	DelEventHandler("ShipWalk_PrepareEv", "ShipWalk_PrepareEv");
	CoopSolo_Enter(wID, sCab, "reload1");
	NSClients[wID].Coop.Solo.Ship = 1;
	CoopHost_ChatSys(sNick + " спустился в каюту хоста (каюта, трюм, палуба; назад - Enter или /host)");
	Trace("COOP s75: " + sNick + " walks the ship of the host from " + sCab);
}

// ================================================================================================
// s77: the store window of a player trades with any ship of the squadron of the host (his own one, the host's, the companions),
// as the window of the host does (interface\store.c SHIPS_SCROLL): the page tells them (sh<n> = slot|type|name|face, shc the one
// that trades), op 5 picks another (arg = the slot of the companion)
// ================================================================================================
int CoopShop_SlotChr(int k)
{
	if (k < 0 || k >= COMPANION_MAX) { return -1; }
	int cn = GetCompanionIndex(pchar, k);
	if (cn < 0 || cn >= TOTAL_CHARACTERS) { return -1; }
	if (!CheckAttribute(&Characters[cn], "Ship.Type")) { return -1; }
	if (sti(Characters[cn].Ship.Type) == SHIP_NOTUSED) { return -1; }
	return cn;
}

void CoopShop_ShipsKv(int iCur)
{
	int n = 0;
	int k, cn, iT;
	string sNm, sFace;
	for (k=0; k<COMPANION_MAX; k++)
	{
		cn = CoopShop_SlotChr(k);
		if (cn < 0) { continue; }
		iT = sti(RealShips[sti(Characters[cn].Ship.Type)].basetype);
		sNm = "";
		if (CheckAttribute(&Characters[cn], "Ship.Name")) { sNm = Characters[cn].Ship.Name; }
		sFace = "0";
		if (CheckAttribute(&Characters[cn], "FaceId")) { sFace = Characters[cn].FaceId; }
		CoopPg_Kv("sh" + n, "" + k + "|" + iT + "|" + sNm + "|" + sFace);
		if (cn == iCur) { CoopPg_Kv("shc", "" + n); }
		n++;
	}
	CoopPg_Kv("shn", "" + n);
}

void CoopShop_ShipSel(int wID, int k)
{
	int cn = CoopShop_SlotChr(k);
	if (cn < 0) { CoopShop_Page(wID, "Этого корабля уже нет в эскадре"); return; }
	NSClients[wID].Coop.StoreShip = k;
	string sNm = "";
	if (CheckAttribute(&Characters[cn], "Ship.Name")) { sNm = Characters[cn].Ship.Name; }
	CoopShop_Page(wID, "Торгуем с корабля «" + sNm + "»");
}

// ================================================================================================
// s77: the item trader as a window on the client of the player (net\interfaces\CoopItTrade.c, page 11): the things of the trader
// and of the officer of the player (his inventory); a deal (NSC_COOP_REMOTE kind 3) moves the things between them, the money is
// the host's (the prices of CoopItm_Price)
// ================================================================================================
bool CoopItw_Open(int wID, int iNpc)
{
	if (iNpc < 0 || iNpc >= TOTAL_CHARACTERS) { return false; }
	if (CoopPg_Off(wID) < 0) { return false; }
	NSClients[wID].Coop.Itw = iNpc;
	NSClients[wID].Coop.ItwGen = CoopPl_Gen(wID);
	CoopItw_Page(wID, "");
	Log_SetStringToLog(NSClients[wID].NickName + " торгует вещами от вашего имени");
	return true;
}

void CoopItw_Page(int wID, string sMsg)
{
	if (!CheckAttribute(&NSClients[wID], "Coop.Itw")) { return; }
	int iT = sti(NSClients[wID].Coop.Itw);
	int iOff = CoopPg_Off(wID);
	if (iOff < 0 || iT < 0 || iT >= TOTAL_CHARACTERS) { CoopItw_End(wID, "Нет вашего офицера"); return; }
	ref rT;
	makeref(rT, Characters[iT]);
	ref rO;
	makeref(rO, Characters[iOff]);
	sCoopPg = "";
	CoopPg_Kv("money", "" + CoopGame_Money(rO));		// s78: his own money
	CoopPg_Kv("w", "" + makeint(GetItemsWeight(rO) + 0.5));
	CoopPg_Kv("wmax", "" + GetMaxItemsWeight(rO));
	if (CheckAttribute(rO, "FaceId")) { CoopPg_Kv("face", "" + rO.FaceId); }
	if (CheckAttribute(rT, "FaceId")) { CoopPg_Kv("tface", "" + rT.FaceId); }
	CoopPg_Kv("tname", GetFullName(rT));
	CoopPg_Kv("msg", sMsg);
	int n = 1;
	int i, j, iQm, iQt, iPic;
	string sId, sTex, sNm;
	float fW;
	for (j=0; j<TOTAL_ITEMS; j++)
	{
		// as the window of single player: the generated things first
		i = j + ITEMS_QUANTITY;
		if (i >= TOTAL_ITEMS) { i = j - (TOTAL_ITEMS - ITEMS_QUANTITY); }
		if (!CheckAttribute(&Items[i], "ID")) { continue; }
		sId = Items[i].id;
		iQm = GetCharacterFreeItem(rO, sId);
		iQt = GetCharacterFreeItem(rT, sId);
		if (iQm <= 0 && iQt <= 0) { continue; }
		if (n > 120) { break; }
		sTex = "";
		if (CheckAttribute(&Items[i], "picTexture")) { sTex = Items[i].picTexture; }
		iPic = 0;
		if (CheckAttribute(&Items[i], "picIndex")) { iPic = sti(Items[i].picIndex); }
		sNm = sId;
		if (CheckAttribute(&Items[i], "name")) { sNm = Items[i].name; }
		fW = 0.0;
		if (CheckAttribute(&Items[i], "Weight")) { fW = stf(Items[i].Weight); }
		CoopPg_Kv("i" + n, "" + i + "|" + sId + "|" + sTex + "|" + iPic + "|" + sNm + "|" + fW + "|" + iQm + "|" + iQt + "|" + CoopItm_Price(i, PRICE_TYPE_BUY) + "|" + CoopItm_Price(i, PRICE_TYPE_SELL));
		n++;
	}
	CoopPg_Kv("ok", "1");
	NSClients[wID].Coop.PgBuf = sCoopPg;
	NSClients[wID].Coop.PgPos = 0;
	NSClients[wID].Coop.PgId = CH_ITW_PAGE;
	sCoopPg = "";
}

void CoopItw_End(int wID, string sWhy)
{
	DeleteAttribute(&NSClients[wID], "Coop.Itw");
	sCoopPg = "";
	CoopPg_Kv("end", "1");
	CoopPg_Kv("msg", sWhy);
	CoopPg_Kv("ok", "1");
	NSClients[wID].Coop.PgBuf = sCoopPg;
	NSClients[wID].Coop.PgPos = 0;
	NSClients[wID].Coop.PgId = CH_ITW_PAGE;
	sCoopPg = "";
}

// the window closes when the host or the player leaves the location
void CoopItw_Tick()
{
	string sWhy;
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CheckAttribute(&NSClients[i], "Coop.Itw")) { continue; }
		if (!sti(NSClients[i].Use)) { DeleteAttribute(&NSClients[i], "Coop.Itw"); continue; }
		sWhy = "";
		if (bSeaActive && !bAbordageStarted) { sWhy = "Хост ушёл в море"; }
		if (IsEntity(&worldMap)) { sWhy = "Хост на карте"; }
		if (CheckAttribute(&NSClients[i], "Coop.ItwGen")) { if (sti(NSClients[i].Coop.ItwGen) != CoopPl_Gen(i)) { sWhy = "Торговец остался в другой локации"; } }
		if (sWhy != "") { CoopItw_End(i, sWhy); }
	}
}

// op 1 buy, 2 sell iQ pieces of the item iArg (sId: its id on the page); 3 the window is closed
void CoopItw_Op(int wID, int iOp, int iArg, int iQ, string sId)
{
	if (wID < 0 || wID >= COOP_MAXCLIENTS) { return; }
	if (!CheckAttribute(&NSClients[wID], "Coop.Itw")) { if (iOp != 3) { CoopItw_End(wID, "Торговля закрыта"); } return; }
	if (iOp == 3) { DeleteAttribute(&NSClients[wID], "Coop.Itw"); return; }
	if (iOp != 1 && iOp != 2) { CoopItw_Page(wID, ""); return; }
	bool bBuy = false;
	if (iOp == 1) { bBuy = true; }
	string sMsg = CoopItw_Deal(wID, iArg, bBuy, iQ, sId);
	if (sMsg != "") { Log_SetStringToLog(NSClients[wID].NickName + ": " + sMsg); }
	CoopItw_Page(wID, sMsg);
}

string CoopItw_Deal(int wID, int i, bool bBuy, int q, string sWant)
{
	if (i < 0 || i >= TOTAL_ITEMS) { return "Нет такой вещи"; }
	if (!CheckAttribute(&Items[i], "ID")) { return "Нет такой вещи"; }
	string sId = Items[i].id;
	if (sWant != "") { if (sWant != sId) { return "Список устарел: выберите ещё раз"; } }
	int iOff = CoopPg_Off(wID);
	if (iOff < 0) { return "Нет вашего офицера"; }
	int iT = sti(NSClients[wID].Coop.Itw);
	if (iT < 0 || iT >= TOTAL_CHARACTERS) { return "Нет торговца"; }
	ref rT;
	makeref(rT, Characters[iT]);
	ref rO;
	makeref(rO, Characters[iOff]);
	string sNm = sId;
	int iLng = LanguageOpenFile("ItemsDescribe.txt");
	if (CheckAttribute(&Items[i], "name")) { sNm = LanguageConvertString(iLng, Items[i].name); }
	LanguageCloseFile(iLng);
	float fW = 0.0;
	if (CheckAttribute(&Items[i], "Weight")) { fW = stf(Items[i].Weight); }
	if (q < 1) { q = 1; }
	int iP, iK, iSum;
	string sRes = "";
	if (bBuy)
	{
		iK = GetCharacterFreeItem(rT, sId);
		if (q > iK) { q = iK; }
		if (q <= 0) { return "Этого у торговца больше нет"; }
		iP = CoopItm_Price(i, PRICE_TYPE_BUY);
		if (iP > 0)
		{
			iK = CoopGame_Money(rO) / iP;		// s78: the own money of the player
			if (q > iK) { q = iK; }
		}
		if (q <= 0) { return "Не хватает ваших денег: нужно " + iP; }
		if (fW > 0.0)
		{
			iK = makeint((makefloat(GetMaxItemsWeight(rO)) - GetItemsWeight(rO)) / fW + 0.001);
			if (q > iK) { q = iK; }
		}
		if (q <= 0) { return "Вы столько не унесёте"; }
		iSum = iP * q;
		TakeNItems(rT, sId, -q);
		TakeNItems(rO, sId, q);
		rO.money = CoopGame_Money(rO) - iSum;
		AddCharacterExpToSkill(rO, "Commerce", iSum / 700.0);
		sRes = "Куплено: " + sNm + " x" + q + " за " + iSum;
	}
	else
	{
		iK = GetCharacterFreeItem(rO, sId);
		if (q > iK) { q = iK; }
		if (q <= 0) { return "Этого у вас нет (или оно надето)"; }
		iP = CoopItm_Price(i, PRICE_TYPE_SELL);
		iSum = iP * q;
		TakeNItems(rO, sId, -q);
		TakeNItems(rT, sId, q);
		rO.money = CoopGame_Money(rO) + iSum;
		AddCharacterExpToSkill(rO, "Commerce", iSum / 1000.0);
		sRes = "Продано: " + sNm + " x" + q + " за " + iSum;
	}
	WaitDate("", 0, 0, 0, 0, 5);
	ref rCl = NetServer_GetClient(wID);		// the things of the officer go to his player (CoopHost_ItemsAgain)
	DeleteAttribute(rCl, "Coop.ItSent0");
	DeleteAttribute(rCl, "Coop.ItSent1");
	CoopHost_SendItems(wID, rO);
	Trace("COOP s77: item deal of " + wID + ": " + sRes);
	return sRes;
}

// s77: the host has gone into another location (CoopLand_Begin): with the switch "the players act for the host" the players of
// their own locations come to him (the walkers of his ship stay: he sails)
void CoopSolo_HostMoved(string sLoc)
{
	if (!CoopHost_DlgOn()) { return; }
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopSolo_Is(i)) { continue; }
		if (CoopWalk_Is(i)) { continue; }
		if (NSClients[i].Coop.Solo == sLoc) { continue; }
		CoopSolo_Leave(i, "", false);
		CoopHost_ChatSys(NSClients[i].NickName + " идёт к хосту");
	}
}

// ================================================================================================
// s78: what a player says in the name of the host goes to the chat of the host too (CoopHost_DlgEv sends it to the players)
// ================================================================================================
void CoopHost_DlgOwnChat(int iK, string sWho, string sT)
{
	if (iCoopDlgW < 0 || iCoopDlgW >= COOP_MAXCLIENTS) { return; }
	string sL = sT;
	if (strlen(sL) > 170) { sL = strcut(sL, 0, 166) + "..."; }
	if (iK == 0) { sL = NSClients[iCoopDlgW].NickName + " (за вас): " + sL; }
	else { sL = "[" + sWho + "] " + sL; }
	NetClient_ChatHistoryAdd(sL);
	if (!IsEntity(&NCSay)) { return; }
	NCSay.Color = 13421721;
	NCSay.Time = 30.0;
	NCSay.GameMessage = sL;
}

// ================================================================================================
// s78: the own money of a player = the money of his officer (the profile keeps it, "$"): the item trader, cards, dice
// ================================================================================================
int CoopGame_Money(ref rC)
{
	if (!CheckAttribute(rC, "money")) { return 0; }
	int iM = sti(rC.money);
	if (iM < 0) { iM = 0; }
	return iM;
}

// dialog.c Dialog_CoopMoney: the money a dialog checks for a player who talks for the host (InterfaceStates.CoopOffMoney)
void CoopHost_OffMoney()
{
	int wID = GetEventData();
	int iOff = CoopPg_Off(wID);
	if (iOff < 0) { InterfaceStates.CoopOffMoney = 0; return; }
	InterfaceStates.CoopOffMoney = CoopGame_Money(&Characters[iOff]);
}

// cards (1) / dice (2) with a sailor (interface\interface.c LaunchCardsGame / LaunchDiceGame after a remote dialog): the
// game runs on the machine of the player (net\coop\CoopClient.c NetClient_CoopGamePage) with his own money, the result
// comes back as NSC_COOP_REMOTE kind 4
bool CoopGame_Open(int wID, int iGame, int iNpc)
{
	if (iNpc < 0 || iNpc >= TOTAL_CHARACTERS) { return false; }
	int iOff = CoopPg_Off(wID);
	if (iOff < 0) { return false; }
	string sG = "Cards";
	if (iGame == 2) { sG = "Dice"; }
	int iRate = 0;
	if (CheckAttribute(pchar, "GenQuest." + sG + ".iRate")) { iRate = sti(pchar.GenQuest.(sG).iRate); }
	if (iRate <= 0) { return false; }
	ref rN;
	makeref(rN, Characters[iNpc]);
	ref rO;
	makeref(rO, Characters[iOff]);
	NSClients[wID].Coop.Game = iNpc;
	NSClients[wID].Coop.Game.kind = iGame;
	NSClients[wID].Coop.Game.mo = CoopGame_Money(rO);
	NSClients[wID].Coop.Game.mn = CoopGame_Money(rN);
	sCoopPg = "";
	CoopPg_Kv("g", "" + iGame);
	CoopPg_Kv("rate", "" + iRate);
	CoopPg_Kv("mm", "" + CoopGame_Money(rO));
	CoopPg_Kv("nm", "" + CoopGame_Money(rN));
	if (CheckAttribute(rN, "FaceId")) { CoopPg_Kv("nf", "" + rN.FaceId); }
	if (CheckAttribute(rO, "FaceId")) { CoopPg_Kv("mf", "" + rO.FaceId); }
	CoopPg_Kv("nn", GetFullName(rN));
	CoopPg_Kv("ok", "1");
	NSClients[wID].Coop.PgBuf = sCoopPg;
	NSClients[wID].Coop.PgPos = 0;
	NSClients[wID].Coop.PgId = CH_GAME_PAGE;
	sCoopPg = "";
	string sWhat = "в карты";
	if (iGame == 2) { sWhat = "в кости"; }
	CoopHost_ChatSys(NSClients[wID].NickName + " играет " + sWhat + " с " + GetFullName(rN) + " (на свои деньги)");
	return true;
}

// op 1: the end of the game (q = the money of the player now, sS = the money of the sailor now, arg = wins * 100 + loses); op 2: no game
void CoopGame_Op(int wID, int iOp, int iArg, int iQ, string sS)
{
	if (!CheckAttribute(&NSClients[wID], "Coop.Game")) { return; }
	int iNpc = sti(NSClients[wID].Coop.Game);
	int iMo = sti(NSClients[wID].Coop.Game.mo);
	int iMn = sti(NSClients[wID].Coop.Game.mn);
	int iGame = sti(NSClients[wID].Coop.Game.kind);
	DeleteAttribute(&NSClients[wID], "Coop.Game");
	if (iOp != 1) { return; }
	int iOff = CoopPg_Off(wID);
	if (iOff < 0 || iNpc < 0 || iNpc >= TOTAL_CHARACTERS) { return; }
	int dO = iQ - iMo;
	int dN = sti(sS) - iMn;
	if (dO + dN != 0) { Trace("COOP s78: the game of " + wID + " does not add up: " + dO + " / " + dN + ", nothing changes"); return; }
	ref rO;
	makeref(rO, Characters[iOff]);
	ref rN;
	makeref(rN, Characters[iNpc]);
	int iO = CoopGame_Money(rO) + dO;
	if (iO < 0) { iO = 0; }
	rO.money = iO;
	int iN = CoopGame_Money(rN) - dO;
	if (iN < 0) { iN = 0; }
	rN.money = iN;
	int iWin = iArg / 100;
	int iLose = iArg - iWin * 100;
	AddCharacterExpToSkill(rO, SKILL_FORTUNE, 3 * iWin + 2 * iLose);
	string sRes = "остался при своих";
	if (dO > 0) { sRes = "выиграл " + dO; }
	if (dO < 0) { sRes = "проиграл " + (-dO); }
	CoopHost_ChatSys(NSClients[wID].NickName + " " + sRes + " (" + GetFullName(rN) + ")");
	Trace("COOP s78: the game " + iGame + " of " + wID + ": " + dO + ", wins " + iWin + ", loses " + iLose);
}

// ================================================================================================
// s78: the people of a tavern / a fort a player enters alone (the host never was there: nobody sat, no soldier stood). His
// game sends the names of the locators of his location (NSC_COOP_REMOTE kind 5: op 1 = a locator of the group arg, 1 sit,
// 2 soldiers, 3 patrol; op 2 = all sent), the host makes them as single player does on the login (Loc_ai\LAi_utilites.c
// CreateHabitues / CreateFortsNPC) into that location: they live in his save (the host finds them there later, the game makes
// no more of them) and go to the player as the NPC of his own location (CoopSolo_SendList)
// ================================================================================================
void CoopPop_Op(int wID, int iOp, int iArg, string sS)
{
	if (!CoopSolo_Is(wID)) { return; }
	if (iOp == 1)
	{
		if (iArg < 1 || iArg > 3 || sS == "") { return; }
		string sG = "g" + iArg;
		int n = 0;
		if (CheckAttribute(&NSClients[wID], "Coop.Pop." + sG)) { n = sti(NSClients[wID].Coop.Pop.(sG)); }
		if (n >= 60) { return; }
		string sK = "n" + n;
		NSClients[wID].Coop.Pop.(sG).(sK) = sS;
		NSClients[wID].Coop.Pop.(sG) = n + 1;
		return;
	}
	if (iOp == 2)
	{
		if (NSClients[wID].Coop.Solo == sS) { CoopPop_Make(wID, sS); }
		DeleteAttribute(&NSClients[wID], "Coop.Pop");
	}
}

void CoopPop_Make(int wID, string sLoc)
{
	int iL = FindLocation(sLoc);
	if (iL < 0) { return; }
	if (CoopLand_HostReady()) { if (pchar.location == sLoc) { return; } }
	ref rLoc;
	makeref(rLoc, Locations[iL]);
	int iMade = 0;
	if (CheckAttribute(rLoc, "type")) { if (rLoc.type == "fort") { iMade = CoopPop_Fort(wID, rLoc); } }
	if (CheckAttribute(rLoc, "habitues")) { iMade = iMade + CoopPop_Tavern(wID, rLoc); }
	Trace("COOP s78: " + iMade + " people made in " + sLoc + " for " + NSClients[wID].NickName);
	CoopSolo_Scan(wID);		// s79: the people made (and the ones made before) are in his list now
	if (iMade > 0) { iCoopSoloTickAt = 0; }		// the list goes to him at once
}

// s79: the people of a tavern / a fort come from the host (net\LandNpc.c NetLand_NpcPopLoc is the same test)
bool CoopPop_LocIs(string sLoc)
{
	int iL = FindLocation(sLoc);
	if (iL < 0) { return false; }
	if (CheckAttribute(&Locations[iL], "habitues")) { return true; }
	if (CheckAttribute(&Locations[iL], "type")) { if (Locations[iL].type == "fort") { return true; } }
	return false;
}

bool CoopPop_HasCity(string sLoc)
{
	for (int n=0; n<TOTAL_CHARACTERS; n++)
	{
		if (!CheckAttribute(&Characters[n], "CityType")) { continue; }
		if (!CheckAttribute(&Characters[n], "location")) { continue; }
		if (Characters[n].location == sLoc) { return true; }
	}
	return false;
}

int CoopPop_Fort(int wID, ref rLoc)
{
	if (!CheckAttribute(rLoc, "soldiers")) { return 0; }
	if (!CheckAttribute(rLoc, "parent_colony")) { return 0; }
	int iColony = FindColony(rLoc.parent_colony);
	if (iColony < 0) { return 0; }
	int iNation = GetCityNation(rLoc.parent_colony);
	if (iNation < 0) { return 0; }
	if (GetNpcQuestPastDayWOInit(rLoc, "Fort_date") < 2) { return 0; }		// made not long ago: they are there
	SaveCurrentNpcQuestDateParam(rLoc, "Fort_date");
	DeleteAttribute(rLoc, "loginNpc");
	string sGrp = GetNationNameByType(iNation) + "_citizens";
	arrayNPCModelHow = 0;
	int iMade = 0;
	int g, i, n, iChar;
	string sType, sGk, sLct, sLg;
	ref chr;
	aref aG;
	for (g=2; g<=3; g++)
	{
		sGk = "g" + g;
		if (!CheckAttribute(&NSClients[wID], "Coop.Pop." + sGk)) { continue; }
		makearef(aG, NSClients[wID].Coop.Pop.(sGk));
		n = GetAttributesNum(aG);
		sLg = "soldiers";
		if (g == 3) { sLg = "patrol"; }
		for (i=0; i<n; i++)
		{
			sLct = GetAttributeValue(GetAttributeN(aG, i));
			sType = "soldier";
			if (iNation == PIRATE) { sType = "pirate"; }
			iChar = NPC_GeneratePhantomCharacter(sType, iNation, MAN, 2);
			if (iChar < 0) { continue; }
			makeref(chr, Characters[iChar]);
			SetNPCModelUniq(chr, sType, MAN);
			chr.City = Colonies[iColony].id;
			chr.CityType = "soldier";
			if (g == 3) { chr.CityType = "fortPatrol"; }
			chr.RebirthPhantom = true;
			LAi_CharacterReincarnation(chr, true, true);
			LAi_SetReincarnationRankStep(chr, MOD_SKILL_ENEMY_RATE + 2);
			SetFantomParamFromRank(chr, sti(pchar.rank) + MOD_SKILL_ENEMY_RATE, true);
			ChangeCharacterAddressGroup(chr, rLoc.id, sLg, sLct);
			chr.greeting = "soldier_common";
			if (g == 2)
			{
				if (findsubstr(sLct, "protector", 0) != -1 && iNation != PIRATE) { chr.protector = true; chr.greeting = "soldier_arest"; }
			}
			LAi_SetLoginTime(chr, 0.0, 24.0);
			if (g == 2) { LAi_SetGuardianType(chr); }
			else { LAi_SetPatrolType(chr); }
			if (sti(Colonies[iColony].HeroOwn) == true) { LAi_group_MoveCharacter(chr, LAI_GROUP_PLAYER_OWN); }
			else { LAi_group_MoveCharacter(chr, sGrp); }
			chr.dialog.filename = "Common_Fort.c";
			chr.dialog.currentnode = "First time";
			iMade++;
		}
	}
	return iMade;
}

bool CoopPop_HasSit(int wID, string sLct)
{
	if (!CheckAttribute(&NSClients[wID], "Coop.Pop.g1")) { return false; }
	aref aG;
	makearef(aG, NSClients[wID].Coop.Pop.g1);
	int n = GetAttributesNum(aG);
	for (int i=0; i<n; i++) { if (GetAttributeValue(GetAttributeN(aG, i)) == sLct) { return true; } }
	return false;
}

// a free place to sit (not the places of the drunkards at the bar and not in front of them), "" none
string CoopPop_FreeSit(int wID)
{
	if (!CheckAttribute(&NSClients[wID], "Coop.Pop.g1")) { return ""; }
	aref aG;
	makearef(aG, NSClients[wID].Coop.Pop.g1);
	int n = GetAttributesNum(aG);
	if (n <= 0) { return ""; }
	int iStart = rand(n - 1);
	int k, j;
	string sL, sU;
	for (k=0; k<n; k++)
	{
		j = iStart + k;
		if (j >= n) { j = j - n; }
		sL = GetAttributeValue(GetAttributeN(aG, j));
		if (findsubstr(sL, "sit_front", 0) != -1) { continue; }
		if (findsubstr(sL, "sit_base", 0) != -1) { continue; }
		sU = "u" + j;
		if (CheckAttribute(&NSClients[wID], "Coop.Pop.used." + sU)) { continue; }
		NSClients[wID].Coop.Pop.used.(sU) = 1;
		return sL;
	}
	return "";
}

int CoopPop_Tavern(int wID, ref rLoc)
{
	if (!CheckAttribute(rLoc, "fastreload")) { return 0; }
	int iColony = FindColony(rLoc.fastreload);
	if (iColony < 0) { return 0; }
	int iNation = GetCityNation(rLoc.fastreload);
	if (iNation < 0) { return 0; }
	if (CoopPop_HasCity(rLoc.id)) { return 0; }		// as CreateHabitues: the people of the last time are still there
	string sGrp = GetNationNameByType(iNation) + "_citizens";
	arrayNPCModelHow = 0;
	int iMade = 0;
	int i, iChar, iQty;
	string sLct;
	ref chr;
	for (i=1; i<=4; i++)		// the drunkards at the bar
	{
		sLct = "sit_base" + i;
		if (!CoopPop_HasSit(wID, sLct)) { continue; }
		iChar = NPC_GeneratePhantomCharacter("citizen", iNation, MAN, 1);
		if (iChar < 0) { continue; }
		makeref(chr, Characters[iChar]);
		SetNPCModelUniq(chr, "citizen", MAN);
		chr.City = Colonies[iColony].id;
		chr.CityType = "citizen";
		ChangeCharacterAddressGroup(chr, rLoc.id, "sit", sLct);
		chr.Default = rLoc.id;
		chr.Default.group = "sit";
		chr.Default.ToLocator = "sit_front" + i;
		LAi_SetLoginTime(chr, 0.0, 24.0);
		LAi_SetSitType(chr);
		if (sti(Colonies[iColony].HeroOwn) == true) { LAi_group_MoveCharacter(chr, LAI_GROUP_PLAYER_OWN); }
		else { LAi_group_MoveCharacter(chr, sGrp); }
		chr.dialog.filename = "Habitue_dialog.c";
		chr.dialog.currentnode = "first time";
		chr.greeting = "Gr_Tavern_Mate";
		iMade++;
	}
	iQty = rand(6) - 3;		// officers looking for a place
	for (i=0; i<iQty; i++)
	{
		sLct = CoopPop_FreeSit(wID);
		if (sLct == "") { break; }
		iChar = NPC_GeneratePhantomCharacter("pofficer", iNation, MAN, 1);
		if (iChar < 0) { continue; }
		makeref(chr, Characters[iChar]);
		SetNPCModelUniq(chr, "pofficer", MAN);
		SetOfficerParam(chr, rand(4));
		ChangeCharacterAddressGroup(chr, rLoc.id, "sit", sLct);
		LAi_SetSitType(chr);
		chr.dialog.filename = "Enc_Officer_dialog.c";
		chr.dialog.currentnode = "first time";
		chr.greeting = "Gr_Officer";
		if (sti(Colonies[iColony].HeroOwn) == true) { LAi_group_MoveCharacter(chr, LAI_GROUP_PLAYER_OWN); }
		else { LAi_group_MoveCharacter(chr, sGrp); }
		iMade++;
	}
	iQty = rand(3);		// guests
	for (i=0; i<iQty; i++)
	{
		sLct = CoopPop_FreeSit(wID);
		if (sLct == "") { break; }
		iChar = NPC_GeneratePhantomCharacter("citizen", iNation, MAN, 1);
		if (iChar < 0) { continue; }
		makeref(chr, Characters[iChar]);
		SetNPCModelUniq(chr, "citizen", MAN);
		chr.City = Colonies[iColony].id;
		chr.CityType = "citizen";
		ChangeCharacterAddressGroup(chr, rLoc.id, "sit", sLct);
		LAi_SetLoginTime(chr, 0.0, 24.0);
		LAi_SetSitType(chr);
		if (sti(Colonies[iColony].HeroOwn) == true) { LAi_group_MoveCharacter(chr, LAI_GROUP_PLAYER_OWN); }
		else { LAi_group_MoveCharacter(chr, sGrp); }
		chr.dialog.filename = "Habitue_dialog.c";
		chr.dialog.currentnode = "first time";
		chr.greeting = "Gr_Tavern_Mate";
		iMade++;
	}
	return iMade;
}
