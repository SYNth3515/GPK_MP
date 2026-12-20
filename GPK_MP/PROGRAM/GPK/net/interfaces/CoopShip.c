// ================================================================================================
// s57: the F2 window of the ship of single player (interface\ship.c on RESOURCE\INI\INTERFACES\ship.ini) on the client of
// a coop player: the squadron of the host as the host sees it, the ship of this player (or the ship of the host) chosen at
// the start. The host writes the page 2 (net\coop\CoopHost.c CoopPg_Ship, CoopPg_ShipSp, CoopPg_ShipList), the client keeps
// it in NCCoopPg.p2 (net\coop\CoopClient.c). Nothing here touches the ships of the client: the mine (NSC_COOP_ITEMACT 7) and
// the brander (NSC_COOP_ITEMACT 8) are done by the host, for the own ship only
// ================================================================================================
int iCoShCur = -1;			// the picture of the list shown now
string sCoShWho = "";		// the character asked from the host ("" the own officer)
bool bCoShScroll = false;	// the list has the squadron of the host
string sCoShTable = "";
string sCoShRow = "";
bool bCoShData = false;		// the tables show a ship
bool bCoShQty = false;		// the window of a good is open
string sCoShShc = "";		// the captain of the ship shown (the cursor of the hold stays on the same ship)

void InitInterface(string iniName)
{
	GameInterface.title = "titleShip";
	sCoShWho = "";
	iCoShCur = -1;
	sCoShTable = "";
	sCoShRow = "";
	sCoShShc = "";
	bCoShData = false;
	bCoShScroll = false;
	bCoShQty = false;
	DeleteAttribute(&NCCoopPg, "p2");		// s58: the old page: the list is not filled again
	CoSh_FillScroll();
	DeleteAttribute(&GameInterface, "TABLE_LIST");
	DeleteAttribute(&GameInterface, "TABLE_OTHER");
	DeleteAttribute(&GameInterface, "TABLE_CREW");
	CoSh_BarInit("BAR_Sailors", 1);
	CoSh_BarInit("BAR_Cannoners", 1);
	CoSh_BarInit("BAR_Soldiers", 1);
	CoSh_BarInit("BAR_CrewMoral", 0);
	GameInterface.edit_box.str = "";

	SendMessage(&GameInterface, "ls", MSG_INTERFACE_INIT, iniName);

	SetEventHandler("InterfaceBreak", "CoSh_Cancel", 0);
	SetEventHandler("exitCancel", "CoSh_Cancel", 0);
	SetEventHandler("ievnt_command", "CoSh_Command", 0);
	SetEventHandler("frame", "CoSh_Frame", 1);
	SetEventHandler("ShowInfoWindow", "CoSh_InfoShow", 0);
	SetEventHandler("MouseRClickUp", "CoSh_InfoHide", 0);
	SetEventHandler("TableSelectChange", "CoSh_TableSel", 0);
	SetEventHandler("ShowItemInfo", "CoSh_GoodShow", 0);
	SetEventHandler("GoodsExitCancel", "CoSh_GoodHide", 0);
	SetEventHandler("NetCoopInfo_Refresh", "CoSh_Refresh", 0);
	SetEventHandler("NetCoopItems_Close", "CoSh_Close", 0);

	XI_RegistryExitKey("IExit_F2");

	EI_CreateFrame("SHIP_BIG_PICTURE_BORDER", XI_WX + 156,78, XI_WX + 366,313);
	EI_CreateHLine("SHIP_BIG_PICTURE_BORDER", XI_WX + 161,284, XI_WX + 361,1, 4);
	EI_CreateFrame("SHIP_BIG_PICTURE_BORDER", XI_WX + 20,85, XI_WX + 134,199);
	EI_CreateHLine("SHIP_BIG_PICTURE_BORDER", XI_WX + 8,225, XI_WX + 147,1, 4);
	EI_CreateHLine("SHIP_BIG_PICTURE_BORDER", XI_WX + 8,204, XI_WX + 147,1, 4);
	EI_CreateHLine("SHIP_BIG_PICTURE_BORDER", XI_WX + 657,214, XI_WX + 789,1, 4);
	SetNewGroupPicture("CREW_PICTURE", "SHIP_STATE_ICONS", "Crew");
	SetNewGroupPicture("Money_PIC", "ICONS_CHAR", "Money");
	SetFormatedText("Money_TEXT", "");

	GameInterface.TABLE_LIST.hr.td1.str = "Товары в трюме";
	GameInterface.TABLE_LIST.hr.td1.scale = 0.9;
	GameInterface.TABLE_LIST.hr.td2.str = "Кол-во";
	GameInterface.TABLE_LIST.hr.td2.scale = 0.9;
	GameInterface.TABLE_LIST.hr.td3.str = "Вес";
	GameInterface.TABLE_LIST.hr.td3.scale = 0.9;
	GameInterface.TABLE_LIST.hr.td4.str = "Пачка";
	GameInterface.TABLE_LIST.hr.td4.scale = 0.9;
	GameInterface.TABLE_LIST.hr.td5.str = "Вес пачки";
	GameInterface.TABLE_LIST.hr.td5.scale = 0.9;
	GameInterface.TABLE_LIST.select = 0;

	SetSelectable("EDIT_BOX", false);
	SetSelectable("CREW_MORALE_BUTTON", false);
	SetNodeUsing("CREW_PARTITION", false);
	SetFormatedText("HERO_NAME", "Запрос к хосту...");
	SetCurrentNode("SHIPS_SCROLL");
	NetClient_CoopInfoShown(true);
	CoSh_Request();
	CoSh_Show();
}

void CoSh_BarInit(string sB, int iMin)
{
	GameInterface.StatusLine.(sB).Max = 100;
	GameInterface.StatusLine.(sB).Min = iMin;
	GameInterface.StatusLine.(sB).Value = iMin;
}

void CoSh_Bar(string sB, int v)
{
	GameInterface.StatusLine.(sB).Value = v;
	SendMessage(&GameInterface, "lsl", MSG_INTERFACE_MSG_TO_NODE, sB, 0);
}

void CoSh_Cancel()
{
	CoSh_Exit();
}

void CoSh_Close()
{
	CoSh_Exit();
}

void CoSh_Exit()
{
	DelEventHandler("InterfaceBreak", "CoSh_Cancel");
	DelEventHandler("exitCancel", "CoSh_Cancel");
	DelEventHandler("ievnt_command", "CoSh_Command");
	DelEventHandler("frame", "CoSh_Frame");
	DelEventHandler("ShowInfoWindow", "CoSh_InfoShow");
	DelEventHandler("MouseRClickUp", "CoSh_InfoHide");
	DelEventHandler("TableSelectChange", "CoSh_TableSel");
	DelEventHandler("ShowItemInfo", "CoSh_GoodShow");
	DelEventHandler("GoodsExitCancel", "CoSh_GoodHide");
	DelEventHandler("NetCoopInfo_Refresh", "CoSh_Refresh");
	DelEventHandler("NetCoopItems_Close", "CoSh_Close");
	CloseTooltip();
	NetClient_CoopInfoShown(false);
	interfaceResultCommand = RC_INTERFACE_NET_DUMP;
	EndCancelInterface(true);
}

// the top buttons: the other F2 windows of the coop (net\coop\CoopClient.c NetClient_CoopF2Go)
void CoSh_GoTab(int iT)
{
	if (iT == 6) { NetClient_CoopF2Last(0); }
	else { NetClient_CoopF2Last(iT); }
	CoSh_Exit();
	PostEvent("NetCoopF2_Go", 150, "l", iT);
}

void CoSh_Command()
{
	string comName = GetEventData();
	string nodName = GetEventData();
	if (comName != "click" && comName != "activate") { return; }
	if (nodName == "I_CHARACTER" || nodName == "I_CHARACTER_2") { CoSh_GoTab(1); return; }
	if (nodName == "I_QUESTBOOK" || nodName == "I_QUESTBOOK_2") { CoSh_GoTab(3); return; }
	if (nodName == "I_NATIONS" || nodName == "I_NATIONS_2") { CoSh_GoTab(4); return; }
	if (nodName == "I_TRADEBOOK" || nodName == "I_TRADEBOOK_2") { CoSh_GoTab(5); return; }
	if (nodName == "I_ITEMS" || nodName == "I_ITEMS_2") { CoSh_GoTab(6); return; }
	if (nodName == "CREW_PARTITION")		// the brander of his own ship (two orders in 30 s)
	{
		if (CoSh_P("ab") != "") { NetClient_CoopItemAct(8, "", 0); Trace("COOP s57: the brander from the ship window"); }
		return;
	}
	if (nodName == "QTY_BOMB_BUTTON")		// a mine from the ship of his page
	{
		if (CoSh_P("am") != "") { NetClient_CoopItemAct(7, "", 0); Trace("COOP s57: the mine from the ship window"); }
		return;
	}
}

// ------------------------------------------------------------------------------------------------ the page of the host
string CoSh_P(string sK)
{
	string sA = "p2." + sK;
	if (CheckAttribute(&NCCoopPg, sA)) { return NCCoopPg.(sA); }
	return "";
}

// "a|b|c": the field n (from 0)
string CoSh_Part(string s, int n)
{
	int iFrom = 0;
	int k = 0;
	int iLen = strlen(s);
	int iE;
	while (iFrom <= iLen)
	{
		iE = findSubStr(s, "|", iFrom);
		if (iE < 0) { iE = iLen; }
		if (k == n)
		{
			if (iE > iFrom) { return strcut(s, iFrom, iE - 1); }
			return "";
		}
		k++;
		iFrom = iE + 1;
	}
	return "";
}

void CoSh_Request()
{
	NetClient_CoopItemAct(5, sCoShWho, 2);
}

void CoSh_Refresh()
{
	int iPg = GetEventData();
	if (iPg != 2) { return; }
	if (!bCoShScroll)
	{
		CoSh_FillScroll();
		if (bCoShScroll) { SendMessage(&GameInterface, "lsl", MSG_INTERFACE_SCROLL_CHANGE, "SHIPS_SCROLL", -1); }
	}
	CoSh_Show();
}

// ------------------------------------------------------------------------------------------------ the list of the squadron
// as interface\ship.c FillShipsScroll (the rows of the host: "id|ship type|class|line3")
void CoSh_FillScroll()
{
	DeleteAttribute(&GameInterface, "SHIPS_SCROLL");
	GameInterface.SHIPS_SCROLL.current = 0;
	GameInterface.SHIPS_SCROLL.ImagesGroup.t0 = "BLANK_SHIP2";
	GameInterface.SHIPS_SCROLL.BadTex1 = 0;
	GameInterface.SHIPS_SCROLL.BadPic1 = "Not Used2";
	int n = 0;
	int k;
	string sA, sRow, sT, s3;
	while (n < 10)
	{
		if (CoSh_P("sh.c" + (n + 1)) == "") { break; }
		n++;
	}
	if (n <= 0)
	{
		GameInterface.SHIPS_SCROLL.pic1.coop = "0";
		GameInterface.SHIPS_SCROLL.pic1.character = "0";
		GameInterface.SHIPS_SCROLL.pic1.str1 = "#";
		GameInterface.SHIPS_SCROLL.pic1.str2 = "NoneBoat";
		GameInterface.SHIPS_SCROLL.pic1.img1 = "Not Used2";
		GameInterface.SHIPS_SCROLL.pic1.tex1 = 0;
		GameInterface.SHIPS_SCROLL.ListSize = 1;
		GameInterface.SHIPS_SCROLL.NotUsed = 5;
		bCoShScroll = false;
		return;
	}
	for (k=0; k<n; k++)
	{
		sT = CoSh_Part(CoSh_P("sh.c" + (k + 1)), 1);
		if (sT != "") { AddFaceGroup("SHIPS_SCROLL.ImagesGroup", "SHIPS_" + sT); }
	}
	int iOwn = 0;
	for (k=0; k<n; k++)
	{
		sRow = CoSh_P("sh.c" + (k + 1));
		sA = "pic" + (k + 1);
		sT = CoSh_Part(sRow, 1);
		s3 = CoSh_Part(sRow, 3);
		if (CoSh_Part(sRow, 0) == "own") { iOwn = k; }
		GameInterface.SHIPS_SCROLL.(sA).coop = CoSh_Part(sRow, 0);
		GameInterface.SHIPS_SCROLL.(sA).character = "0";
		if (sT == "")
		{
			GameInterface.SHIPS_SCROLL.(sA).str1 = "#";
			GameInterface.SHIPS_SCROLL.(sA).str2 = "NoneBoat";
			GameInterface.SHIPS_SCROLL.(sA).img1 = "Not Used2";
			GameInterface.SHIPS_SCROLL.(sA).tex1 = 0;
		}
		else
		{
			GameInterface.SHIPS_SCROLL.(sA).str1 = "#" + "Класс " + CoSh_Part(sRow, 2);
			GameInterface.SHIPS_SCROLL.(sA).str2 = sT;
			GameInterface.SHIPS_SCROLL.(sA).img1 = "ship";
			GameInterface.SHIPS_SCROLL.(sA).tex1 = FindFaceGroupNum("SHIPS_SCROLL.ImagesGroup", "SHIPS_" + sT);
		}
		if (s3 != "") { GameInterface.SHIPS_SCROLL.(sA).str3 = "#" + s3; }
	}
	GameInterface.SHIPS_SCROLL.ListSize = n;
	k = 5 - n + 1;
	if (k < 0) { k = 0; }
	GameInterface.SHIPS_SCROLL.NotUsed = k;
	GameInterface.SHIPS_SCROLL.current = iOwn;
	iCoShCur = iOwn;
	bCoShScroll = true;
}

void CoSh_Frame()
{
	if (!bCoShScroll) { return; }
	if (bCoShQty) { return; }
	if (GetCurrentNode() != "SHIPS_SCROLL") { return; }
	int iC = sti(GameInterface.SHIPS_SCROLL.current);
	if (iC == iCoShCur) { return; }
	iCoShCur = iC;
	string sA = "pic" + (iC + 1);
	if (!CheckAttribute(&GameInterface, "SHIPS_SCROLL." + sA + ".coop")) { return; }
	string sId = GameInterface.SHIPS_SCROLL.(sA).coop;
	if (sId == "0") { return; }
	if (sId == "own") { sId = ""; }
	sCoShWho = sId;
	CoSh_Request();
	CoSh_Show();
}

// ------------------------------------------------------------------------------------------------ the ship
void CoSh_Show()
{
	if (!CheckAttribute(&NCCoopPg, "p2.ok")) { CoSh_Wait(); return; }
	if (CoSh_P("who") != sCoShWho) { CoSh_Wait(); return; }
	if (CoSh_P("none") != "") { CoSh_None(); return; }
	if (CoSh_P("shc") == "") { CoSh_Wait(); return; }
	CoSh_Fill();
}

void CoSh_Wait()
{
	SetFormatedText("HERO_NAME", "Запрос к хосту...");
}

// as interface\ship.c OnShipScrollChange begins: a ship may be absent
void CoSh_Clear()
{
	SetFormatedText("SHIP_RANK", "");
	SetFormatedText("CREW_QTY", "");
	SetFormatedText("FOOD", "");
	SetFormatedText("FOOD_SHIP", "");
	SetFormatedText("MONEY_SHIP", "");
	SetFormatedText("CREW_MORALE_TEXT", "");
	SetNewGroupPicture("CREW_MORALE_PIC", "MORALE_SMALL", GetMoraleGroupPicture(1));
	SetNodeUsing("CREW_PARTITION", false);
	Table_Clear("TABLE_LIST", false, true, false);
	Table_Clear("TABLE_OTHER", false, true, false);
	Table_Clear("TABLE_CREW", false, true, false);
}

void CoSh_None()
{
	bCoShData = false;
	CoSh_Clear();
	SetFormatedText("HERO_NAME", XI_ConvertString("NoneBoat"));
	SetFormatedText("HERO_RANK", "");
	SetFormatedText("Money_TEXT", CoSh_P("hmon"));
	SetNewPicture("SHIP_BIG_PICTURE", "interfaces\blank_ship2.tga");
	GameInterface.edit_box.str = XI_ConvertString("NoneBoat");
	SetNodeUsing("BAR_Sailors", false);
	SetNodeUsing("BAR_Cannoners", false);
	SetNodeUsing("BAR_Soldiers", false);
	SetNodeUsing("BAR_CrewMoral", false);
	Table_UpdateWindow("TABLE_LIST");
	Table_UpdateWindow("TABLE_OTHER");
	Table_UpdateWindow("TABLE_CREW");
}

void CoSh_Fill()
{
	bCoShData = true;
	int iColor;
	CoSh_Clear();
	SetNewPicture("MAIN_CHARACTER_PICTURE", "interfaces\portraits\128\face_" + CoSh_P("cfid") + ".tga");
	SetFormatedText("HERO_NAME", CoSh_P("cnm"));
	SetFormatedText("HERO_RANK", CoSh_P("crk"));
	SetFormatedText("Money_TEXT", CoSh_P("hmon"));
	string sB = CoSh_P("sbn");
	if (sB != "") { SetNewPicture("SHIP_BIG_PICTURE", "interfaces\ships\" + sB + ".tga"); }
	else { SetNewPicture("SHIP_BIG_PICTURE", "interfaces\blank_ship2.tga"); }
	GameInterface.edit_box.str = CoSh_P("shn");
	SetFormatedText("SHIP_RANK", CoSh_P("cls"));
	CoSh_Goods();
	CoSh_Other();
	// the food, the pay
	if (CoSh_HasFd()) { CoSh_FoodText("FOOD", CoSh_P("fd")); }
	CoSh_FoodText("FOOD_SHIP", CoSh_P("fds"));
	SetFormatedText("MONEY_SHIP", CoSh_P("msh"));
	// the crew
	SetFormatedText("CREW_QTY", CoSh_P("crq"));
	iColor = argb(255,255,255,255);
	if (CoSh_P("crb") == "1") { iColor = argb(255,255,64,64); }
	SendMessage(&GameInterface, "lslll", MSG_INTERFACE_MSG_TO_NODE, "CREW_QTY", 8, -1, iColor);
	int iMor = sti(CoSh_P("mor"));
	SetNewGroupPicture("CREW_MORALE_PIC", "MORALE_SMALL", GetMoraleGroupPicture(makefloat(iMor)));
	SetFormatedText("CREW_MORALE_TEXT", XI_ConvertString("CrewMorale") + ": " + CoSh_P("morn"));
	SetNodeUsing("BAR_Sailors", true);
	SetNodeUsing("BAR_Cannoners", true);
	SetNodeUsing("BAR_Soldiers", true);
	SetNodeUsing("BAR_CrewMoral", true);
	CoSh_Crew();
	CoSh_Bar("BAR_CrewMoral", iMor);
	// the brander of his own ship on the button of the pay of single player
	if (CoSh_P("ab") != "")
	{
		SetNodeUsing("CREW_PARTITION", true);
		SendMessage(&GameInterface, "lsls", MSG_INTERFACE_MSG_TO_NODE, "CREW_PARTITION", 0, "#Брандер");
	}
	Table_UpdateWindow("TABLE_LIST");
	Table_UpdateWindow("TABLE_OTHER");
	Table_UpdateWindow("TABLE_CREW");
}

// the squadron food line only with more than one ship (the host writes "fd" then)
bool CoSh_HasFd()
{
	if (CoSh_P("fd") != "") { return true; }
	return false;
}

void CoSh_FoodText(string sNode, string sR)
{
	SetFormatedText(sNode, "");
	if (sR == "") { return; }
	SetFormatedText(sNode, CoSh_Part(sR, 0));
	int iD = sti(CoSh_Part(sR, 1));
	int iColor = argb(255,255,192,192);
	if (iD >= 5) { iColor = argb(255,255,255,192); }
	if (iD > 10) { iColor = argb(255,192,255,192); }
	SendMessage(&GameInterface, "lslll", MSG_INTERFACE_MSG_TO_NODE, sNode, 8, -1, iColor);
}

// interface\interface_utils.c SetShipOTHERTable
void CoSh_OtherRow(int i, string sId, string sIcon, string sLabel)
{
	string row = "tr" + i;
	string sR = CoSh_P("o" + i);
	GameInterface.TABLE_OTHER.(row).td1.icon.width = 23;
	GameInterface.TABLE_OTHER.(row).td1.icon.height = 23;
	GameInterface.TABLE_OTHER.(row).td1.icon.offset = "0, 2";
	GameInterface.TABLE_OTHER.(row).td2.align = "left";
	GameInterface.TABLE_OTHER.(row).td2.scale = 0.85;
	GameInterface.TABLE_OTHER.(row).td2.textoffset = "3,0";
	GameInterface.TABLE_OTHER.(row).td3.align = "right";
	GameInterface.TABLE_OTHER.(row).td3.scale = 0.85;
	GameInterface.TABLE_OTHER.(row).UserData.ID = sId;
	GameInterface.TABLE_OTHER.(row).td1.icon.group = "ICONS_CHAR";
	GameInterface.TABLE_OTHER.(row).td1.icon.image = sIcon;
	GameInterface.TABLE_OTHER.(row).td2.str = sLabel;
	GameInterface.TABLE_OTHER.(row).td3.str = CoSh_Part(sR, 0);
	if (CoSh_Part(sR, 1) == "1") { GameInterface.TABLE_OTHER.(row).td3.color = argb(255,128,255,255); }
	else { GameInterface.TABLE_OTHER.(row).td3.color = argb(255,255,255,255); }
}

void CoSh_Other()
{
	GameInterface.TABLE_OTHER.select = 0;
	GameInterface.TABLE_OTHER.hr.td1.str = "";
	CoSh_OtherRow(1, "Hull", "Hull", XI_ConvertString("Hull"));
	CoSh_OtherRow(2, "Sails", "Sails", XI_ConvertString("Sails"));
	CoSh_OtherRow(3, "Speed", "Speed", XI_ConvertString("Speed"));
	CoSh_OtherRow(4, "Maneuver", "Maneuver", XI_ConvertString("Maneuver"));
	CoSh_OtherRow(5, "AgainstWind", "AgainstWind", XI_ConvertString("AgainstWind"));
	CoSh_OtherRow(6, "Capacity", "Capacity", XI_ConvertString("Capacity"));
	CoSh_OtherRow(7, "Crew", "Crew", XI_ConvertString("Crew"));
	CoSh_OtherRow(8, "sCannons", "Caliber", XI_ConvertString("sCannons"));
	CoSh_OtherRow(9, "CannonType", "Cannons", CoSh_P("o9l"));
}

// interface\interface_utils.c SetCrewExpTable ("value|name" from the host)
void CoSh_CrewRow(int i, string sId, string sGroup, string sIcon)
{
	string row = "tr" + i;
	GameInterface.TABLE_CREW.(row).td1.icon.width = 23;
	GameInterface.TABLE_CREW.(row).td1.icon.height = 23;
	GameInterface.TABLE_CREW.(row).td1.icon.offset = "0, 2";
	GameInterface.TABLE_CREW.(row).td2.align = "left";
	GameInterface.TABLE_CREW.(row).td2.scale = 0.8;
	GameInterface.TABLE_CREW.(row).td2.textoffset = "3,0";
	GameInterface.TABLE_CREW.(row).td3.align = "right";
	GameInterface.TABLE_CREW.(row).td3.scale = 0.8;
	GameInterface.TABLE_CREW.(row).UserData.ID = sId;
	GameInterface.TABLE_CREW.(row).td1.icon.group = sGroup;
	GameInterface.TABLE_CREW.(row).td1.icon.image = sIcon;
	GameInterface.TABLE_CREW.(row).td2.str = XI_ConvertString(sId);
	GameInterface.TABLE_CREW.(row).td3.str = CoSh_Part(CoSh_P("ex" + i), 1);
}

void CoSh_Crew()
{
	GameInterface.TABLE_CREW.select = 0;
	GameInterface.TABLE_CREW.hr.td1.str = "";
	CoSh_CrewRow(1, "Sailors", "ICONS_CHAR", "Class");
	CoSh_CrewRow(2, "Cannoners", "ICONS_SPEC", "Cannons skill icon");
	CoSh_CrewRow(3, "Soldiers", "ICONS_SPEC", "grappling skill icon");
	CoSh_Bar("BAR_Sailors", CoSh_ExpVal(1));
	CoSh_Bar("BAR_Cannoners", CoSh_ExpVal(2));
	CoSh_Bar("BAR_Soldiers", CoSh_ExpVal(3));
}

int CoSh_ExpVal(int i)
{
	int v = sti(CoSh_Part(CoSh_P("ex" + i), 0));
	if (v < 1) { v = 1; }
	return v;
}

// interface\ship.c FillGoodsTable ("index|good|qty|weight|units|weight of the units" from the host)
void CoSh_Goods()
{
	int n = 1;
	string row, sR, sG;
	if (CoSh_P("shc") != sCoShShc)
	{
		GameInterface.TABLE_LIST.select = 0;
		GameInterface.TABLE_LIST.top = 0;
		sCoShShc = CoSh_P("shc");
	}
	while (n < 200)
	{
		sR = CoSh_P("gs.g" + n);
		if (sR == "") { break; }
		row = "tr" + n;
		sG = CoSh_Part(sR, 1);
		GameInterface.TABLE_LIST.(row).index = n;
		GameInterface.TABLE_LIST.(row).gidx = CoSh_Part(sR, 0);
		GameInterface.TABLE_LIST.(row).td2.str = CoSh_Part(sR, 2);
		GameInterface.TABLE_LIST.(row).td3.str = CoSh_Part(sR, 3);
		GameInterface.TABLE_LIST.(row).td4.str = CoSh_Part(sR, 4);
		GameInterface.TABLE_LIST.(row).td5.str = CoSh_Part(sR, 5);
		GameInterface.TABLE_LIST.(row).td1.icon.group = "GOODS";
		GameInterface.TABLE_LIST.(row).td1.icon.image = sG;
		GameInterface.TABLE_LIST.(row).td1.icon.offset = "5, 0";
		GameInterface.TABLE_LIST.(row).td1.icon.width = 32;
		GameInterface.TABLE_LIST.(row).td1.icon.height = 32;
		GameInterface.TABLE_LIST.(row).td1.textoffset = "25,0";
		GameInterface.TABLE_LIST.(row).td1.str = XI_ConvertString(sG);
		GameInterface.TABLE_LIST.(row).td1.scale = 0.88;
		n++;
	}
}

// ------------------------------------------------------------------------------------------------ the window of a good
// interface\ship.c ShowItemInfo / ShowGoodsInfo: only to look and to drop a mine (the host has the cargo)
void CoSh_GoodShow()
{
	if (sCoShTable != "TABLE_LIST") { return; }
	if (!CheckAttribute(&GameInterface, "TABLE_LIST." + sCoShRow + ".index")) { return; }
	int n = sti(GameInterface.TABLE_LIST.(sCoShRow).index);
	string sR = CoSh_P("gs.g" + n);
	if (sR == "") { return; }
	string sG = CoSh_Part(sR, 1);
	CloseTooltip();
	SetFormatedText("QTY_TypeOperation", "");
	SetFormatedText("QTY_Result", "");
	SetNewGroupPicture("QTY_GOODS_PICTURE", "GOODS", sG);
	SetFormatedText("QTY_CAPTION", XI_ConvertString(sG));
	SetFormatedText("QTY_GOODS_INFO", CoSh_P("gd.g" + n));
	SetFormatedText("QTY_INFO_SHIP_QTY", CoSh_Part(sR, 2));
	SetFormatedText("QTY_INFO_STORE_QTY", CoSh_Part(sR, 3));
	SetFormatedText("QTY_INFO_STORE_PRICE", "Вес в трюме");
	SetFormatedText("QTY_INFO_SHIP_PRICE", "Количество в трюме");
	XI_WindowDisable("QTY_WINDOW", false);
	XI_WindowShow("QTY_WINDOW", true);
	XI_WindowDisable("MAIN_WINDOW", true);
	SetNodeUsing("QTY_EDIT", false);
	SetNodeUsing("QTY_ADD_BUTTON", false);
	SetNodeUsing("QTY_REMOVE_BUTTON", false);
	SetNodeUsing("QTY_ADD_ALL_BUTTON", false);
	SetNodeUsing("QTY_REMOVE_ALL_BUTTON", false);
	SetNodeUsing("QTY_OK_BUTTON", false);
	bool bMine = false;
	if (sti(CoSh_Part(sR, 0)) == GOOD_POWDER)
	{
		SetNodeUsing("QTY_BOMB_BUTTON", true);
		if (CoSh_P("am") != "") { bMine = true; }
		SetSelectable("QTY_BOMB_BUTTON", bMine);
	}
	else
	{
		SetNodeUsing("QTY_BOMB_BUTTON", false);
	}
	SetCurrentNode("QTY_CANCEL_BUTTON");
	bCoShQty = true;
}

void CoSh_GoodHide()
{
	XI_WindowDisable("QTY_WINDOW", true);
	XI_WindowShow("QTY_WINDOW", false);
	XI_WindowDisable("MAIN_WINDOW", false);
	SetCurrentNode("TABLE_LIST");
	bCoShQty = false;
}

// ------------------------------------------------------------------------------------------------ the tables, the hints
void CoSh_TableSel()
{
	string sControl = GetEventData();
	int iSel = GetEventData();
	sCoShTable = sControl;
	sCoShRow = "tr" + iSel;
	CoSh_NullSel("TABLE_LIST");
	CoSh_NullSel("TABLE_OTHER");
	CoSh_NullSel("TABLE_CREW");
}

void CoSh_NullSel(string sControl)
{
	if (sControl == sCoShTable) { return; }
	GameInterface.(sControl).select = 0;
	Table_UpdateWindow(sControl);
}

// interface\ship.c ShowInfoWindow
void CoSh_InfoShow()
{
	string sNode = GetCurrentNode();
	string sHeader = "";
	string sText1 = "";
	string sText2 = "";
	string sText3 = "";
	string sGroup = "";
	string sGroupPicture = "";
	string sB = CoSh_P("sbn");
	string sId;
	if (sNode == "SHIP_BIG_PICTURE" || sNode == "SHIPS_SCROLL")
	{
		if (bCoShData && sB != "")
		{
			sHeader = XI_ConvertString(sB);
			sText1 = GetConvertStr(sB, "ShipsDescribe.txt");
		}
		else
		{
			sHeader = XI_ConvertString("NoneBoat");
			sText1 = GetConvertStr("NoneBoat", "ShipsDescribe.txt");
		}
		if (sNode == "SHIPS_SCROLL") { sText2 = "Корабли эскадры хоста. Выберите корабль, чтобы посмотреть его так, как видит хост."; }
	}
	if (sNode == "MAIN_CHARACTER_PICTURE")
	{
		if (!bCoShData) { return; }
		sHeader = CoSh_P("cnm");
		sText1 = "Капитан корабля, ранг " + CoSh_P("crk");
	}
	if (sNode == "TABLE_LIST")
	{
		sHeader = XI_ConvertString("Goods");
		sText1 = GetRPGText("GoodsCargo_hint");
		sText3 = "Двойной клик по товару показывает его описание. С пороха можно сбросить мину со своего корабля.";
	}
	if (sNode == "TABLE_CREW")
	{
		sHeader = GetConvertStr("Crew_Exp", "ShipsDescribe.txt");
		sText1 = GetConvertStr("Crew_Exp_hint", "ShipsDescribe.txt");
	}
	if (sNode == "TABLE_OTHER")
	{
		if (!bCoShData) { return; }
		if (!CheckAttribute(&GameInterface, "TABLE_OTHER." + sCoShRow + ".UserData.ID")) { return; }
		sId = GameInterface.TABLE_OTHER.(sCoShRow).UserData.ID;
		sHeader = XI_ConvertString(sId);
		sText1 = GetConvertStr(sId, "ShipsDescribe.txt");
		sText2 = CoSh_P("t2." + sId);
		sText3 = CoSh_P("t3." + sId);
		if (sId == "CannonType" && sText2 != "")
		{
			sGroup = "GOODS";
			sGroupPicture = CoSh_P("tg.CannonType");
		}
	}
	if (sNode == "CREW_PARTITION")
	{
		sHeader = "Брандер";
		sText1 = "Первый приказ готовит брандер на 30 секунд, второй приказ за это время взрывает ваш корабль рядом с врагом. Нужен порох в трюме и умение 'Брандер' у вашего офицера.";
	}
	if (sHeader == "") { return; }
	CreateTooltip("#" + sHeader, sText1, argb(255,255,255,255), sText2, argb(255,255,192,192), sText3, argb(255,192,255,192), "", argb(255,255,255,255), "-1", sGroup, sGroupPicture, 64, 64);
}

void CoSh_InfoHide()
{
	CloseTooltip();
}
