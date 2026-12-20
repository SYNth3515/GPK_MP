// ================================================================================================
// s69: the store of a colony (interface\store.c on RESOURCE\INI\INTERFACES\store.ini) on the client of a coop player who
// talked to the trader in the name of the host (the switch "Игроки говорят за хоста"). The host writes the page 10
// (net\coop\CoopHost.c CoopShop_Page): the goods of the store and of the ship that trades (the own ship of the player, else
// the ship of the host), the prices of the host, his money. A deal goes to the host (NSC_COOP_REMOTE kind 1: op 1 buy, 2 sell,
// 3 close) and is done there with the functions of single player; the new page comes back. Nothing here touches the client.
// ================================================================================================
int iCoStG = -1;			// the good of the window (the index of the host)
int iCoStShipQ = 0;
int iCoStStoreQ = 0;
int iCoStPB = 0;			// the price we pay (PRICE_TYPE_BUY of single player)
int iCoStPS = 0;			// the price we get (PRICE_TYPE_SELL)
int iCoStTT = 0;			// the trade type (3 contraband)
int iCoStUnits = 1;
float fCoStW = 1.0;
int iCoStBS = 0;			// 1 buy, -1 sell
bool bCoStQty = false;
bool bCoStWait = false;		// a deal went to the host
int iCoStWaitAt = 0;
string sCoStGName = "";
int iCoStShipCur = 0;		// s77: the ship of the squadron that trades (the row of SHIPS_SCROLL)

void InitInterface(string iniName)
{
	GameInterface.title = "titleStore";
	iCoStG = -1;
	bCoStQty = false;
	bCoStWait = false;
	DeleteAttribute(&GameInterface, "TABLE_LIST");
	GameInterface.TABLE_LIST.hr.td1.str = XI_ConvertString("In the hold");
	GameInterface.TABLE_LIST.hr.td1.scale = 0.9;
	GameInterface.TABLE_LIST.hr.td2.str = "Вес";
	GameInterface.TABLE_LIST.hr.td2.scale = 0.9;
	GameInterface.TABLE_LIST.hr.td3.str = XI_ConvertString("Price sell");
	GameInterface.TABLE_LIST.hr.td3.scale = 0.9;
	GameInterface.TABLE_LIST.hr.td4.str = XI_ConvertString("Good name");
	GameInterface.TABLE_LIST.hr.td4.scale = 0.9;
	GameInterface.TABLE_LIST.hr.td5.str = XI_ConvertString("Price buy");
	GameInterface.TABLE_LIST.hr.td5.scale = 0.9;
	GameInterface.TABLE_LIST.hr.td6.str = XI_ConvertString("In the store");
	GameInterface.TABLE_LIST.hr.td6.scale = 0.9;
	GameInterface.TABLE_LIST.hr.td7.str = "Пачка";
	GameInterface.TABLE_LIST.hr.td7.scale = 0.9;
	GameInterface.TABLE_LIST.hr.td8.str = "Вес пачки";
	GameInterface.TABLE_LIST.hr.td8.scale = 0.9;
	GameInterface.qty_edit.str = "0";
	CoSt_ShipsPrep();		// s77

	SendMessage(&GameInterface, "ls", MSG_INTERFACE_INIT, iniName);

	if (CoSt_PI("shn") < 2)		// s77: one ship: nothing to choose
	{
		SetNodeUsing("SHIPS_SCROLL", false);
		SetNodeUsing("LEFTSCROLLBUTTON", false);
		SetNodeUsing("RIGHTSCROLLBUTTON", false);
	}
	SetNodeUsing("OTHER_PICTURE", false);

	SetEventHandler("InterfaceBreak", "CoSt_Cancel", 0);
	SetEventHandler("exitCancel", "CoSt_Cancel", 0);
	SetEventHandler("ievnt_command", "CoSt_Command", 0);
	SetEventHandler("OnTableClick", "CoSt_TableClick", 0);
	SetEventHandler("MouseRClickUP", "CoSt_QtyHide", 0);
	SetEventHandler("ShowHelpHint", "CoSt_Hint", 0);
	SetEventHandler("ShowItemInfo", "CoSt_ItemInfo", 0);
	SetEventHandler("TableSelectChange", "CoSt_TableSel", 0);
	SetEventHandler("TransactionOK", "CoSt_Ok", 0);
	SetEventHandler("confirmChangeQTY_EDIT", "CoSt_QtyConfirm", 0);
	SetEventHandler("ADD_ALL_BUTTON", "CoSt_AddAll", 0);
	SetEventHandler("ADD_BUTTON", "CoSt_Add", 0);
	SetEventHandler("REMOVE_BUTTON", "CoSt_Rem", 0);
	SetEventHandler("REMOVE_ALL_BUTTON", "CoSt_RemAll", 0);
	SetEventHandler("NetCoopStore_Refresh", "CoSt_Refresh", 0);
	SetEventHandler("NetCoopStore_Close", "CoSt_Close", 0);
	SetEventHandler("frame", "CoSt_Frame", 1);

	XI_WindowDisable("QTY_WINDOW", true);
	XI_WindowShow("QTY_WINDOW", false);
	CoSt_Fill();
	Trace("COOP s69: the store window of the host is open");
}

string CoSt_P(string sK)
{
	string sA = "p10." + sK;
	if (CheckAttribute(&NCCoopPg, sA)) { return NCCoopPg.(sA); }
	return "";
}

int CoSt_PI(string sK)
{
	string s = CoSt_P(sK);
	if (s == "") { return 0; }
	return sti(s);
}

// "a|b|c": the field n (from 0)
string CoSt_Part(string s, int n)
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

// the weight of q pieces (packs of iU weigh fW each), as single player counts it
int CoSt_Weight(int q, int iU, float fW)
{
	if (q <= 0) { return 0; }
	if (iU < 1) { iU = 1; }
	int iPacks = (q + iU - 1) / iU;
	return makeint(iPacks * fW + 0.05);
}

void CoSt_Cancel()
{
	if (bCoStQty) { CoSt_QtyHide(); return; }
	NetClient_CoopRemoteSend(1, 3, 0, 0, "");
	CoSt_Exit();
}

void CoSt_Close()
{
	CoSt_Exit();
}

void CoSt_Exit()
{
	DelEventHandler("InterfaceBreak", "CoSt_Cancel");
	DelEventHandler("exitCancel", "CoSt_Cancel");
	DelEventHandler("ievnt_command", "CoSt_Command");
	DelEventHandler("OnTableClick", "CoSt_TableClick");
	DelEventHandler("MouseRClickUP", "CoSt_QtyHide");
	DelEventHandler("ShowHelpHint", "CoSt_Hint");
	DelEventHandler("ShowItemInfo", "CoSt_ItemInfo");
	DelEventHandler("TableSelectChange", "CoSt_TableSel");
	DelEventHandler("TransactionOK", "CoSt_Ok");
	DelEventHandler("confirmChangeQTY_EDIT", "CoSt_QtyConfirm");
	DelEventHandler("ADD_ALL_BUTTON", "CoSt_AddAll");
	DelEventHandler("ADD_BUTTON", "CoSt_Add");
	DelEventHandler("REMOVE_BUTTON", "CoSt_Rem");
	DelEventHandler("REMOVE_ALL_BUTTON", "CoSt_RemAll");
	DelEventHandler("NetCoopStore_Refresh", "CoSt_Refresh");
	DelEventHandler("NetCoopStore_Close", "CoSt_Close");
	DelEventHandler("frame", "CoSt_Frame");
	DelEventHandler("frame", "CoSt_TableRefresh");
	CloseTooltip();
	NetClient_CoopStoreShown(false);
	interfaceResultCommand = RC_INTERFACE_NET_DUMP;
	EndCancelInterface(true);
}

void CoSt_Frame()
{
	CoSt_ShipsFrame();		// s77
	if (!bCoStWait) { return; }
	int iA = Net_GetTickCount() - iCoStWaitAt;
	if (iA > 8000 || iA < 0) { bCoStWait = false; SetFormatedText("INFO_TEXT", "Хост не ответил"); }
}

// the new page of the host
void CoSt_Refresh()
{
	bCoStWait = false;
	if (CoSt_P("end") != "")
	{
		if (CoSt_P("msg") != "") { Log_SetStringToLog(CoSt_P("msg")); }
		CoSt_Exit();
		return;
	}
	CoSt_Fill();
	if (bCoStQty) { CoSt_QtyHide(); }
}

void CoSt_Fill()
{
	string sCol = CoSt_P("col");
	if (sCol == "none") { SetFormatedText("STORECAPTION1", "Торговля с кораблём «" + CoSt_P("tship") + "» (за хоста)"); }		// s70
	else { SetFormatedText("STORECAPTION1", XI_ConvertString("Colony" + sCol) + ": " + XI_ConvertString("titleStore") + " (за хоста)"); }
	string sFace = CoSt_P("face");
	if (sFace != "") { SetNewPicture("MAIN_CHARACTER_PICTURE", "interfaces\portraits\256\face_" + sFace + ".tga"); }
	SetFormatedText("CAPACITY", XI_ConvertString("Capacity") + ":" + NewStr() + CoSt_PI("load") + " / " + CoSt_PI("cap"));
	SetFormatedText("STORE_CAPACITY", XI_ConvertString("store"));
	SetFormatedText("OUR_GOLD", XI_ConvertString("OurMoney") + " " + FindRussianMoneyString(CoSt_PI("money")));
	string sInfo = "Корабль: " + CoSt_P("ship");
	if (CoSt_P("msg") != "") { sInfo = CoSt_P("msg") + NewStr() + sInfo; }
	SetFormatedText("INFO_TEXT", sInfo);

	Table_Clear("TABLE_LIST", false, true, false);
	int n = 1;
	int iColor, iTT;
	string row, sR, sG;
	while (n < 100)
	{
		sR = CoSt_P("g" + n);
		if (sR == "") { break; }
		row = "tr" + n;
		sG = CoSt_Part(sR, 1);
		iTT = sti(CoSt_Part(sR, 6));
		GameInterface.TABLE_LIST.(row).index = n;
		GameInterface.TABLE_LIST.(row).td1.str = CoSt_Part(sR, 2);
		GameInterface.TABLE_LIST.(row).td2.str = CoSt_Weight(sti(CoSt_Part(sR, 2)), sti(CoSt_Part(sR, 7)), stf(CoSt_Part(sR, 8)));
		GameInterface.TABLE_LIST.(row).td7.str = CoSt_Part(sR, 7);
		GameInterface.TABLE_LIST.(row).td8.str = CoSt_Part(sR, 8);
		GameInterface.TABLE_LIST.(row).td6.str = CoSt_Part(sR, 3);
		iColor = argb(255,255,255,255);
		if (iTT == 1) { iColor = argb(255,196,255,196); }
		if (iTT == 2) { iColor = argb(255,196,196,255); }
		if (iTT == 3) { iColor = argb(255,255,196,196); }
		if (CoSt_Part(sR, 9) == "1") { iColor = argb(255,255,192,255); }
		GameInterface.TABLE_LIST.(row).td4.icon.group = "GOODS";
		GameInterface.TABLE_LIST.(row).td4.icon.image = sG;
		GameInterface.TABLE_LIST.(row).td4.icon.offset = "5, 0";
		GameInterface.TABLE_LIST.(row).td4.icon.width = 32;
		GameInterface.TABLE_LIST.(row).td4.icon.height = 32;
		GameInterface.TABLE_LIST.(row).td4.textoffset = "25,0";
		GameInterface.TABLE_LIST.(row).td4.str = XI_ConvertString(sG);
		GameInterface.TABLE_LIST.(row).td4.color = iColor;
		if (iTT == 3) { GameInterface.TABLE_LIST.(row).td5.str = "-"; }
		else { GameInterface.TABLE_LIST.(row).td5.str = CoSt_Part(sR, 5); }
		GameInterface.TABLE_LIST.(row).td3.str = CoSt_Part(sR, 4);
		n++;
	}
	SetEventHandler("frame", "CoSt_TableRefresh", 0);
}

void CoSt_TableRefresh()
{
	DelEventHandler("frame", "CoSt_TableRefresh");
	SendMessage(&GameInterface, "lsl", MSG_INTERFACE_MSG_TO_NODE, "TABLE_LIST", 0);
}

void CoSt_TableClick()
{
	string sControl = GetEventData();
	int iRow = GetEventData();
	int iColumn = GetEventData();
	Table_UpdateWindow(sControl);
}

void CoSt_TableSel()
{
	string sControl = GetEventData();
	int iSelected = GetEventData();
	if (bCoStQty) { CoSt_GoodLoad(iSelected); CoSt_QtyChange(); }
}

// the row n of the page into the variables of the window
bool CoSt_GoodLoad(int n)
{
	string sR = CoSt_P("g" + n);
	if (sR == "") { iCoStG = -1; return false; }
	iCoStG = sti(CoSt_Part(sR, 0));
	sCoStGName = CoSt_Part(sR, 1);
	iCoStShipQ = sti(CoSt_Part(sR, 2));
	iCoStStoreQ = sti(CoSt_Part(sR, 3));
	iCoStPB = sti(CoSt_Part(sR, 4));
	iCoStPS = sti(CoSt_Part(sR, 5));
	iCoStTT = sti(CoSt_Part(sR, 6));
	iCoStUnits = sti(CoSt_Part(sR, 7));
	if (iCoStUnits < 1) { iCoStUnits = 1; }
	fCoStW = stf(CoSt_Part(sR, 8));
	iCoStBS = 0;
	GameInterface.qty_edit.str = "0";
	SetNewGroupPicture("QTY_GOODS_PICTURE", "GOODS", sCoStGName);
	SetFormatedText("QTY_CAPTION", XI_ConvertString(sCoStGName));
	SetFormatedText("QTY_GOODS_INFO", XI_ConvertString("weight") + " " + CoSt_Part(sR, 8) + " " + XI_ConvertString("cwt") + ", пачка " + iCoStUnits + " " + XI_ConvertString("units"));
	SetFormatedText("QTY_INFO_STORE_QTY", "" + iCoStStoreQ);
	SetFormatedText("QTY_INFO_SHIP_QTY", "" + iCoStShipQ);
	if (iCoStTT == 3) { SetFormatedText("QTY_INFO_STORE_PRICE", XI_ConvertString("Price buy") + NewStr() + "-"); }
	else { SetFormatedText("QTY_INFO_STORE_PRICE", XI_ConvertString("Price buy") + NewStr() + iCoStPS); }
	SetFormatedText("QTY_INFO_SHIP_PRICE", XI_ConvertString("Price sell") + NewStr() + iCoStPB);
	SetFormatedText("QTY_TypeOperation", "");
	SetFormatedText("QTY_Result", "");
	SetFormatedText("FOOD_SHIP", "");
	return true;
}

int CoSt_SelRow()
{
	if (!CheckAttribute(&GameInterface, "TABLE_LIST.select")) { return 1; }
	int n = sti(GameInterface.TABLE_LIST.select);
	if (n < 1) { n = 1; }
	return n;
}

void CoSt_ItemInfo()
{
	if (bCoStQty) { CoSt_Ok(); return; }
	CoSt_QtyShow();
}

void CoSt_QtyShow()
{
	if (!CoSt_GoodLoad(CoSt_SelRow())) { return; }
	XI_WindowDisable("QTY_WINDOW", false);
	XI_WindowShow("QTY_WINDOW", true);
	bCoStQty = true;
	CoSt_QtyChange();
}

void CoSt_QtyHide()
{
	CloseTooltip();
	GameInterface.qty_edit.str = "0";
	XI_WindowDisable("QTY_WINDOW", true);
	XI_WindowShow("QTY_WINDOW", false);
	bCoStQty = false;
	SetCurrentNode("TABLE_LIST");
}

void CoSt_QtyConfirm()
{
	CoSt_QtyChange();
	SetCurrentNode("QTY_OK_BUTTON");
}

// interface\store.c ChangeQTY_EDIT with the numbers of the host (the host checks the deal again)
void CoSt_QtyChange()
{
	if (iCoStG < 0) { return; }
	int q = sti(GameInterface.qty_edit.str);
	int iMoney = CoSt_PI("money");
	int iFree = CoSt_PI("cap") - CoSt_PI("load");
	int iW;
	if (q == 0) { iCoStBS = 0; }
	else
	{
		if (q < 0 || iCoStBS == -1)
		{
			if (iCoStBS != -1) { q = -q; }
			iCoStBS = -1;
			if (iCoStTT == 3) { q = 0; }		// contraband is not sold here
			if (q > iCoStShipQ) { q = iCoStShipQ; }
		}
		else
		{
			iCoStBS = 1;
			if (q > iCoStStoreQ) { q = iCoStStoreQ; }
			iW = CoSt_Weight(q, iCoStUnits, fCoStW);
			while (q > 0 && iW > iFree)
			{
				q = q - iCoStUnits;
				if (q < 0) { q = 0; }
				iW = CoSt_Weight(q, iCoStUnits, fCoStW);
			}
			if (iCoStPB > 0)
			{
				if (makeint(iCoStPB * stf(q) / iCoStUnits + 0.5) > iMoney) { q = makeint(stf(iMoney) * iCoStUnits / iCoStPB); }
			}
		}
	}
	if (q <= 0) { q = 0; iCoStBS = 0; }
	GameInterface.qty_edit.str = q;
	iW = CoSt_Weight(q, iCoStUnits, fCoStW);
	if (iCoStBS == 0)
	{
		SetFormatedText("QTY_TypeOperation", "");
		SetFormatedText("QTY_Result", "");
	}
	if (iCoStBS == 1)
	{
		SetFormatedText("QTY_TypeOperation", "Купить");
		SetFormatedText("QTY_Result", "Золото " + makeint(iCoStPB * stf(q) / iCoStUnits + 0.5) + ", вес " + iW + " ц");
	}
	if (iCoStBS == -1)
	{
		SetFormatedText("QTY_TypeOperation", "Продать");
		SetFormatedText("QTY_Result", "Золото " + makeint(iCoStPS * stf(q) / iCoStUnits + 0.5) + ", вес " + iW + " ц");
	}
	SetFormatedText("QTY_INFO_STORE_QTY", "" + (iCoStStoreQ - iCoStBS * q));
	SetFormatedText("QTY_INFO_SHIP_QTY", "" + (iCoStShipQ + iCoStBS * q));
}

void CoSt_Ok()
{
	CoSt_QtyChange();
	int q = sti(GameInterface.qty_edit.str);
	if (iCoStBS == 0 || q <= 0 || iCoStG < 0) { CoSt_QtyHide(); return; }
	if (bCoStWait) { return; }
	bCoStWait = true;
	iCoStWaitAt = Net_GetTickCount();
	int iOp = 1;
	if (iCoStBS == -1) { iOp = 2; }
	NetClient_CoopRemoteSend(1, iOp, iCoStG, q, "");
	SetFormatedText("INFO_TEXT", "Сделка ушла хосту...");
	CoSt_QtyHide();
}

void CoSt_Add()
{
	if (!bCoStQty) { return; }
	int q = sti(GameInterface.qty_edit.str);
	if (iCoStBS == 0) { q = iCoStUnits; }
	else
	{
		if (iCoStBS == 1) { q = q + iCoStUnits; }
		else { q = -(q - iCoStUnits); }
		iCoStBS = 0;
	}
	GameInterface.qty_edit.str = q;
	CoSt_QtyChange();
}

void CoSt_Rem()
{
	if (!bCoStQty) { return; }
	int q = sti(GameInterface.qty_edit.str);
	if (iCoStBS == 0) { q = -iCoStUnits; }
	else
	{
		if (iCoStBS == -1) { q = -(q + iCoStUnits); }
		else { q = q - iCoStUnits; }
		iCoStBS = 0;
	}
	GameInterface.qty_edit.str = q;
	CoSt_QtyChange();
}

void CoSt_AddAll()
{
	if (!bCoStQty) { CoSt_QtyShow(); }
	if (!bCoStQty) { return; }
	iCoStBS = 0;
	GameInterface.qty_edit.str = iCoStStoreQ;
	CoSt_QtyChange();
}

void CoSt_RemAll()
{
	if (!bCoStQty) { CoSt_QtyShow(); }
	if (!bCoStQty) { return; }
	iCoStBS = 0;
	GameInterface.qty_edit.str = -iCoStShipQ;
	CoSt_QtyChange();
}

void CoSt_Command()
{
	string comName = GetEventData();
	string nodName = GetEventData();
	if (nodName != "QTY_OK_BUTTON" && nodName != "QTY_CANCEL_BUTTON" && nodName != "TABLE_LIST") { return; }
	if (comName == "leftstep") { if (!bCoStQty) { CoSt_QtyShow(); } CoSt_Add(); }
	if (comName == "rightstep") { if (!bCoStQty) { CoSt_QtyShow(); } CoSt_Rem(); }
	if (comName == "speedleft") { CoSt_AddAll(); }
	if (comName == "speedright") { CoSt_RemAll(); }
}

void CoSt_Hint()
{
	if (bCoStQty) { return; }
	CreateTooltip("#Торговля за хоста", "Сделки совершает хост: его деньги, его цены. Товар идёт в трюм корабля, выбранного вверху (любой корабль эскадры хоста, сначала ваш). Двойной клик или Enter - покупка / продажа, лево / право - по пачкам, Shift - максимум.", argb(255,255,255,255), "", argb(255,192,192,192), "", argb(255,255,255,255), "", argb(255,255,255,255), "none", "none", "none", 64, 64);
}

// s77: the ships of the squadron of the host in SHIPS_SCROLL (as interface\interface_utils.c FillScrollImageWithCompanionShips does
// with the companions of our own game): the page tells them (sh<n> = slot|type|name|face, shc the one that trades)
void CoSt_ShipsPrep()
{
	DeleteAttribute(&GameInterface, "SHIPS_SCROLL");
	GameInterface.SHIPS_SCROLL.current = 0;
	GameInterface.SHIPS_SCROLL.ImagesGroup.t0 = "BLANK_SHIP2";
	GameInterface.SHIPS_SCROLL.BadTex1 = 0;
	GameInterface.SHIPS_SCROLL.BadPic1 = "Not Used2";
	FillShipList("SHIPS_SCROLL.ImagesGroup", pchar);
	int n = CoSt_PI("shn");
	string sR, sA;
	int iT;
	for (int k=0; k<n; k++)
	{
		sR = CoSt_P("sh" + k);
		iT = sti(CoSt_Part(sR, 1));
		if (iT < 0 || iT >= SHIP_TYPES_QUANTITY) { iT = 0; }
		sA = "pic" + (k + 1);
		GameInterface.SHIPS_SCROLL.(sA).companionIndex = k;
		GameInterface.SHIPS_SCROLL.(sA).img1 = "ship";
		GameInterface.SHIPS_SCROLL.(sA).tex1 = FindFaceGroupNum("SHIPS_SCROLL.ImagesGroup", "SHIPS_" + ShipsTypes[iT].Name);
	}
	GameInterface.SHIPS_SCROLL.ListSize = n;
	GameInterface.SHIPS_SCROLL.NotUsed = 5 - n + 1;
	iCoStShipCur = CoSt_PI("shc");
	if (iCoStShipCur < 0 || iCoStShipCur >= n) { iCoStShipCur = 0; }
	GameInterface.SHIPS_SCROLL.current = iCoStShipCur;
}

// another ship in the scroll: the host trades with it from now on
void CoSt_ShipsFrame()
{
	if (GetCurrentNode() != "SHIPS_SCROLL") { return; }
	if (!CheckAttribute(&GameInterface, "SHIPS_SCROLL.current")) { return; }
	int iCur = sti(GameInterface.SHIPS_SCROLL.current);
	if (iCur == iCoStShipCur) { return; }
	iCoStShipCur = iCur;
	string sR = CoSt_P("sh" + iCur);
	if (sR == "") { return; }
	if (bCoStQty) { CoSt_QtyHide(); }
	bCoStWait = true;
	iCoStWaitAt = Net_GetTickCount();
	NetClient_CoopRemoteSend(1, 5, sti(CoSt_Part(sR, 0)), 0, "");
	SetFormatedText("INFO_TEXT", "Корабль «" + CoSt_Part(sR, 2) + "»...");
}
