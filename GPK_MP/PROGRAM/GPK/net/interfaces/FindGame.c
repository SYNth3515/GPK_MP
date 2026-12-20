// 
int iCurrentLanServer, iCurrentInternetServer, iCurrentFavoriteServer;
string sCurrentIP = "";
string sCurrentName = ""; 
string sCurrentPort = "";
bool bCurrentProtected = false;
int iMapListSelected = 0;
bool bFavWindowActive = false;
bool bNeedServerPassword = false;
int iTryConnectDeltaTime = 0;
bool bFGAutoRefresh = false;

bool bFGInitDone = false;
bool bMasterConnecting = false;
bool bMasterNoAnswer = false;	// COOP s47d: the master did not answer: the Internet tab says so instead of its counter
bool bFGConnectPending = false;	// P2P: waiting for the host to open its NAT before the connect request is sent
#define FG_PUNCH_DELAY		700		// ms between the punch request and the connect request
#define FG_P2P_RESEND		1500	// COOP s47: ms between the copies of the connect request until the host answers
bool bFGConnLan = false;		// s91c: a LAN address: the request again too, no punch
bool bFGP2PConnect = false;		// COOP s47: a connect to an Internet address: the request is sent again until an answer
int iFGP2PTime = 0;
int iFGP2PAnswers = 0;
bool bFGP2PPunch = false;
int iMasterTryCount = 0;

int iGetInetServersFrameTime = 0;
int iNumInternetServerToLoad = 0;
int iCurrentInternetServersLoaded = 0;

void InitInterface(string iniName)
{
	// init some clients data, maybe need place it in another fuction
	NetClient.ClientLastPacketIndex = 0;
	// init some clients data, maybe need place it in another fuction

	bFGInitDone = false;
	bMasterConnecting = false;
	bMasterNoAnswer = false;	// COOP s47d
	iMasterTryCount = 0;

	DeleteAttribute(&NCFavorites, "");
	Net_LoadFile(false, &NCFavorites, "Favorites.nsv");

	GameInterface.title = "titleNetFindGame";

	SetEventHandler("NCEvent_Client_Accepted", "FG_ClientAccepted", 0);
	SetEventHandler("NCEvent_Client_Rejected", "FG_ClientRejected", 0);
	SetEventHandler("NCEvent_Client_RejectedClientPassword", "FG_Client_RejectedClientPassword", 0);
	SetEventHandler("NCEvent_Client_RejectedServerFull", "FG_Client_RejectedServerFull", 0);
	SetEventHandler("NCEvent_Client_Banned", "FG_ClientBanned", 0);
	SetEventHandler("NCEvent_Client_RejectedServerPassword", "FG_ClientNeedServerPassword", 0);

	SetEventHandler("NCEvent_MasterServer_Connect", "FG_MasterServerOnConnect", 0);
	SetEventHandler("NCEvent_MasterServer_GetServers", "FG_MasterServer_GetServers", 0);
	SetEventHandler("FG_InetRePing", "FG_InetRePing", 0);		// COOP s47

	SetEventHandler("OnRejectedOk", "FG_ClientRejectedOk", 0);
	SetEventHandler("OnNeedPasswordOk", "FG_ClientNeedPasswordOk", 0);
	SetEventHandler("OnNeedPasswordCancel", "FG_ClientNeedPasswordCancel", 0);

	SetEventHandler("frame", "FG_OnFrame", 0);
	SetEventHandler("FG_InitialRefresh", "FG_InitialRefresh", 0);
	SetEventHandler("FG_AutoRefresh", "FG_AutoRefresh", 0);

	SetEventHandler("OnCreateGame", "FG_OnCreateGame", 0);
	SetEventHandler("OnJoinGame", "FG_OnJoinGame", 0);
	SetEventHandler("OnCancel", "FG_OnCancel", 0);

	SetEventHandler("OnConnectOk", "FG_OnConnectOk", 0);
	SetEventHandler("OnConnectCancel", "FG_OnConnectCancel", 0);

	SetEventHandler("OnAddFavOk", "FG_AddFavOnOk", 0);
	SetEventHandler("OnAddFavDelete", "FG_AddFavOnDelete", 0);
	SetEventHandler("OnAddFavCancel", "FG_AddFavOnCancel", 0);

	SetEventHandler("OnRefresh", "FG_OnRefresh", 0);
	SetEventHandler("OnPlayerSettings", "FG_OnPlayerSettings", 0);
	SetEventHandler("OnAddFavorites", "FG_OnAddFavorites", 0);
	SetEventHandler("OnRemoveFavoriteSelected", "FG_OnRemoveFavoriteSelected", 0);

	SetEventHandler("TableSelectChange", "FG_TableSelectChangeEvent", 0);	
	SetEventHandler("TableActivate", "FG_OnTableDoubleClick", 0);

	SetEventHandler("TabClick_Local", "FG_TabLocal", 0);
	SetEventHandler("TabClick_Inet", "FG_TabInet", 0);
	SetEventHandler("TabClick_Favorites", "FG_TabFavorites", 0);

	SetEventHandler("eSlideChange", "FG_SlideChange", 0);

	SetEventHandler("DecMaxShipClass", "FG_ShipClassLeft", 0);
	SetEventHandler("AddMaxShipClass", "FG_ShipClassRight", 0);

	SetEventHandler("DecPing", "FG_PingLeft", 0);
	SetEventHandler("AddPing", "FG_PingRight", 0);

	SetEventHandler("CheckButtonChange", "FG_CheckButtonChange", 0);

	FG_SetTableHeaders("TABLE_LANSERVER");
	FG_SetTableHeaders("TABLE_INETSERVER");
	FG_SetTableHeaders("TABLE_FAVSERVER");

	SendMessage(&GameInterface, "ls", MSG_INTERFACE_INIT, iniName);

	Table_Clear("TABLE_LANSERVER", false, true, true);
	iNumLanServers = 0; 
	iNumLanServersList = 0;

	iCurrentLanServer = -1;
	iCurrentInternetServer = -1;
	iCurrentFavoriteServer = -1;

	// Open the Favorites tab by default whenever the network browser is entered.
	iCurrentServersList = NET_FG_FAVORITE;
	FindCurrentServers();

	switch (iCurrentServersList)
	{
		case NET_FG_LAN:		FG_TabLocal();		break;
		case NET_FG_INTERNET:	FG_TabInet();		break;
		case NET_FG_FAVORITE:	FG_TabFavorites();	break;
	}

	GameInterface.TABLE_MAPLIST.tr1.td1.str = XI_ConvertString("AllIslands");
	GameInterface.TABLE_MAPLIST.tr1.td1.IslandID = "";

	GameInterface.TABLE_MAPLIST.tr2.td1.str = XI_ConvertString("OpenSea");
	GameInterface.TABLE_MAPLIST.tr2.td1.IslandID = "";
	GameInterface.TABLE_MAPLIST.select = 1;

	for (int i=0; i<Net_GetIslandsNum(); i++)
	{
		ref rIsland = Net_GetIslandByIndex(i);

		string sTest = "tr" + (i + 3);
		GameInterface.TABLE_MAPLIST.(sTest).td1.str = Net_GetIslandName(rIsland.ID);
		GameInterface.TABLE_MAPLIST.(sTest).td1.IslandID = rIsland.ID;
	}

	Table_UpdateWindow("TABLE_MAPLIST");

	StringCollection_SetText("STRINGS_PROFILE", 2, "#" + NetClient.NickName);
	FG_UpdateProfileFace();
	
	// 
	StringCollection_SetTextValue("STRINGS_FILTERS_VALUE", 1, iFG_MaxShipClass);
	StringCollection_SetTextValue("STRINGS_FILTERS_VALUE", 3, iFG_Ping);

	FG_SetCredit();

	// set state for check buttons
	CheckButton_SetState("CHECKBUTTONS_WO_PASSWORD", 1, bFG_WOPassword);
	CheckButton_SetState("CHECKBUTTONS_FREE_SERVERS", 1, bFG_FreeServers);

	CheckButton_SetState("CHECKBUTTONS_FAV_ACTIVE", 1, bFG_ActiveServers);

	CheckButton_SetState("CHECKBUTTONS_GAMETYPES", 1, bFG_Deathmatch);
	CheckButton_SetState("CHECKBUTTONS_GAMETYPES", 2, bFG_TeamDeathmatch);
	CheckButton_SetState("CHECKBUTTONS_GAMETYPES", 3, bFG_DefendConvoy);
	CheckButton_SetState("CHECKBUTTONS_GAMETYPES", 4, bFG_CaptureTheFort);
	CheckButton_SetState("CHECKBUTTONS_GAMETYPES", 5, bFG_LandDuel);
	CheckButton_SetState("CHECKBUTTONS_GAMETYPES", 6, bFG_Coop);	// COOP s49e

	// COOP s27: the window "Подробно"
	XI_WindowShow("WND_DETAILS", false);
	XI_WindowDisable("WND_DETAILS", true);
	SetEventHandler("OnDetails", "FG_OnDetails", 0);
	SetEventHandler("OnDetailsClose", "FG_OnDetailsClose", 0);
	SetEventHandler("NCEvent_SrvDetails", "FG_OnSrvDetails", 0);

	// disable addfav window
	XI_WindowShow("WND_ADDFAVORITES", false);
	XI_WindowDisable("WND_ADDFAVORITES", true);

	// need password window
	XI_WindowShow("WND_NEEDPASSWORD", false);
	XI_WindowDisable("WND_NEEDPASSWORD", true);

	// rejected window
	XI_WindowShow("WND_REJECTED", false);
	XI_WindowDisable("WND_REJECTED", true);

	// connect window
	XI_WindowShow("WND_CONNECT", false);
	XI_WindowDisable("WND_CONNECT", true);

	// tryconnect window
	XI_WindowShow("WND_TRYCONNECT", false);
	XI_WindowDisable("WND_TRYCONNECT", true);

	// account window
	XI_WindowShow("WND_ACCOUNTS", false);
	XI_WindowDisable("WND_ACCOUNTS", true);

	// inet servers loading window
	XI_WindowShow("WND_INETSERVERSLOADING", false);
	XI_WindowDisable("WND_INETSERVERSLOADING", true);

	// inet servers loading window
	XI_WindowShow("WND_YESNO", false);
	XI_WindowDisable("WND_YESNO", true);

	// MAGIC FIX
	DeleteParticles();

	// no network activity during init: first refresh runs a bit later
	bFGInitDone = true;
	PostEvent("FG_InitialRefresh", 300);

	// COOP s49f: back from a location of the coop host (he went to the sea): his window again
	if (bNCCoop && bNetClientConnected) { FG_CoopReshow(); }
	if (bNCCoopRejoin) { FG_CoopRejoinShow(); }		// COOP s49l: the host loads a save: connect again
	// COOP: the preview (net\Land.c: NetPreview_*): the client joins the local server of the preview at once
	if (iNetPreview > 0)
	{
		SetEventHandler("FG_PreviewConnect", "FG_PreviewConnect", 0);
		PostEvent("FG_PreviewConnect", 300);
	}
}

void FG_PreviewConnect()
{
	DelEventHandler("FG_PreviewConnect", "FG_PreviewConnect");
	if (iNetPreview <= 0) { return; }
	NetPreview_Connect();
	if (iNetPreview <= 0) { return; }

	XI_WindowShow("WND_TRYCONNECT", true);
	XI_WindowDisable("WND_TRYCONNECT", false);
	SetCurrentNode("BTN_TRYCONNECT_CANCEL");
	SetFormatedText("TEXT_TRYCONNECT", "Предпросмотр: запуск локальной игры...");
	SetFormatedText("TEXT_TRYCONNECT_TIMER", XI_ConvertString("Net_TimeToCancelConnection30"));
	SetEventHandler("frame", "FG_OnTryConnectFrame", 0);
	SetEventHandler("OnTryConnectCancel", "FG_OnTryConnectCancel", 0);
	iTryConnectDeltaTime = 0;
}

void FG_InitialRefresh()
{
    bFGAutoRefresh = true;

    FG_OnRefresh();

    PostEvent("FG_AutoRefresh", 5000);
}

void FG_SetTableHeaders(string sTable)
{
	GameInterface.(sTable).hr.td1.str = "";
	GameInterface.(sTable).hr.td2.str = XI_ConvertString("capFG_TableServerName");
	GameInterface.(sTable).hr.td3.str = "";
	GameInterface.(sTable).hr.td4.str = XI_ConvertString("capFG_TableServerIP");
	GameInterface.(sTable).hr.td5.str = XI_ConvertString("capFG_TableServerType");
	GameInterface.(sTable).hr.td6.str = XI_ConvertString("capFG_TableServerPlayers");
	GameInterface.(sTable).hr.td7.str = XI_ConvertString("capFG_TableServerPing");
}

void FG_AutoRefresh()
{
    if (!bFGAutoRefresh || !bFGInitDone)
    {
        return;
    }

    // РќРµ РЅР°С‡РёРЅР°РµРј РЅРѕРІС‹Р№ Р·Р°РїСЂРѕСЃ, РїРѕРєР° РёРґС‘С‚ РїРѕР»СѓС‡РµРЅРёРµ СЃРїРёСЃРєР°
    // РёРЅС‚РµСЂРЅРµС‚-СЃРµСЂРІРµСЂРѕРІ.
    if (!bMasterConnecting)
    {
        FG_OnRefresh();
    }

    PostEvent("FG_AutoRefresh", 5000);
}

void FindCurrentServers()
{
	switch (iCurrentServersList)
	{
		case NET_FG_LAN:		
			if (iNumLanServers == 0) { NetClient_FindLocalServers(); }
		break;
		case NET_FG_INTERNET:	
			if (iNumInternetServers == 0) { FG_FindInternetServers(); }
		break;
		case NET_FG_FAVORITE:	
		break;
	}
}

void FG_ConnectToMasterServer()
{
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, NC_MASTERSERVER);
	NMAddByte(iSMsg, NSC_MASTERSERVER_CONNECT);
	NMAddByte(iSMsg, NET_SCRIPT_VERSION);
	NetClient_SendMasterServerMessage(sMasterServerAddress, iMasterServerPort, iSMsg);
	NMDelete(iSMsg);
}

void FG_MasterServerTryConnectTimer()
{
	if (!bMasterConnecting) { return; }

	iMasterTryCount++;
	if (iMasterTryCount >= 3)
	{
		// master server does not answer - give up, do not block the interface
		FG_MasterServerGiveUp();
		return;
	}

	FG_ConnectToMasterServer();
	PostEvent("FG_MasterServerTryConnectTimer", 1000);
}

void FG_MasterServerGiveUp()
{
	Trace("Master: no answer from " + sMasterServerAddress + ":" + iMasterServerPort);	// COOP s47c
	bMasterConnecting = false;
	bMasterNoAnswer = true;		// COOP s47d
	DelEventHandler("FG_MasterServerTryConnectTimer", "FG_MasterServerTryConnectTimer");
}

void FG_MasterServerOnConnect()
{
	bMasterNoAnswer = false;	// COOP s47d
	DelEventHandler("FG_MasterServerTryConnectTimer", "FG_MasterServerTryConnectTimer");
	SetEventHandler("frame", "FG_MasterServer_GetServersFrameTimer", 0);

	iGetInetServersFrameTime = 1000;

	int iMsg = GetEventData();
	iNumInternetServerToLoad = NMGet24(iMsg);
	iCurrentInternetServersLoaded = 0;
	Trace("Master: " + sMasterServerAddress + ":" + iMasterServerPort + " has " + iNumInternetServerToLoad + " servers");	// COOP s47c

	StringCollection_SetText("STRINGS_INETSERVERLOADING_STATUS", 3, "capNetFG_MS_LoadingServersList");
	StringCollection_SetText("STRINGS_INETSERVERLOADING_QUANTITY", 2, "#" + "0 / " + iNumInternetServerToLoad);

	// delete current servers list
	DeleteAttribute(&NCInetServers, "");
}

void FG_MasterServer_GetServersFrameTimer()
{
	iGetInetServersFrameTime = iGetInetServersFrameTime + iRealDeltaTime;
	
	if (iGetInetServersFrameTime >= 1000)
	{
		iGetInetServersFrameTime = 0;

		int iSMsg = NMCreate();
		NMAddByte(iSMsg, NC_MASTERSERVER);
		NMAddByte(iSMsg, NSC_MASTERSERVER_GETSERVERS);
		NMAdd24(iSMsg, iCurrentInternetServersLoaded);
		NetClient_SendMasterServerMessage(sMasterServerAddress, iMasterServerPort, iSMsg);
		NMDelete(iSMsg);
	}
}

void FG_MasterServer_GetServers()
{
	int iMsg = GetEventData();

	int iLastSendedServerNum = NMGet24(iMsg);
	int iNumServersSended = NMGetByte(iMsg);

	if (iNumServersSended && iLastSendedServerNum == iCurrentInternetServersLoaded)
	{
		for (int i=0; i<iNumServersSended; i++)
		{
			int dwIP = NMGetDword(iMsg);
			int wPort = ntohs(NMGetWord(iMsg));

			Trace("Master: server " + inet_ntoa(dwIP) + ":" + wPort + ", ping sent");	// COOP s47c
			string sSrvIndex = "l" + iCurrentInternetServersLoaded;
			NCInetServers.list.(sSrvIndex).IP = dwIP;
			NCInetServers.list.(sSrvIndex).Port = wPort;

			iCurrentInternetServersLoaded++;

			int iSMsg = NMCreate();
			NMAddClientID(iSMsg, DST_INVALID);
			NMAddByte(iSMsg, NC_BROADCAST);
			NMAddByte(iSMsg, NSC_BROADCAST_INET);
			NMAddDword(iSMsg, Net_GetTickCount());
			NetClient_SendMessageDirectToIP(dwIP, wPort, iSMsg);
			NMDelete(iSMsg);
		}
		// COOP s47 (P2P): the master has asked these hosts to open their NAT for us, the first ping may have been faster
		PostEvent("FG_InetRePing", 900);
		PostEvent("FG_InetRePing", 2500);
	}

	StringCollection_SetText("STRINGS_INETSERVERLOADING_QUANTITY", 2, "#" + iCurrentInternetServersLoaded + " / " + iNumInternetServerToLoad);
	iGetInetServersFrameTime = 1000;

	if (iNumServersSended == 0)
	{
		FG_FindInternetServersClose();
	}
}

void FG_FindInternetServersClose()
{
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, NC_MASTERSERVER);
	NMAddByte(iSMsg, NSC_MASTERSERVER_DISCONNECT);
	NetClient_SendMasterServerMessage(sMasterServerAddress, iMasterServerPort, iSMsg);
	NMDelete(iSMsg);

	DelEventHandler("frame", "FG_MasterServer_GetServersFrameTimer");

	bMasterConnecting = false;

	XI_WindowShow("WND_INETSERVERSLOADING", false);
	XI_WindowDisable("WND_INETSERVERSLOADING", true);

	FG_ShowMainWindow();
}

void FG_MasterServerCancel()
{
	FG_FindInternetServersClose();
}

void FG_FindInternetServers()
{
	// non-blocking: no modal loading window, the list fills in as servers answer
	if (bMasterConnecting) { return; }
	bMasterConnecting = true;
	iMasterTryCount = 0;

	SetEventHandler("FG_MasterServerTryConnectTimer", "FG_MasterServerTryConnectTimer", 0);
	PostEvent("FG_MasterServerTryConnectTimer", 1000);

	FG_ConnectToMasterServer();
}

void SelectServer(ref rServer, int iSelected)
{
	string sValue = FG_Clean(rServer.Name);

	sCurrentIP = rServer.IP;
	sCurrentPort = rServer.Port;
	sCurrentName = FG_Clean(rServer.Name);

	bCurrentProtected = sti(rServer.Secure);

	string sIslandMap = "OpenSea";
	if (rServer.IslandID != "") { sIslandMap = rServer.IslandID; }

	// COOP: a land duel: the picture is the loading screen of its location, the type is the duel
	bool bLandServer = NetLand_IsAdvert(sIslandMap);
	string sLandLocId = "";
	if (bLandServer)
	{
		sLandLocId = NetLand_AdvertLoc(sIslandMap);
		Picture_SetPicture("SERVER_MAP_PICTURE", NetLand_LoadingImage(sLandLocId));
	}
	else
	{
		if (NetDl_IsKey(sIslandMap)) { Picture_SetPicture("SERVER_MAP_PICTURE", NetDl_Picture()); }		// COOP s47: a downloaded map
		else { Picture_SetPicture("SERVER_MAP_PICTURE", "Interfaces\Net\Islands\" + sIslandMap + ".tga"); }
	}

	SetFormatedText("SERVERINFO_NAME", FG_Clean(rServer.Name));

	if (bLandServer)
	{
		StringCollection_SetText("STRINGS_SERVERINFO", 1, "#" + NetLand_LocName(sLandLocId));
		StringCollection_SetText("STRINGS_SERVERINFO", 2, "txtCS_LandDuel");
	}
	else
	{
		StringCollection_SetText("STRINGS_SERVERINFO", 1, "#" + Net_GetIslandName(sIslandMap));
		StringCollection_SetText("STRINGS_SERVERINFO", 2, "txtCS_" + NetModes[sti(rServer.GameType)].Name);
	}
	if (NetDl_KeyOfAdvert(sIslandMap) != "") { StringCollection_SetText("STRINGS_SERVERINFO", 1, "#Другое"); }		// COOP s47
	StringCollection_SetText("STRINGS_SERVERINFO", 3, "#" + rServer.Credit);
	StringCollection_SetText("STRINGS_SERVERINFO", 4, "#" + rServer.NumClients + " / " + rServer.MaxClients);
	StringCollection_SetText("STRINGS_SERVERINFO", 5, "#" + rServer.MaxClass);

	switch (iCurrentServersList)
	{
		case NET_FG_LAN:		
			GameInterface.TABLE_LANSERVER.select = iSelected + 1;
			Table_UpdateWindow("TABLE_LANSERVER");
		break;
		case NET_FG_INTERNET:	
			GameInterface.TABLE_INETSERVER.select = iSelected + 1;
			Table_UpdateWindow("TABLE_INETSERVER");
		break;
		case NET_FG_FAVORITE:
			GameInterface.TABLE_FAVSERVER.select = iSelected + 1;
			Table_UpdateWindow("TABLE_FAVSERVER");
		break;
	}
}

void FG_OnTableDoubleClick()
{
	string sControl = GetEventData();
	int iSelected = GetEventData();

	FG_TableSelectChange(sControl, iSelected);

	if (sControl != "TABLE_MAPLIST")
	{
		FG_OnJoinGame();
		if (!bCurrentProtected) { FG_OnConnectOk(); }
	}
}

void FG_TableSelectChange(string sControl, int iSelected)
{
	switch (sControl)
	{
		case "TABLE_LANSERVER":
			if (iCurrentLanServer != iSelected)
			{
				iCurrentLanServer = iSelected;
				SelectServer(&LanServers[ LanServersList[iSelected] ], iSelected);
			}
		break;
		case "TABLE_INETSERVER":
			if (iCurrentInternetServer != iSelected)
			{
				iCurrentInternetServer = iSelected;
				SelectServer(&InternetServers[ InternetServersList[iSelected] ], iSelected);
			}
		break;
		case "TABLE_FAVSERVER":
			if (iCurrentFavoriteServer != iSelected)
			{
				iCurrentFavoriteServer = iSelected;
				if (iSelected >= 0 && iSelected < iNumFavServersList)
				{
					aref arFavorite = GetAttributeN(&NCFavorites, FavServersList[iSelected]);
					SelectServer(&arFavorite, iSelected);
				}
			}
		break;
		case "TABLE_MAPLIST":
			iMapListSelected = iSelected;
			FG_FilterChange();
		break;
	}
}

void FG_TableSelectChangeEvent()
{
	string sControl = GetEventData();
	int iSelected = GetEventData() - 1;

	FG_TableSelectChange(sControl, iSelected);
}

void FG_SelectEmptyServer()
{
	//sCurrentIP = "";
	//sCurrentPort = "";
	//sCurrentName = "";
	//bCurrentProtected = false;

	// no server, no map: the archipelago
	Picture_SetPicture("SERVER_MAP_PICTURE", "Interfaces\Net\Islands\OpenSea.tga");

	SetFormatedText("SERVERINFO_NAME", "");

	StringCollection_SetText("STRINGS_SERVERINFO", 1, "#");
	StringCollection_SetText("STRINGS_SERVERINFO", 2, "#");
	StringCollection_SetText("STRINGS_SERVERINFO", 3, "#");
	StringCollection_SetText("STRINGS_SERVERINFO", 4, "#");
	StringCollection_SetText("STRINGS_SERVERINFO", 5, "#");
}

void FG_ClientAccepted()
{
	if (bNCCoopRejoin) { FG_CoopRejoinStop(); }		// COOP s49l
	if (bNCCoop) { FG_CoopShow(); return; }		// COOP s49b: Кооп: Офицеры: no lobby
	// COOP s47: the map of the server is downloaded first (net\NetDl.c), the window of the connect shows it
	if (NetDl_CliBusy()) { FG_DlShow(); return; }
	IDoExit(RC_INTERFACE_NET_BUY);
}

bool bFGDownloading = false;

// COOP s49b: Кооп: Офицеры. The connect window stays: it shows the host (net\coop\CoopClient.c); "Отмена" leaves
bool bFGCoopWait = false;

void FG_CoopShow()
{
	FG_CoopShowEx(true);
}

void FG_CoopShowEx(bool bJoin)
{
	DelEventHandler("frame", "FG_OnTryConnectFrame");
	bFGCoopWait = true;
	StringCollection_SetText("STRINGS_TRYCONNECT", 1, "#Кооп: Офицеры");
	SetFormatedText("TEXT_TRYCONNECT", NetClient_CoopStateText());
	SetFormatedText("TEXT_TRYCONNECT_TIMER", "");
	SetEventHandler("NCEvent_CoopState", "FG_OnCoopState", 0);
	SetEventHandler("NCEvent_StartGame", "FG_CoopStartGame", 0);		// COOP s49f: the location of the host loads
	if (bJoin) { NetClient_CoopSendJoin(); }
}

// COOP s49f: the host stands in a location: the window goes, the location loads (net\Land.c NetLand_StartLocal)
void FG_CoopStartGame()
{
	bFGCoopWait = false;
	IDoExit(RC_INTERFACE_DO_NOTHING);
}

// COOP s49f: the host has left the location: the window of the coop again (net\coop\CoopClient.c NetClient_CoopWaitShow)
void FG_CoopReshow()
{
	XI_WindowShow("WND_TRYCONNECT", true);
	XI_WindowDisable("WND_TRYCONNECT", false);
	SetCurrentNode("BTN_TRYCONNECT_CANCEL");
	SetEventHandler("OnTryConnectCancel", "FG_OnTryConnectCancel", 0);
	FG_CoopShowEx(false);
}

void FG_OnCoopState()
{
	SetFormatedText("TEXT_TRYCONNECT", NetClient_CoopStateText());
}

void FG_DlShow()
{
	DelEventHandler("frame", "FG_OnTryConnectFrame");		// no 30 s limit: the download has its own one (no answer 20 s)
	bFGDownloading = true;
	StringCollection_SetText("STRINGS_TRYCONNECT", 1, "#Загрузка ресурсов");
	SetEventHandler("frame", "FG_OnDlFrame", 0);
	SetEventHandler("NCEvent_DlDone", "FG_OnDlDone", 0);
	FG_OnDlFrame();
}

void FG_OnDlFrame()
{
	SetFormatedText("TEXT_TRYCONNECT", NetDl_CliProgress());
	SetFormatedText("TEXT_TRYCONNECT_TIMER", "");
}

void FG_DlEnd()
{
	DelEventHandler("frame", "FG_OnDlFrame");
	DelEventHandler("NCEvent_DlDone", "FG_OnDlDone");
	if (bFGDownloading) { StringCollection_SetText("STRINGS_TRYCONNECT", 1, "capFG_TryConnect"); }
	bFGDownloading = false;
}

void FG_OnDlDone()
{
	int iOk = GetEventData();
	FG_OnDlFrame();
	if (iOk == 0) { return; }		// failed: the reason stays in the window, "Cancel" goes back
	FG_DlEnd();
	IDoExit(RC_INTERFACE_NET_BUY);
}

void FG_ClientRejectedWindow(string sReason)
{
	if (bNCCoopRejoin) { FG_CoopRejoinStop(); }		// COOP s49l
	NetPreview_Abort("the connection is refused");		// COOP
	XI_WindowDisable("WND_LANSERVER", true);
	XI_WindowDisable("WND_INETSERVER", true);
	XI_WindowDisable("WND_FAVSERVER", true);
	XI_WindowDisable("WND_NETFINDGAME", true);

	XI_WindowShow("WND_REJECTED", true);
	XI_WindowDisable("WND_REJECTED", false);

	SetCurrentNode("BTN_REJECTED_OK");

	XI_WindowShow("WND_TRYCONNECT", false);
	XI_WindowDisable("WND_TRYCONNECT", true);

	SetFormatedText("TEXT_REJECTED", sReason );
}

void FG_ClientRejectedOk()
{
	XI_WindowShow("WND_REJECTED", false);
	XI_WindowDisable("WND_REJECTED", true);

	FG_ShowMainWindow();
}

void FG_Client_RejectedServerFull() { FG_ClientRejectedWindow(LanguageConvertString(iLangNetClient, "NetFG_ServerIsFull")); }
void FG_ClientRejected() { FG_ClientRejectedWindow(LanguageConvertString(iLangNetClient, "NetFG_RejectedUnknown")); }
void FG_ClientBanned() { FG_ClientRejectedWindow(LanguageConvertString(iLangNetClient, "NetFG_Banned")); }

void FG_Client_RejectedClientPassword()
{
	bNeedServerPassword = false;
	FG_ClientNeedPasswordWindow("NetFG_NeedUserPassword");
}

void FG_ClientNeedServerPassword()
{
	NetPreview_Abort("the server asks a password");		// COOP
	bNeedServerPassword = true;
	FG_ClientNeedPasswordWindow("NetFG_NeedServerPassword");
}

void FG_ClientNeedPasswordWindow(string sNeedPassword)
{
	if (bNCCoopRejoin) { FG_CoopRejoinStop(); }		// COOP s49l
	XI_WindowDisable("WND_LANSERVER", true);
	XI_WindowDisable("WND_INETSERVER", true);
	XI_WindowDisable("WND_FAVSERVER", true);
	XI_WindowDisable("WND_NETFINDGAME", true);

	XI_WindowShow("WND_TRYCONNECT", false);
	XI_WindowDisable("WND_TRYCONNECT", true);

	XI_WindowShow("WND_NEEDPASSWORD", true);
	XI_WindowDisable("WND_NEEDPASSWORD", false);

	SetCurrentNode("BTN_NEEDPASSWORD_CANCEL");

	SetFormatedText("TEXT_NEEDPASSWORD", LanguageConvertString(iLangNetClient, sNeedPassword) );
}

void FG_ClientNeedPasswordOk()
{
	FG_ClientNeedPasswordCancel();
	
	if (bNeedServerPassword)
		{ GameInterface.EDITBOX_CONNECT_SERVER_PASSWORD.str = GameInterface.EDITBOX_NEEDPASSWORD.str; }
	else 
		{ GameInterface.EDITBOX_CONNECT_PASSWORD.str = GameInterface.EDITBOX_NEEDPASSWORD.str; }

	FG_OnConnectOk();
}

void FG_ClientNeedPasswordCancel()
{
	XI_WindowShow("WND_NEEDPASSWORD", false);
	XI_WindowDisable("WND_NEEDPASSWORD", true);

	FG_ShowMainWindow();
}

void FG_WindowShow(int iNewMode, bool bFirstSet)
{
	//if (iCurrentServersList == iNewMode) { return; }

	iCurrentServersList = iNewMode;

	XI_WindowShow("WND_LANSERVER", iCurrentServersList == NET_FG_LAN);
	XI_WindowDisable("WND_LANSERVER", iCurrentServersList != NET_FG_LAN);
	Table_UpdateWindow("TABLE_LANSERVER");

	XI_WindowShow("WND_INETSERVER", iCurrentServersList == NET_FG_INTERNET);
	XI_WindowDisable("WND_INETSERVER", iCurrentServersList != NET_FG_INTERNET);
	Table_UpdateWindow("TABLE_INETSERVER");

	XI_WindowShow("WND_FAVSERVER", iCurrentServersList == NET_FG_FAVORITE);
	XI_WindowDisable("WND_FAVSERVER", iCurrentServersList != NET_FG_FAVORITE);
	Table_UpdateWindow("TABLE_FAVSERVER");
}

void FG_TabLocal()
{
	SetNewGroupPicture("TAB_LOCAL", "TABS", "TabDeSelected");
	SetNewGroupPicture("TAB_INET", "TABS", "TabSelected");
	SetNewGroupPicture("TAB_FAVORITES", "TABS", "TabSelected");

	FG_WindowShow(NET_FG_LAN, false);
	FG_FilterChange();
	if (bFGInitDone) { FG_OnRefresh(); }
}

void FG_TabInet()
{
	SetNewGroupPicture("TAB_LOCAL", "TABS", "TabSelected");
	SetNewGroupPicture("TAB_INET", "TABS", "TabDeSelected");
	SetNewGroupPicture("TAB_FAVORITES", "TABS", "TabSelected");

	FG_WindowShow(NET_FG_INTERNET, false);
	FG_FilterChange();
	if (bFGInitDone) { FG_OnRefresh(); }
}

void FG_GetInfoFromInternetServer()
{
	// send packet to next 5 servers
	//iCurrentInternetServer2GetInfo

	PostEvent("FG_GetInfoFromInternetServer", 500);
}

void FG_TabFavorites()
{
	SetNewGroupPicture("TAB_LOCAL", "TABS", "TabSelected");
	SetNewGroupPicture("TAB_INET", "TABS", "TabSelected");
	SetNewGroupPicture("TAB_FAVORITES", "TABS", "TabDeSelected");

	FG_WindowShow(NET_FG_FAVORITE, false);
	FG_FilterChange();
	if (bFGInitDone) { FG_OnRefresh(); }
}

void IDoExit(int exitCode)
{
	DelEventHandler("frame", "FG_CoopRejoinFrame");		// COOP s49l
	FG_DlEnd();		// COOP s47
	DelEventHandler("NCEvent_CoopState", "FG_OnCoopState");		// COOP s49b
	DelEventHandler("NCEvent_StartGame", "FG_CoopStartGame");		// COOP s49f
	DelEventHandler("frame", "FG_OnTryConnectFrame");
	DelEventHandler("FG_PreviewConnect", "FG_PreviewConnect");
	DelEventHandler("NCEvent_Client_Accepted", "FG_ClientAccepted");
	DelEventHandler("NCEvent_Client_Rejected", "FG_ClientRejected");
	DelEventHandler("NCEvent_Client_RejectedClientPassword", "FG_Client_RejectedClientPassword");
	DelEventHandler("NCEvent_Client_RejectedServerFull", "FG_Client_RejectedServerFull");
	DelEventHandler("NCEvent_Client_Banned", "FG_ClientBanned");
	DelEventHandler("NCEvent_Client_RejectedServerPassword", "FG_ClientNeedServerPassword");

	DelEventHandler("NCEvent_MasterServer_Connect", "FG_MasterServerOnConnect");
	DelEventHandler("NCEvent_MasterServer_GetServers", "FG_MasterServer_GetServers");
	DelEventHandler("FG_InetRePing", "FG_InetRePing");		// COOP s47

	DelEventHandler("OnRejectedOk", "FG_ClientRejectedOk");
	DelEventHandler("OnNeedPasswordOk", "FG_ClientNeedPasswordOk");
	DelEventHandler("OnNeedPasswordCancel", "FG_ClientNeedPasswordCancel");

	DelEventHandler("OnCreateGame", "FG_OnCreateGame");
	DelEventHandler("OnJoinGame", "FG_OnJoinGame");
	DelEventHandler("OnCancel", "FG_OnCancel");

	DelEventHandler("TableSelectChange", "FG_TableSelectChangeEvent");	
	DelEventHandler("TableActivate", "FG_OnTableDoubleClick");

	DelEventHandler("OnConnectOk", "FG_OnConnectOk");
	DelEventHandler("OnConnectCancel", "FG_OnConnectCancel");

	DelEventHandler("OnAddFavOk", "FG_AddFavOnOk");
	DelEventHandler("OnAddFavDelete", "FG_AddFavOnDelete");
	DelEventHandler("OnAddFavCancel", "FG_AddFavOnCancel");

	DelEventHandler("frame", "FG_OnFrame");
	DelEventHandler("FG_InitialRefresh", "FG_InitialRefresh");
	DelEventHandler("FG_AutoRefresh", "FG_AutoRefresh");
	DelEventHandler("FG_DoTryConnect", "FG_DoTryConnect");
	bFGConnectPending = false;

	bFGAutoRefresh = false;
	DelEventHandler("FG_MasterServerTryConnectTimer", "FG_MasterServerTryConnectTimer");
	DelEventHandler("frame", "FG_MasterServer_GetServersFrameTimer");
	bMasterConnecting = false;

	DelEventHandler("OnRefresh", "FG_OnRefresh");
	DelEventHandler("OnFilter", "FG_OnPlayerSettings");
	DelEventHandler("OnAddFavorites", "FG_OnAddFavorites");
	DelEventHandler("OnRemoveFavoriteSelected", "FG_OnRemoveFavoriteSelected");

	DelEventHandler("TabClick_Local", "FG_TabLocal");
	DelEventHandler("TabClick_Inet", "FG_TabInet");
	DelEventHandler("TabClick_Favorites", "FG_TabFavorites");

	DelEventHandler("eSlideChange", "FG_SlideChange");

	DelEventHandler("DecMaxShipClass", "FG_ShipClassLeft");
	DelEventHandler("AddMaxShipClass", "FG_ShipClassRight");

	DelEventHandler("DecPing", "FG_PingLeft");
	DelEventHandler("AddPing", "FG_PingRight");

	DelEventHandler("CheckButtonChange", "FG_CheckButtonChange");
	DelEventHandler("OnDetails", "FG_OnDetails");
	DelEventHandler("OnDetailsClose", "FG_OnDetailsClose");
	DelEventHandler("NCEvent_SrvDetails", "FG_OnSrvDetails");

	interfaceResultCommand = exitCode;

	EndCancelInterface(true);

	Net_SaveFile(false, &NCFavorites, "Favorites.nsv");
	DeleteAttribute(&NCFavorites, "");
}

void FG_CheckButtonChange()
{
	string sNodeName = GetEventData();
	int iNumber = GetEventData();
	int iState = GetEventData();

	switch (sNodeName)
	{
		case "CHECKBUTTONS_WO_PASSWORD":
			bFG_WOPassword = iState;
		break;
		case "CHECKBUTTONS_FREE_SERVERS":
			bFG_FreeServers = iState;
		break;
		case "CHECKBUTTONS_GAMETYPES":
			switch (iNumber)
			{
				case 1: 	bFG_Deathmatch = iState;		break;
				case 2: 	bFG_TeamDeathmatch = iState;	break;
				case 3: 	bFG_DefendConvoy = iState;		break;
				case 4: 	bFG_CaptureTheFort = iState;	break;
				case 5: 	bFG_LandDuel = iState;			break;
				case 6: 	bFG_Coop = iState;				break;	// COOP s49e
			}
		break;
	}

	FG_FilterChange();
}

bool IsFilterOk(ref rServer)
{
	bool fFavActive = iCurrentServersList == NET_FG_FAVORITE;
	if (fFavActive && sti(rServer.Ping) == 9999 && !bFG_ActiveServers) { return true; }

	if (bFG_WOPassword && sti(rServer.Secure)) { return false; }
	if (bFG_FreeServers && (sti(rServer.NumClients) >= sti(rServer.MaxClients))) { return false; }

	// check gametypes (COOP s27: a land duel has its own switch, its type of the sea is not looked at)
	bool bLandSrv = NetLand_IsAdvert(rServer.IslandID);
	if (bLandSrv && !bFG_LandDuel) { return false; }
	if (!bLandSrv && sti(rServer.GameType) == NETGAME_DEATHMATCH && !bFG_Deathmatch) { return false; }
	if (sti(rServer.GameType) == NETGAME_NAVAL && !bFG_TeamDeathmatch) { return false; }
	if (sti(rServer.GameType) == NETGAME_CONVOY && !bFG_DefendConvoy) { return false; }
	if (sti(rServer.GameType) == NETGAME_FORT && !bFG_CaptureTheFort) { return false; }
	if (sti(rServer.GameType) == NETGAME_COOP && !bFG_Coop) { return false; }	// COOP s49e

	// check credit, max ship class (COOP s49d: a coop host has neither, its server is not dropped by them)
	if (sti(rServer.GameType) != NETGAME_COOP)
	{
		if (sti(rServer.Credit) < iFG_Credit) { return false; }
		if (sti(rServer.MaxClass) < iFG_MaxShipClass) { return false; }
	}
	// check ping
	if (sti(rServer.Ping) > iFG_Ping) { return false; }

	// check map/island
	if (iMapListSelected != 0) 
	{
		if (rServer.IslandID == "" && iMapListSelected != 1) { return false; }	// check for open sea
		// check for island
		string sRow = "tr" + (iMapListSelected + 1);
		
		if (rServer.IslandID != GameInterface.TABLE_MAPLIST.(sRow).td1.IslandID) { return false; }
	}

	return true;
}

void FG_FilterChange()
{
    int i;

    Table_Clear("TABLE_LANSERVER", false, true, false);
    Table_Clear("TABLE_INETSERVER", false, true, false);
    Table_Clear("TABLE_FAVSERVER", false, true, false);

    FG_SelectEmptyServer();

    iCurrentLanServer = -1;
    iCurrentInternetServer = -1;
    iCurrentFavoriteServer = -1;

    iNumLanServersList = 0;
    iNumInternetServersList = 0;
    iNumFavServersList = 0;

    GameInterface.TABLE_LANSERVER.select = -1;
    GameInterface.TABLE_INETSERVER.select = -1;
    GameInterface.TABLE_FAVSERVER.select = -1;

    switch (iCurrentServersList)
    {
        case NET_FG_LAN:
            for (i = 0; i < iNumLanServers; i++)
            {
                if (AddServerToList("TABLE_LANSERVER", &LanServers[i], iNumLanServersList))
                {
                    LanServersList[iNumLanServersList] = i;
                    iNumLanServersList++;
                }
            }

            for (i = 0; i < iNumLanServersList; i++)
            {
                if (LanServers[LanServersList[i]].IP == sCurrentIP &&
                    LanServers[LanServersList[i]].Port == sCurrentPort)
                {
                    SelectServer(&LanServers[LanServersList[i]], i);
                    break;
                }
            }

            Table_UpdateWindow("TABLE_LANSERVER");
        break;

        case NET_FG_INTERNET:
            for (i = 0; i < iNumInternetServers; i++)
            {
                if (AddServerToList("TABLE_INETSERVER", &InternetServers[i], iNumInternetServersList))
                {
                    InternetServersList[iNumInternetServersList] = i;
                    iNumInternetServersList++;
                }
            }

            Table_UpdateWindow("TABLE_INETSERVER");
        break;

        case NET_FG_FAVORITE:
            int iNumFavorites = GetAttributesNum(&NCFavorites);

            for (i = 0; i < iNumFavorites; i++)
            {
                aref arServer = GetAttributeN(&NCFavorites, i);

                if (AddServerToList("TABLE_FAVSERVER", &arServer, iNumFavServersList))
                {
                    FavServersList[iNumFavServersList] = i;
                    iNumFavServersList++;
                }
            }

            if (sCurrentIP != "")
            {
                for (i = 0; i < iNumFavServersList; i++)
                {
                    aref arFavSel = GetAttributeN(&NCFavorites, FavServersList[i]);

                    if (arFavSel.IP == sCurrentIP && arFavSel.Port == sCurrentPort)
                    {
                        iCurrentFavoriteServer = i;
                        SelectServer(&arFavSel, i);
                        break;
                    }
                }
            }

            Table_UpdateWindow("TABLE_FAVSERVER");
        break;
    }
}

int FG_IsShift(int iShift, int iNoShift, int iAlt)
{
	if (XI_IsKeyPressed("shift")) { return iShift; }
	if (XI_IsKeyPressed("alt")) { return iAlt; }
	return iNoShift;
}

void FG_SetCredit()
{
    if (iFG_Credit < 1000) { iFG_Credit = 1000; }
    if (iFG_Credit > 1000000) { iFG_Credit = 1000000; }

    StringCollection_SetTextValue("STRINGS_FILTERS_VALUE", 2, iFG_Credit);

    float fCredit = (iFG_Credit - 1000.0) / 999000.0;

    GameInterface.nodes.SBAR_CREDIT.value = fCredit;

    SendMessage(&GameInterface, "lslf",
        MSG_INTERFACE_MSG_TO_NODE, "SBAR_CREDIT", 0, fCredit);
}

void FG_SlideChange()
{
    string sNodeName = GetEventData();
    int nVal = GetEventData();
    float fVal = GetEventData();

    if (sNodeName != "SBAR_CREDIT") { return; }

    if (fVal < 0.0) { fVal = 0.0; }
    if (fVal > 1.0) { fVal = 1.0; }

    iFG_Credit = 1000 + makeint(fVal * 999000.0);

    FG_SetCredit();
    FG_FilterChange();
}

void FG_ShipClassLeft()
{
	iFG_MaxShipClass = iFG_MaxShipClass - 1;
	if (iFG_MaxShipClass < 1) { iFG_MaxShipClass = 1; }
	StringCollection_SetTextValue("STRINGS_FILTERS_VALUE", 1, iFG_MaxShipClass);
	FG_FilterChange();
}

void FG_ShipClassRight()
{
	iFG_MaxShipClass = iFG_MaxShipClass + 1;
	if (iFG_MaxShipClass > 6) { iFG_MaxShipClass = 6; }
	StringCollection_SetTextValue("STRINGS_FILTERS_VALUE", 1, iFG_MaxShipClass);
	FG_FilterChange();
}

void FG_PingLeft()
{
	iFG_Ping = iFG_Ping - 50;
	if (iFG_Ping < 50) { iFG_Ping = 50; }
	StringCollection_SetTextValue("STRINGS_FILTERS_VALUE", 3, iFG_Ping);
	FG_FilterChange();
}

void FG_PingRight()
{
	iFG_Ping = iFG_Ping + 50;
	StringCollection_SetTextValue("STRINGS_FILTERS_VALUE", 3, iFG_Ping);
	FG_FilterChange();
}

void FG_OnRefresh()
{
	switch (iCurrentServersList)
	{
		case NET_FG_LAN:		
			Table_Clear("TABLE_LANSERVER", false, true, true);
			iNumLanServers = 0; 
			iNumLanServersList = 0;
		break;
		case NET_FG_INTERNET:	
			Table_Clear("TABLE_INETSERVER", false, true, true);
			iNumInternetServers = 0; 
			iNumInternetServersList = 0;

			// if we have first ask
		break;
		case NET_FG_FAVORITE:
			FG_PingFavorites();
		break;
	}

	if (iCurrentServersList != NET_FG_FAVORITE)
	{
		iCurrentLanServer = -1;
		iCurrentInternetServer = -1;
		iCurrentFavoriteServer = -1;
	}

	FG_SelectEmptyServer();
	FindCurrentServers();
}

void FG_OnPlayerSettings()
{
	IDoExit(RC_INTERFACE_NET_PLAYERSETTINGS);
}

void FG_OnFrame()
{
	//Button_SetEnable("BTN_JOINGAME", iCurrentLanServer != -1);

	string sNumServers = "#0 / 0";
	switch (iCurrentServersList)
	{
		case NET_FG_LAN:		sNumServers = "#" + iNumLanServersList + " / " + iNumLanServers;			break;
		case NET_FG_INTERNET:	sNumServers = "#" + iNumInternetServersList + " / " + iNumInternetServers;	break;	
		case NET_FG_FAVORITE:	
			int iNumFavorites = GetAttributesNum(&NCFavorites);
			sNumServers = "#" + iNumFavServersList + " / " + iNumFavorites;	break;
		break;
	}

	// COOP s47d: no answer from the master and no server found: the players see why the list is empty
	if (iCurrentServersList == NET_FG_INTERNET && iNumInternetServers == 0)
	{
		if (bMasterNoAnswer) { sNumServers = "Мастер-сервер не отвечает"; }
	}
	// the counter is the last (5th) string of STRINGS_INFO; the stale header placeholder is gone
	StringCollection_SetText("STRINGS_INFO", 5, sNumServers);

	if (bFavWindowActive)
	{
		Button_SetEnable("BTN_ADDFAV_OK", GameInterface.EDITBOX_SERVERIP.str != "");
		Button_SetEnable("BTN_ADDFAV_DELETE", CheckAttribute(&NCFavorites, GameInterface.EDITBOX_SERVERIP.str));
	}

	Button_SetEnable("BTN_CONNECT_OK", GameInterface.EDITBOX_CONNECT_IP.str != "");
}

void FG_AddFavOnOk()
{
	string sLink;
	string sAddress = GameInterface.EDITBOX_SERVERIP.str;

	// add record to favorites
	string sIP, sPort;
	FG_ParseIPPort(sAddress, &sIP, &sPort);

	int iLen = strlen(sAddress);
	for (int i=0; i<iLen; i++)
	{
		string sChar = GetSymbol(&sAddress, i);
		if (sChar == ".") { sChar = "_"; }
		sLink = sLink + sChar;
	}

	NCFavorites.(sLink) = "";
	NCFavorites.(sLink).IP = sIP;
	NCFavorites.(sLink).Port = sPort;
	NCFavorites.(sLink).Name = "";
	NCFavorites.(sLink).Secure = false;
	NCFavorites.(sLink).Credit = 0;
	NCFavorites.(sLink).MaxClass = 1;
	NCFavorites.(sLink).GameType = NETGAME_DEATHMATCH;
	NCFavorites.(sLink).WeatherID = "";
	NCFavorites.(sLink).IslandID = "";
	NCFavorites.(sLink).NumClients = 0;
	NCFavorites.(sLink).MaxClients = 0;
	NCFavorites.(sLink).Ping = 9999;

	if (iCurrentServersList == NET_FG_FAVORITE) { FG_FilterChange(); }

	FG_AddFavOnCancel();
}

void FG_AddFavOnDelete()
{
	// delete record from favorites
	string sAddress = GameInterface.EDITBOX_SERVERIP.str;
	string sLink = "";
	for (int i=0; i<strlen(sAddress); i++)
	{
		string sChar = GetSymbol(&sAddress, i);
		if (sChar == ".") { sChar = "_"; }
		sLink = sLink + sChar;
	}
	DeleteAttribute(&NCFavorites, sLink);

	if (iCurrentServersList == NET_FG_FAVORITE) { FG_FilterChange(); }
	FG_AddFavOnCancel();
}

void FG_OnRemoveFavoriteSelected()
{
	// Remove the selected favorite by its real attribute name.
	// GetAttributeN() returns a reference; its attribute name is the key
	// stored in NCFavorites (the first item is index 0 as well).
	if (iCurrentServersList != NET_FG_FAVORITE) return;
	if (iCurrentFavoriteServer < 0 || iCurrentFavoriteServer >= iNumFavServersList) return;

	aref arFavorite = GetAttributeN(&NCFavorites, FavServersList[iCurrentFavoriteServer]);
	string sFavoriteKey = GetAttributeName(arFavorite);
	if (sFavoriteKey == "") return;

	DeleteAttribute(&NCFavorites, sFavoriteKey);

	iCurrentFavoriteServer = -1;
	FG_FilterChange();
}

void FG_ShowMainWindow()
{
	XI_WindowDisable("WND_NETFINDGAME", false);

	switch (iCurrentServersList)
	{
		case NET_FG_LAN:		XI_WindowDisable("WND_LANSERVER", false);		break;
		case NET_FG_INTERNET:	XI_WindowDisable("WND_INETSERVER", false);		break;
		case NET_FG_FAVORITE:	XI_WindowDisable("WND_FAVSERVER", false);		break;
	}
}

void FG_AddFavOnCancel()
{
	bFavWindowActive = false;
	XI_WindowShow("WND_ADDFAVORITES", false);
	XI_WindowDisable("WND_ADDFAVORITES", true);

	FG_ShowMainWindow();
}

void FG_OnAddFavorites()
{
	XI_WindowDisable("WND_LANSERVER", true);
	XI_WindowDisable("WND_INETSERVER", true);
	XI_WindowDisable("WND_FAVSERVER", true);

	XI_WindowDisable("WND_NETFINDGAME", true);

	XI_WindowShow("WND_ADDFAVORITES", true);
	XI_WindowDisable("WND_ADDFAVORITES", false);

	string sValue = "";
	switch (iCurrentServersList)
	{
		case NET_FG_LAN:
			if (iCurrentLanServer >= 0)
			{
				sValue = LanServers[ LanServersList[iCurrentLanServer] ].IP + ":" + LanServers[ LanServersList[iCurrentLanServer] ].Port;
			}
			Button_SetEnable("BTN_ADDFAV_DELETE", false);	
		break;
		case NET_FG_INTERNET:
			if (iCurrentInternetServer >= 0)
			{
				sValue = InternetServers[ InternetServersList[iCurrentInternetServer] ].IP + ":" + InternetServers[ InternetServersList[iCurrentInternetServer] ].Port;
			}
			Button_SetEnable("BTN_ADDFAV_DELETE", false);	
		break;
		case NET_FG_FAVORITE:
			if (iCurrentFavoriteServer >= 0 && iCurrentFavoriteServer < iNumFavServersList)
			{
				aref arFavorite = GetAttributeN(&NCFavorites, FavServersList[iCurrentFavoriteServer]);
				sValue = arFavorite.IP + ":" + arFavorite.Port;
				Button_SetEnable("BTN_ADDFAV_DELETE", true);
			}
			else
			{
				Button_SetEnable("BTN_ADDFAV_DELETE", false);
			}
		break;
	}

	GameInterface.EDITBOX_SERVERIP.str = sValue;

	bFavWindowActive = true;
}

// COOP s27: the window "Подробно": the parameters of the selected server (it answers NSC_BROADCAST_DETAILS)
void FG_OnDetails()
{
	XI_WindowDisable("WND_LANSERVER", true);
	XI_WindowDisable("WND_INETSERVER", true);
	XI_WindowDisable("WND_FAVSERVER", true);
	XI_WindowDisable("WND_NETFINDGAME", true);
	XI_WindowShow("WND_DETAILS", true);
	XI_WindowDisable("WND_DETAILS", false);
	SetCurrentNode("BTN_DETAILS_CLOSE");

	if (sCurrentIP == "" || sCurrentPort == "")
	{
		SetFormatedText("TEXT_DETAILS", "Сначала выберите сервер в списке");
		return;
	}
	SetFormatedText("TEXT_DETAILS", sCurrentName);
	AddLineToFormatedText("TEXT_DETAILS", "Запрос параметров...");

	int iSMsg = NMCreate();
	NMAddClientID(iSMsg, DST_INVALID);
	NMAddByte(iSMsg, NC_BROADCAST);
	NMAddByte(iSMsg, NSC_BROADCAST_DETAILS);
	NMAddDword(iSMsg, Net_GetTickCount());
	NetClient_SendMessageDirectToIP(FG_IPStringToInt(sCurrentIP), sti(sCurrentPort), iSMsg);
	NMDelete(iSMsg);
}

void FG_OnSrvDetails()
{
	string sCode = GetEventData();
	Net_DetailsShow("TEXT_DETAILS", sCode);
}

void FG_OnDetailsClose()
{
	XI_WindowShow("WND_DETAILS", false);
	XI_WindowDisable("WND_DETAILS", true);
	FG_ShowMainWindow();
	SetCurrentNode("BTN_DETAILS");
}

void FG_OnCreateGame()
{
	IDoExit(RC_INTERFACE_NET_CREATEGAME);
}

bool FG_ParseIPPort(string sIPPort, ref rIP, ref rPort)
{
	int iFindPos = findSubStr(&sIPPort, ":", 0);
	if (iFindPos < 0) 
	{
		rIP = sIPPort;
		rPort = NET_DEFAULT_SERVER_PORT;
		return true;
	}

	rIP = strcut(sIPPort, 0, iFindPos - 1);
	rPort = strcut(sIPPort, iFindPos + 1, strlen(&sIPPort) - 1);
	return true;
}

void FG_OnConnectOk()
{
	NetClient.ServerPassword = GameInterface.EDITBOX_CONNECT_SERVER_PASSWORD.str;
	NetClient.NickName = GameInterface.EDITBOX_CONNECT_NICK.str;
	NetClient.Password = GameInterface.EDITBOX_CONNECT_PASSWORD.str;

	FG_ParseIPPort(GameInterface.EDITBOX_CONNECT_IP.str, &sCurrentIP, &sCurrentPort);

	// P2P: ask the master server to tell the host about us (opens the NAT of the host), then connect. LAN addresses connect at once
	bFGConnLan = false;
	if (FG_IsPrivateIP(sCurrentIP))
	{
		// s91c: the request again every 1.5 s until the server answers (it was sent once: a server that came up a moment later
		// was not found, the window only counted down)
		bFGConnLan = true;
		bFGP2PConnect = true;
		iFGP2PTime = 0;
		iFGP2PAnswers = iNCConnectAnswers;
		NetClient_TryConnect(sCurrentIP, sti(sCurrentPort));
	}
	else
	{
		bFGConnectPending = true;
		bFGP2PConnect = true;		// COOP s47: FG_OnTryConnectFrame sends the request again until the host answers
		iFGP2PTime = 0;
		iFGP2PAnswers = iNCConnectAnswers;
		bFGP2PPunch = false;
		FG_RequestPunch(sCurrentIP, sti(sCurrentPort));
		SetEventHandler("FG_DoTryConnect", "FG_DoTryConnect", 0);
		PostEvent("FG_DoTryConnect", FG_PUNCH_DELAY);
	}

	XI_WindowShow("WND_CONNECT", false);
	XI_WindowDisable("WND_CONNECT", true);

	// show tryconnect window
	XI_WindowShow("WND_TRYCONNECT", true);
	XI_WindowDisable("WND_TRYCONNECT", false);

	SetCurrentNode("BTN_TRYCONNECT_CANCEL");

	SetFormatedText("TEXT_TRYCONNECT", XI_ConvertString("Net_TryToConnectToServer") +  sCurrentIP + ":" + sCurrentPort);
	SetFormatedText("TEXT_TRYCONNECT_TIMER", XI_ConvertString("Net_TimeToCancelConnection30"));

	SetEventHandler("frame", "FG_OnTryConnectFrame", 0);
	SetEventHandler("OnTryConnectCancel", "FG_OnTryConnectCancel", 0);
	iTryConnectDeltaTime = 0;

	//FG_ShowMainWindow();
}

void FG_OnTryConnectFrame()
{
	iTryConnectDeltaTime = iTryConnectDeltaTime + iRealDeltaTime;

	SetFormatedText("TEXT_TRYCONNECT_TIMER", XI_ConvertString("Net_TimeToCancelConnection") + (30 - (iTryConnectDeltaTime / 1000)) + XI_ConvertString("seconds"));

	// COOP s47 (P2P): no answer of the host yet - the request (and every second time the punch request) is sent again:
	// the first one can reach the router of the host before the host has opened it for us
	if (bFGP2PConnect && !bFGConnectPending)
	{
		if (iNCConnectAnswers != iFGP2PAnswers) { bFGP2PConnect = false; }
		else
		{
			iFGP2PTime = iFGP2PTime + iRealDeltaTime;
			if (iFGP2PTime >= FG_P2P_RESEND)
			{
				iFGP2PTime = 0;
				bFGP2PPunch = !bFGP2PPunch;
				if (bFGP2PPunch && !bFGConnLan) { FG_RequestPunch(sCurrentIP, sti(sCurrentPort)); }
				Trace("P2P: connect request again to " + sCurrentIP + ":" + sCurrentPort);
				NetClient_TryConnect(sCurrentIP, sti(sCurrentPort));
			}
		}
	}

	if (iTryConnectDeltaTime >= 30000)
	{
		DelEventHandler("frame", "FG_OnTryConnectFrame");
		DelEventHandler("OnTryConnectCancel", "FG_OnTryConnectCancel");

		FG_OnTryConnectCancel();
	}
}

void FG_OnTryConnectCancel()
{
	if (bNCCoopRejoin) { FG_CoopRejoinStop(); }		// COOP s49l
	// COOP s49b: the officer leaves the coop host: the connection goes, the client is made again
	if (bFGCoopWait)
	{
		bFGCoopWait = false;
		DelEventHandler("NCEvent_CoopState", "FG_OnCoopState");
		DelEventHandler("NCEvent_StartGame", "FG_CoopStartGame");		// COOP s49f
		StringCollection_SetText("STRINGS_TRYCONNECT", 1, "capFG_TryConnect");
		Net_DeleteClient();
		Net_CreateClient();
	}
	// COOP s47: the download of the map is cancelled: we are connected already, the client is made again
	if (bFGDownloading)
	{
		FG_DlEnd();
		Net_DeleteClient();
		Net_CreateClient();
	}
	NetPreview_Abort("cancel");		// COOP
	bFGConnectPending = false;
	bFGP2PConnect = false;		// COOP s47
	DelEventHandler("FG_DoTryConnect", "FG_DoTryConnect");

	XI_WindowShow("WND_TRYCONNECT", false);
	XI_WindowDisable("WND_TRYCONNECT", true);

	FG_ShowMainWindow();
}

void FG_OnConnectCancel()
{
	XI_WindowShow("WND_CONNECT", false);
	XI_WindowDisable("WND_CONNECT", true);

	FG_ShowMainWindow();
}

void FG_OnJoinGame()
{
	string sImage;

	XI_WindowDisable("WND_LANSERVER", true);
	XI_WindowDisable("WND_INETSERVER", true);
	XI_WindowDisable("WND_FAVSERVER", true);

	XI_WindowDisable("WND_NETFINDGAME", true);

	XI_WindowShow("WND_CONNECT", true);
	XI_WindowDisable("WND_CONNECT", false);

	SetCurrentNode("BTN_CONNECT_CANCEL");

	GameInterface.EDITBOX_CONNECT_IP.str = "";
	if (sCurrentIP != "")
	{
		if (sCurrentPort == "") sCurrentPort = NET_DEFAULT_SERVER_PORT;
		GameInterface.EDITBOX_CONNECT_IP.str = sCurrentIP + ":" + sCurrentPort;
	}
	GameInterface.EDITBOX_CONNECT_NICK.str = NetClient.NickName;
	GameInterface.EDITBOX_CONNECT_PASSWORD.str = NetClient.Password;

	/*NetClient.NickName = GameInterface.EDITBOX_PLAYERNAME.str;
	NetClient.Password = GameInterface.EDITBOX_PLAYERPASSWORD.str;
	NetClient.ShipName = GameInterface.EDITBOX_PLAYERSHIPNAME.str;*/

	/*if (sti(GameInterface.FACESLIST.ListSize))
	{
		sImage = "pic" + (sti(GameInterface.FACESLIST.current) + 1);
		NetClient.FaceImage = GameInterface.FACESLIST.(sImage).FileName.Name;
	}
	if (sti(GameInterface.SAILSLIST.ListSize))
	{
		sImage = "pic" + (sti(GameInterface.SAILSLIST.current) + 1);
		NetClient.SailImage = GameInterface.SAILSLIST.(sImage).FileName.Name;
	}
	if (sti(GameInterface.FLAGSLIST.ListSize))
	{
		sImage = "pic" + (sti(GameInterface.FLAGSLIST.current) + 1);
		NetClient.FlagImage = GameInterface.FLAGSLIST.(sImage).FileName.Name;
	}*/

	//NetClient_TryConnect(sCurrentIP, sti(sCurrentPort));
	//IDoExit(RC_INTERFACE_NET_EXIT);
}

void FG_OnCancel()
{
	Net_Stop();
	IDoExit(RC_INTERFACE_NET_EXIT);

	ReturnToMainMenu();
}

bool AddServerToList(string sTableName, ref rServer, int iIndex)
{
	if (!IsFilterOk(rServer)) { return false; }

	string sRow = "tr" + (iIndex + 1);

	aref arTable; makearef(arTable, GameInterface.(sTableName).(sRow));

	int iColor = argb(255, 255, 255, 255);

	if (iCurrentServersList == NET_FG_FAVORITE && sti(rServer.Ping) == 9999) { iColor = argb(255, 155, 155, 155); }

	for (int i=2; i<8; i++)
	{
		string sColumn = "td" + i;
		arTable.(sColumn).scale = 0.85;
		arTable.(sColumn).valign = "center";
		arTable.(sColumn).color = iColor;
	}

	arTable.td1.str = "";
	if (sti(rServer.Secure))
	{
		arTable.td1.icon.group = "NET_SERVERPASSWORD";
		arTable.td1.icon.image = "locked";
		arTable.td1.icon.offset = "-2,0";
		arTable.td1.icon.width = 16;
		arTable.td1.icon.height = 16;
		//arTable.td1.icon.cellsize = true;
	}
	arTable.td2.str = FG_Clean(rServer.Name);
	arTable.td3.str = "";
	arTable.td4.str = rServer.IP + ":" + rServer.Port;
	if (CheckAttribute(rServer, "PubIP")) { arTable.td4.str = rServer.PubIP + ":" + rServer.PubPort; }	// COOP s47d: own server, the connect stays local
	arTable.td5.str = XI_ConvertString("txtCS_" + NetModes[sti(rServer.GameType)].Name);
	if (NetLand_IsAdvert(rServer.IslandID))
	{
		arTable.td3.str = NetLand_LocName(NetLand_AdvertLoc(rServer.IslandID));
		arTable.td5.str = XI_ConvertString("txtCS_LandDuel");
	}
	if (NetDl_KeyOfAdvert(rServer.IslandID) != "") { arTable.td3.str = "Другое"; }		// COOP s47: a downloaded map
	arTable.td6.str = rServer.NumClients + " / " + rServer.MaxClients;
	arTable.td7.str = rServer.Ping;

	return true; 
}

void AddServer(ref rServer, string sName, string sIP, int wPort, bool bSecure, int iGameType, int iCredit, int iMaxClass, string sWeatherID, string sIslandID, int iNumClients, int iMaxClients, int iPing)
{
	rServer.Name = sName;
	rServer.IP = sIP;
	rServer.Port = wPort;
	rServer.Secure = bSecure;
	rServer.Credit = iCredit;
	rServer.MaxClass = iMaxClass;
	rServer.GameType = iGameType;
	rServer.WeatherID = sWeatherID;
	rServer.IslandID = sIslandID;
	rServer.NumClients = iNumClients;
	rServer.MaxClients = iMaxClients;
	rServer.Ping = iPing;
	DeleteAttribute(rServer, "PubIP");	// COOP s47d: the slots of the list are used again
	DeleteAttribute(rServer, "PubPort");
}

void NetInterface_AddLocalServerToList(string sName, string sIP, int wPort, bool bSecure, int iGameType, int iCredit, int iMaxClass, string sWeatherID, string sIslandID, int iNumClients, int iMaxClients, int iPing)
{
	// COOP: ignore repeated replies from the same IP:port (list had no dedupe)
	for (int iDup=0; iDup<iNumLanServers; iDup++)
	{
		if (LanServers[iDup].IP == sIP && sti(LanServers[iDup].Port) == wPort) { return; }
	}
	AddServer(&LanServers[iNumLanServers], sName, sIP, wPort, bSecure, iGameType, iCredit, iMaxClass, sWeatherID, sIslandID, iNumClients, iMaxClients, iPing);
	if (AddServerToList("TABLE_LANSERVER", &LanServers[iNumLanServers], iNumLanServersList))
	{
		LanServersList[iNumLanServersList] = iNumLanServers;
		iNumLanServersList++;
	}
	iNumLanServers++;
	Table_UpdateWindow("TABLE_LANSERVER");
}

void NetInterface_AddInternetServerToList(string sName, string sIP, int wPort, bool bSecure, int iGameType, int iCredit, int iMaxClass, string sWeatherID, string sIslandID, int iNumClients, int iMaxClients, int iPing)
{
	// COOP s47: the servers are pinged again (FG_InetRePing): one entry per IP:port
	bool bDupLan = FG_IsPrivateIP(sIP);
	for (int iDup=0; iDup<iNumInternetServers; iDup++)
	{
		if (sti(InternetServers[iDup].Port) != wPort) { continue; }
		if (InternetServers[iDup].IP == sIP) { return; }
		// COOP s47b: the same server through its LAN address (FG_InetLanPing) and its public address
		// COOP s47d: or through two LAN addresses of one PC (the adapter of a VPN and the network card)
		// (simple statements: the script compiler fails on "a && (b || f(x[i].y))")
		if (InternetServers[iDup].Name != sName) { continue; }
		if (bDupLan) { return; }
		bool bDupOldLan = FG_IsPrivateIP(InternetServers[iDup].IP);
		if (bDupOldLan) { return; }
	}
	AddServer(&InternetServers[iNumInternetServers], sName, sIP, wPort, bSecure, iGameType, iCredit, iMaxClass, sWeatherID, sIslandID, iNumClients, iMaxClients, iPing);
	if (bDupLan) { FG_SetOwnPublicAddr(&InternetServers[iNumInternetServers], sName, wPort); }	// COOP s47d
	if (AddServerToList("TABLE_INETSERVER", &InternetServers[iNumInternetServers], iNumInternetServersList))
	{
		InternetServersList[iNumInternetServersList] = iNumInternetServers;
		iNumInternetServersList++;
	}
	iNumInternetServers++;
	Table_UpdateWindow("TABLE_INETSERVER");
}

// COOP s47d: this PC hosts the Internet server that answered through a LAN address (FG_InetLanPing): the list shows the public
// address the master told this server (NetServer.Public, the one with the same port first); the connect goes to the LAN address
void FG_SetOwnPublicAddr(ref rServer, string sName, int wPort)
{
	if (!NetServer_IsStarted()) { return; }
	if (!CheckAttribute(&NetServer, "Public")) { return; }
	if (sti(NetServer.ServerPort) != wPort) { return; }
	string sOwnName = FG_Clean(NetServer.ServerName);
	string sAnsName = FG_Clean(sName);
	if (sOwnName != sAnsName) { return; }
	aref arPub;
	makearef(arPub, NetServer.Public);
	int iNum = GetAttributesNum(arPub);
	if (iNum <= 0) { return; }
	int iBest = 0;
	for (int i=0; i<iNum; i++)
	{
		aref arA = GetAttributeN(arPub, i);
		if (sti(arA.Port) == wPort) { iBest = i; break; }
	}
	aref arBest = GetAttributeN(arPub, iBest);
	rServer.PubIP = arBest.IP;
	rServer.PubPort = arBest.Port;
}

// COOP: an attribute that is not there is shown as "(null)": the text is empty instead
string FG_Clean(string sText)
{
	if (sText == "(null)" || sText == "null" || sText == "NULL") { return ""; }
	return sText;
}

// the texture is a packed ".tga.tx" or a plain ".tga" file (a mod keeps its pictures unpacked)
bool FG_TextureExists(string sDir, string sName)
{
	object oTexFiles;
	if (NFFindFiles(&oTexFiles, sDir, sName + ".tga.tx", false) > 0) { return true; }
	object oTexFiles2;
	if (NFFindFiles(&oTexFiles2, sDir, sName + ".tga", false) > 0) { return true; }
	return false;
}

// Find player avatar in custom faces or standard portraits.
string FG_GetProfileFacePath(string sFaceName)
{
	if (sFaceName == "") return "";

	// COOP: an NPC skin of the profile (net\Land.c)
	string sNpcFace = NetLand_NpcFaceTex(sFaceName);
	if (sNpcFace != "") return sNpcFace;

	// Custom multiplayer avatars.
	if (FG_TextureExists("resource\textures\NET\FACES\", sFaceName))
	{
		return "NET\FACES\" + sFaceName + ".tga";
	}

	// Standard single-player portraits.
	if (FG_TextureExists("resource\textures\INTERFACES\PORTRAITS\256\", sFaceName))
	{
		return "INTERFACES\PORTRAITS\256\" + sFaceName + ".tga";
	}

	Trace("FindGame: avatar not found: " + sFaceName);
	return "";
}

void FG_UpdateProfileFace()
{
	string sFacePath = FG_GetProfileFacePath(NetClient.FaceImage);

	if (sFacePath == "")
	{
		Picture_SetPicture("PROFILE_FACE_PICTURE", "");
		return;
	}

	Picture_SetPicture("PROFILE_FACE_PICTURE", sFacePath);

	Trace("FindGame: loading profile avatar: " + sFacePath);
}

// converts "a.b.c.d" to the in_addr integer form used by NetClient_SendMessageDirectToIP
int FG_IPStringToInt(string sIP)
{
	int iResult = 0;
	int iMul = 1;
	int iPos = 0;
	for (int iOct=0; iOct<4; iOct++)
	{
		int iEnd = findSubStr(&sIP, ".", iPos);
		if (iEnd < 0) { iEnd = strlen(&sIP); }
		int iValue = sti(strcut(sIP, iPos, iEnd - 1));
		iResult = iResult + iValue * iMul;
		iMul = iMul * 256;
		iPos = iEnd + 1;
	}
	return iResult;
}

// P2P: private / loopback address - no NAT between us, no punching needed
bool FG_IsPrivateIP(string sIP)
{
	if (findSubStr(&sIP, "192.168.", 0) == 0) { return true; }
	if (findSubStr(&sIP, "10.", 0) == 0) { return true; }
	if (findSubStr(&sIP, "127.", 0) == 0) { return true; }
	if (findSubStr(&sIP, "172.", 0) == 0)
	{
		int iEnd = findSubStr(&sIP, ".", 4);
		if (iEnd > 4)
		{
			int iSecond = sti(strcut(sIP, 4, iEnd - 1));
			if (iSecond >= 16 && iSecond <= 31) { return true; }
		}
	}
	return false;
}

// P2P: tell the master server that we are going to connect to sIP:wPort; it forwards our address to the host
void FG_RequestPunch(string sIP, int wPort)
{
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, NC_MASTERSERVER);
	NMAddByte(iSMsg, NSC_MASTERSERVER_PUNCH);
	NMAddDword(iSMsg, FG_IPStringToInt(sIP));
	NMAddWord(iSMsg, ntohs(wPort));
	NetClient_SendMasterServerMessage(sMasterServerAddress, iMasterServerPort, iSMsg);
	NMDelete(iSMsg);
	Trace("P2P: punch request sent to master for " + sIP + ":" + wPort);
}

// COOP s47 (P2P): the servers of the master list that have not answered are pinged again
void FG_InetRePing()
{
	if (!CheckAttribute(&NCInetServers, "list")) { return; }
	aref arList;
	makearef(arList, NCInetServers.list);
	int iNum = GetAttributesNum(arList);
	for (int i=0; i<iNum; i++)
	{
		aref arSrv = GetAttributeN(arList, i);
		int dwIP = sti(arSrv.IP);
		int wPort = sti(arSrv.Port);
		string sIP = inet_ntoa(dwIP);
		bool bHave = false;
		for (int j=0; j<iNumInternetServers; j++)
		{
			if (InternetServers[j].IP == sIP && sti(InternetServers[j].Port) == wPort) { bHave = true; break; }
		}
		if (bHave) { continue; }

		int iSMsg = NMCreate();
		NMAddClientID(iSMsg, DST_INVALID);
		NMAddByte(iSMsg, NC_BROADCAST);
		NMAddByte(iSMsg, NSC_BROADCAST_INET);
		NMAddDword(iSMsg, Net_GetTickCount());
		NetClient_SendMessageDirectToIP(dwIP, wPort, iSMsg);
		NMDelete(iSMsg);
	}
	FG_InetLanPing();
}

// COOP s47b: an Internet server of this PC / LAN is not reached through its public address (no NAT hairpin, a VPN):
// the Internet ping is broadcast in the LAN too (it answers with its LAN address, the connect goes there)
void FG_InetLanPing()
{
	string sOldPort = "" + NET_DEFAULT_SERVER_PORT;
	if (CheckAttribute(&NetClient, "ServerPort")) { sOldPort = NetClient.ServerPort; }
	int iSMsg = NMCreate();
	NMAddClientID(iSMsg, DST_INVALID);
	NMAddByte(iSMsg, NC_BROADCAST);
	NMAddByte(iSMsg, NSC_BROADCAST_INET);
	NMAddDword(iSMsg, Net_GetTickCount());
	int i;
	for (i=0; i<NET_LAN_SCAN_PORTS; i++)
	{
		NetClient.ServerPort = NET_DEFAULT_SERVER_PORT + i;
		NetClient_SendBroadcastMessage(iSMsg);
	}
	if (CheckAttribute(&NCInetServers, "list"))
	{
		aref arList;
		makearef(arList, NCInetServers.list);
		int iNum = GetAttributesNum(arList);
		for (i=0; i<iNum; i++)
		{
			aref arSrv = GetAttributeN(arList, i);
			int wPort = sti(arSrv.Port);
			if (wPort >= NET_DEFAULT_SERVER_PORT && wPort < NET_DEFAULT_SERVER_PORT + NET_LAN_SCAN_PORTS) { continue; }
			bool bSent = false;
			for (int j=0; j<i; j++)
			{
				aref arPrev = GetAttributeN(arList, j);
				if (sti(arPrev.Port) == wPort) { bSent = true; break; }
			}
			if (bSent) { continue; }
			NetClient.ServerPort = wPort;
			NetClient_SendBroadcastMessage(iSMsg);
		}
	}
	NMDelete(iSMsg);
	NetClient.ServerPort = sOldPort;
}

// P2P: delayed connect request (the host has opened its NAT by now)
void FG_DoTryConnect()
{
	DelEventHandler("FG_DoTryConnect", "FG_DoTryConnect");
	if (!bFGConnectPending) { return; }
	bFGConnectPending = false;
	Trace("P2P: connect request sent to " + sCurrentIP + ":" + sCurrentPort);
	NetClient_TryConnect(sCurrentIP, sti(sCurrentPort));
}

// send a broadcast-style ping directly to every favorite; replies update the entry
void FG_PingFavorites()
{
	int iNum = GetAttributesNum(&NCFavorites);
	for (int i=0; i<iNum; i++)
	{
		aref arFav = GetAttributeN(&NCFavorites, i);
		arFav.Ping = 9999;

		int iSMsg = NMCreate();
		NMAddClientID(iSMsg, DST_INVALID);
		NMAddByte(iSMsg, NC_BROADCAST);
		NMAddByte(iSMsg, NSC_BROADCAST_FAVORITE);
		NMAddDword(iSMsg, Net_GetTickCount());
		NetClient_SendMessageDirectToIP(FG_IPStringToInt(arFav.IP), sti(arFav.Port), iSMsg);
		NMDelete(iSMsg);
	}
	FG_FilterChange();
}

// called from NetClient_OnBroadcast when a favorite server answers
void NetInterface_UpdateFavoriteServer(string sName, string sIP, int wPort, bool bSecure, int iGameType, int iCredit, int iMaxClass, string sWeatherID, string sIslandID, int iNumClients, int iMaxClients, int iPing)
{
	int iNum = GetAttributesNum(&NCFavorites);
	for (int i=0; i<iNum; i++)
	{
		aref arFav = GetAttributeN(&NCFavorites, i);
		if (arFav.IP == sIP && sti(arFav.Port) == wPort)
		{
			arFav.Name = sName;
			arFav.Secure = bSecure;
			arFav.GameType = iGameType;
			arFav.Credit = iCredit;
			arFav.MaxClass = iMaxClass;
			arFav.WeatherID = sWeatherID;
			arFav.IslandID = sIslandID;
			arFav.NumClients = iNumClients;
			arFav.MaxClients = iMaxClients;
			arFav.Ping = iPing;
		}
	}
	if (iCurrentServersList == NET_FG_FAVORITE) { FG_FilterChange(); }
}

// COOP s49l: the coop host loads a save (net\coop\CoopClient.c NetClient_CoopRejoin*): the window of the connect connects to
// his address again every 4 s until his new server takes us (FG_ClientAccepted: the window of the coop) or 3 minutes are over
int iFGCoopRjTry = 0;

void FG_CoopRejoinShow()
{
	XI_WindowShow("WND_TRYCONNECT", true);
	XI_WindowDisable("WND_TRYCONNECT", false);
	SetCurrentNode("BTN_TRYCONNECT_CANCEL");
	SetEventHandler("OnTryConnectCancel", "FG_OnTryConnectCancel", 0);
	StringCollection_SetText("STRINGS_TRYCONNECT", 1, "#Кооп: Офицеры");
	sCurrentIP = NCCoopRj.Addr;
	sCurrentPort = NCCoopRj.Port;
	NetClient.NickName = NCCoopRj.Nick;		// s50v: the client of the main menu
	NetClient.Password = NCCoopRj.Pass;
	NetClient.ServerPassword = NCCoopRj.SPass;
	iFGCoopRjTry = 1000;		// the first try in 3 s: the host is still loading
	SetEventHandler("frame", "FG_CoopRejoinFrame", 0);
	FG_CoopRejoinFrame();
}

void FG_CoopRejoinStop()
{
	bNCCoopRejoin = false;
	DelEventHandler("frame", "FG_CoopRejoinFrame");
}

void FG_CoopRejoinFrame()
{
	if (!bNCCoopRejoin) { DelEventHandler("frame", "FG_CoopRejoinFrame"); return; }
	int iLeft = iNCCoopRejoinUntil - Net_GetTickCount();
	if (iLeft <= 0)
	{
		Trace("COOP s49l: the host has not come back in 3 minutes");
		FG_CoopRejoinStop();
		FG_OnTryConnectCancel();
		return;
	}
	SetFormatedText("TEXT_TRYCONNECT", "Хост загружает сохранение. Переподключение к " + sCurrentIP + ":" + sCurrentPort + "...");
	SetFormatedText("TEXT_TRYCONNECT_TIMER", "Ожидание хоста: ещё " + (iLeft / 1000) + " с");
	iFGCoopRjTry = iFGCoopRjTry + iRealDeltaTime;
	if (iFGCoopRjTry < 4000) { return; }
	iFGCoopRjTry = 0;
	if (!FG_IsPrivateIP(sCurrentIP)) { FG_RequestPunch(sCurrentIP, sti(sCurrentPort)); }
	NetClient_TryConnect(sCurrentIP, sti(sCurrentPort));
}
