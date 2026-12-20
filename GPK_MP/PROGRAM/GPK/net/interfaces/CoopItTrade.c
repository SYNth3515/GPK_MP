// ================================================================================================
// s77: the item trader (interface\itemstrade.c on RESOURCE\INI\INTERFACES\itemstrade.ini) on the client of a coop player who
// talked to the trader in the name of the host. The host writes the page 11 (net\coop\CoopHost.c CoopItw_Page): the things of
// the trader and of the officer of the player (his inventory), the prices and the money of the host. A deal goes to the host
// (NSC_COOP_REMOTE kind 3: op 1 buy, 2 sell, 3 close; arg the item of the host, q the pieces, the id to check) and is done
// there: the things go to the officer of the player (his inventory comes back with NSC_COOP_ITEMS), the money is the host's.
// ================================================================================================
int iCoItI = -1;			// the item of the row (the index of the host)
string sCoItId = "";
string sCoItTex = "";
int iCoItPic = 0;
string sCoItNm = "";
int iCoItMe = 0;			// the pieces of our officer
int iCoItTr = 0;			// the pieces of the trader
int iCoItPB = 0;			// what we pay for one
int iCoItPS = 0;			// what we get for one
float fCoItW = 0.0;
int iCoItBS = 0;			// 1 buy, -1 sell
bool bCoItQty = false;
bool bCoItWait = false;
int iCoItWaitAt = 0;

void InitInterface(string iniName)
{
	GameInterface.title = "titleItemsTrade";
	iCoItI = -1;
	bCoItQty = false;
	bCoItWait = false;
	DeleteAttribute(&GameInterface, "TABLE_LIST");
	GameInterface.TABLE_LIST.hr.td1.str = "Предметов";
	GameInterface.TABLE_LIST.hr.td1.scale = 0.9;
	GameInterface.TABLE_LIST.hr.td2.str = "Вес";
	GameInterface.TABLE_LIST.hr.td2.scale = 0.9;
	GameInterface.TABLE_LIST.hr.td3.str = XI_ConvertString("Price sell");
	GameInterface.TABLE_LIST.hr.td3.scale = 0.9;
	GameInterface.TABLE_LIST.hr.td4.str = "Наименование предметов";
	GameInterface.TABLE_LIST.hr.td4.scale = 0.9;
	GameInterface.TABLE_LIST.hr.td5.str = XI_ConvertString("Price buy");
	GameInterface.TABLE_LIST.hr.td5.scale = 0.9;
	GameInterface.TABLE_LIST.hr.td6.str = "Предметов торговца";
	GameInterface.TABLE_LIST.hr.td6.scale = 0.9;
	GameInterface.TABLE_LIST.hr.td7.str = "Вес шт.";
	GameInterface.TABLE_LIST.hr.td7.scale = 0.9;
	GameInterface.qty_edit.str = "0";

	SendMessage(&GameInterface, "ls", MSG_INTERFACE_INIT, iniName);

	SetNodeUsing("CHARACTERS_SCROLL", false);		// the things are the ones of our officer
	SetNodeUsing("LEFTSCROLLBUTTON", false);
	SetNodeUsing("RIGHTSCROLLBUTTON", false);

	SetEventHandler("InterfaceBreak", "CoIt_Cancel", 0);
	SetEventHandler("exitCancel", "CoIt_Cancel", 0);
	SetEventHandler("ievnt_command", "CoIt_Command", 0);
	SetEventHandler("OnTableClick", "CoIt_TableClick", 0);
	SetEventHandler("MouseRClickUP", "CoIt_QtyHide", 0);
	SetEventHandler("ShowHelpHint", "CoIt_Hint", 0);
	SetEventHandler("ShowItemInfo", "CoIt_ItemInfo", 0);
	SetEventHandler("TableSelectChange", "CoIt_TableSel", 0);
	SetEventHandler("TransactionOK", "CoIt_Ok", 0);
	SetEventHandler("confirmChangeQTY_EDIT", "CoIt_QtyConfirm", 0);
	SetEventHandler("ADD_ALL_BUTTON", "CoIt_AddAll", 0);
	SetEventHandler("ADD_BUTTON", "CoIt_Add", 0);
	SetEventHandler("REMOVE_BUTTON", "CoIt_Rem", 0);
	SetEventHandler("REMOVE_ALL_BUTTON", "CoIt_RemAll", 0);
	SetEventHandler("NetCoopItw_Refresh", "CoIt_Refresh", 0);
	SetEventHandler("NetCoopItw_Close", "CoIt_Close", 0);
	SetEventHandler("frame", "CoIt_Frame", 1);

	XI_WindowDisable("QTY_WINDOW", true);
	XI_WindowShow("QTY_WINDOW", false);
	CoIt_Fill();
	Trace("COOP s77: the item trade window of the host is open");
}

string CoIt_P(string sK)
{
	string sA = "p11." + sK;
	if (CheckAttribute(&NCCoopPg, sA)) { return NCCoopPg.(sA); }
	return "";
}

int CoIt_PI(string sK)
{
	string s = CoIt_P(sK);
	if (s == "") { return 0; }
	return sti(s);
}

// "a|b|c": the field n (from 0)
string CoIt_Part(string s, int n)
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

void CoIt_Cancel()
{
	if (bCoItQty) { CoIt_QtyHide(); return; }
	NetClient_CoopRemoteSend(3, 3, 0, 0, "");
	CoIt_Exit();
}

void CoIt_Close()
{
	CoIt_Exit();
}

void CoIt_Exit()
{
	DelEventHandler("InterfaceBreak", "CoIt_Cancel");
	DelEventHandler("exitCancel", "CoIt_Cancel");
	DelEventHandler("ievnt_command", "CoIt_Command");
	DelEventHandler("OnTableClick", "CoIt_TableClick");
	DelEventHandler("MouseRClickUP", "CoIt_QtyHide");
	DelEventHandler("ShowHelpHint", "CoIt_Hint");
	DelEventHandler("ShowItemInfo", "CoIt_ItemInfo");
	DelEventHandler("TableSelectChange", "CoIt_TableSel");
	DelEventHandler("TransactionOK", "CoIt_Ok");
	DelEventHandler("confirmChangeQTY_EDIT", "CoIt_QtyConfirm");
	DelEventHandler("ADD_ALL_BUTTON", "CoIt_AddAll");
	DelEventHandler("ADD_BUTTON", "CoIt_Add");
	DelEventHandler("REMOVE_BUTTON", "CoIt_Rem");
	DelEventHandler("REMOVE_ALL_BUTTON", "CoIt_RemAll");
	DelEventHandler("NetCoopItw_Refresh", "CoIt_Refresh");
	DelEventHandler("NetCoopItw_Close", "CoIt_Close");
	DelEventHandler("frame", "CoIt_Frame");
	DelEventHandler("frame", "CoIt_TableRefresh");
	CloseTooltip();
	NetClient_CoopItwShown(false);
	interfaceResultCommand = RC_INTERFACE_NET_DUMP;
	EndCancelInterface(true);
}

void CoIt_Frame()
{
	if (!bCoItWait) { return; }
	int iA = Net_GetTickCount() - iCoItWaitAt;
	if (iA > 8000 || iA < 0) { bCoItWait = false; SetFormatedText("INFO_TEXT", "Хост не ответил"); }
}

// the new page of the host
void CoIt_Refresh()
{
	bCoItWait = false;
	if (CoIt_P("end") != "")
	{
		if (CoIt_P("msg") != "") { Log_SetStringToLog(CoIt_P("msg")); }
		CoIt_Exit();
		return;
	}
	CoIt_Fill();
	if (bCoItQty) { CoIt_QtyHide(); }
}

void CoIt_Fill()
{
	SetFormatedText("STORECAPTION1", XI_ConvertString("titleItemsTrade") + " (за хоста)");
	string sFace = CoIt_P("face");
	if (sFace != "") { SetNewPicture("MAIN_CHARACTER_PICTURE", "interfaces\portraits\256\face_" + sFace + ".tga"); }
	sFace = CoIt_P("tface");
	if (sFace != "") { SetNewPicture("OTHER_PICTURE", "interfaces\portraits\256\face_" + sFace + ".tga"); }
	SetFormatedText("CAPACITY", "Вес вещей:" + NewStr() + CoIt_PI("w") + " / " + CoIt_PI("wmax"));
	SetFormatedText("STORE_CAPACITY", CoIt_P("tname"));
	SetFormatedText("OUR_GOLD", XI_ConvertString("OurMoney") + " " + FindRussianMoneyString(CoIt_PI("money")));
	string sInfo = "Вещи идут в ваш инвентарь, деньги - хоста";
	if (CoIt_P("msg") != "") { sInfo = CoIt_P("msg") + NewStr() + sInfo; }
	SetFormatedText("INFO_TEXT", sInfo);

	Table_Clear("TABLE_LIST", false, true, false);
	int iLng = LanguageOpenFile("ItemsDescribe.txt");
	int n = 1;
	string row, sR;
	float fW;
	int iMe;
	while (n < 200)
	{
		sR = CoIt_P("i" + n);
		if (sR == "") { break; }
		row = "tr" + n;
		fW = stf(CoIt_Part(sR, 5));
		iMe = sti(CoIt_Part(sR, 6));
		GameInterface.TABLE_LIST.(row).index = n;
		GameInterface.TABLE_LIST.(row).td1.str = iMe;
		GameInterface.TABLE_LIST.(row).td2.str = FloatToString(fW * iMe, 1);
		GameInterface.TABLE_LIST.(row).td7.str = FloatToString(fW, 1);
		GameInterface.TABLE_LIST.(row).td6.str = CoIt_Part(sR, 7);
		GameInterface.TABLE_LIST.(row).td4.icon.group = CoIt_Part(sR, 2);
		GameInterface.TABLE_LIST.(row).td4.icon.image = "itm" + CoIt_Part(sR, 3);
		GameInterface.TABLE_LIST.(row).td4.icon.offset = "3, 0";
		GameInterface.TABLE_LIST.(row).td4.icon.width = 32;
		GameInterface.TABLE_LIST.(row).td4.icon.height = 32;
		GameInterface.TABLE_LIST.(row).td4.textoffset = "31,0";
		GameInterface.TABLE_LIST.(row).td4.str = LanguageConvertString(iLng, CoIt_Part(sR, 4));
		GameInterface.TABLE_LIST.(row).td4.scale = 0.9;
		GameInterface.TABLE_LIST.(row).td3.str = CoIt_Part(sR, 8);
		GameInterface.TABLE_LIST.(row).td5.str = CoIt_Part(sR, 9);
		n++;
	}
	LanguageCloseFile(iLng);
	SetEventHandler("frame", "CoIt_TableRefresh", 0);
}

void CoIt_TableRefresh()
{
	DelEventHandler("frame", "CoIt_TableRefresh");
	SendMessage(&GameInterface, "lsl", MSG_INTERFACE_MSG_TO_NODE, "TABLE_LIST", 0);
}

void CoIt_TableClick()
{
	string sControl = GetEventData();
	int iRow = GetEventData();
	int iColumn = GetEventData();
	Table_UpdateWindow(sControl);
}

void CoIt_TableSel()
{
	string sControl = GetEventData();
	int iSelected = GetEventData();
	if (bCoItQty) { CoIt_ItemLoad(iSelected); CoIt_QtyChange(); }
}

// the row n of the page into the variables of the window
bool CoIt_ItemLoad(int n)
{
	string sR = CoIt_P("i" + n);
	if (sR == "") { iCoItI = -1; return false; }
	iCoItI = sti(CoIt_Part(sR, 0));
	sCoItId = CoIt_Part(sR, 1);
	sCoItTex = CoIt_Part(sR, 2);
	iCoItPic = sti(CoIt_Part(sR, 3));
	fCoItW = stf(CoIt_Part(sR, 5));
	iCoItMe = sti(CoIt_Part(sR, 6));
	iCoItTr = sti(CoIt_Part(sR, 7));
	iCoItPB = sti(CoIt_Part(sR, 8));
	iCoItPS = sti(CoIt_Part(sR, 9));
	int iLng = LanguageOpenFile("ItemsDescribe.txt");
	sCoItNm = LanguageConvertString(iLng, CoIt_Part(sR, 4));
	LanguageCloseFile(iLng);
	iCoItBS = 0;
	GameInterface.qty_edit.str = "0";
	SetNewGroupPicture("QTY_GOODS_PICTURE", sCoItTex, "itm" + iCoItPic);
	SetFormatedText("QTY_CAPTION", sCoItNm);
	SetFormatedText("QTY_GOODS_INFO", XI_ConvertString("weight") + " " + FloatToString(fCoItW, 1));
	SetFormatedText("QTY_INFO_STORE_QTY", "" + iCoItTr);
	SetFormatedText("QTY_INFO_SHIP_QTY", "" + iCoItMe);
	SetFormatedText("QTY_INFO_STORE_PRICE", XI_ConvertString("Price buy") + NewStr() + iCoItPS);
	SetFormatedText("QTY_INFO_SHIP_PRICE", XI_ConvertString("Price sell") + NewStr() + iCoItPB);
	SetFormatedText("QTY_TypeOperation", "");
	SetFormatedText("QTY_Result", "");
	return true;
}

int CoIt_SelRow()
{
	if (!CheckAttribute(&GameInterface, "TABLE_LIST.select")) { return 1; }
	int n = sti(GameInterface.TABLE_LIST.select);
	if (n < 1) { n = 1; }
	return n;
}

void CoIt_ItemInfo()
{
	if (bCoItQty) { CoIt_Ok(); return; }
	CoIt_QtyShow();
}

void CoIt_QtyShow()
{
	if (!CoIt_ItemLoad(CoIt_SelRow())) { return; }
	XI_WindowDisable("QTY_WINDOW", false);
	XI_WindowShow("QTY_WINDOW", true);
	bCoItQty = true;
	CoIt_QtyChange();
}

void CoIt_QtyHide()
{
	CloseTooltip();
	GameInterface.qty_edit.str = "0";
	XI_WindowDisable("QTY_WINDOW", true);
	XI_WindowShow("QTY_WINDOW", false);
	bCoItQty = false;
	SetCurrentNode("TABLE_LIST");
}

void CoIt_QtyConfirm()
{
	CoIt_QtyChange();
	SetCurrentNode("QTY_OK_BUTTON");
}

// the numbers of the host (he checks the deal again): q > 0 buy, q < 0 sell
void CoIt_QtyChange()
{
	if (iCoItI < 0) { return; }
	int q = sti(GameInterface.qty_edit.str);
	int iMoney = CoIt_PI("money");
	float fFree = makefloat(CoIt_PI("wmax") - CoIt_PI("w"));
	int iK;
	if (q == 0) { iCoItBS = 0; }
	else
	{
		if (q < 0 || iCoItBS == -1)
		{
			if (iCoItBS != -1) { q = -q; }
			iCoItBS = -1;
			if (q > iCoItMe) { q = iCoItMe; }
		}
		else
		{
			iCoItBS = 1;
			if (q > iCoItTr) { q = iCoItTr; }
			if (iCoItPB > 0)
			{
				iK = iMoney / iCoItPB;
				if (q > iK) { q = iK; }
			}
			if (fCoItW > 0.0)
			{
				iK = makeint(fFree / fCoItW + 0.001);
				if (iK < 0) { iK = 0; }
				if (q > iK) { q = iK; }
			}
		}
	}
	if (q <= 0) { q = 0; iCoItBS = 0; }
	GameInterface.qty_edit.str = q;
	if (iCoItBS == 0)
	{
		SetFormatedText("QTY_TypeOperation", "");
		SetFormatedText("QTY_Result", "");
	}
	if (iCoItBS == 1)
	{
		SetFormatedText("QTY_TypeOperation", "Купить");
		SetFormatedText("QTY_Result", "Золото " + (iCoItPB * q) + ", вес " + FloatToString(fCoItW * q, 1));
	}
	if (iCoItBS == -1)
	{
		SetFormatedText("QTY_TypeOperation", "Продать");
		SetFormatedText("QTY_Result", "Золото " + (iCoItPS * q) + ", вес " + FloatToString(fCoItW * q, 1));
	}
	SetFormatedText("QTY_INFO_STORE_QTY", "" + (iCoItTr - iCoItBS * q));
	SetFormatedText("QTY_INFO_SHIP_QTY", "" + (iCoItMe + iCoItBS * q));
}

void CoIt_Ok()
{
	CoIt_QtyChange();
	int q = sti(GameInterface.qty_edit.str);
	if (iCoItBS == 0 || q <= 0 || iCoItI < 0) { CoIt_QtyHide(); return; }
	if (bCoItWait) { return; }
	bCoItWait = true;
	iCoItWaitAt = Net_GetTickCount();
	int iOp = 1;
	if (iCoItBS == -1) { iOp = 2; }
	NetClient_CoopRemoteSend(3, iOp, iCoItI, q, sCoItId);
	SetFormatedText("INFO_TEXT", "Сделка ушла хосту...");
	CoIt_QtyHide();
}

void CoIt_Add()
{
	if (!bCoItQty) { return; }
	int q = sti(GameInterface.qty_edit.str);
	if (iCoItBS == 0) { q = 1; }
	else
	{
		if (iCoItBS == 1) { q = q + 1; }
		else { q = -(q - 1); }
		iCoItBS = 0;
	}
	GameInterface.qty_edit.str = q;
	CoIt_QtyChange();
}

void CoIt_Rem()
{
	if (!bCoItQty) { return; }
	int q = sti(GameInterface.qty_edit.str);
	if (iCoItBS == 0) { q = -1; }
	else
	{
		if (iCoItBS == -1) { q = -(q + 1); }
		else { q = q - 1; }
		iCoItBS = 0;
	}
	GameInterface.qty_edit.str = q;
	CoIt_QtyChange();
}

void CoIt_AddAll()
{
	if (!bCoItQty) { CoIt_QtyShow(); }
	if (!bCoItQty) { return; }
	iCoItBS = 0;
	GameInterface.qty_edit.str = iCoItTr;
	CoIt_QtyChange();
}

void CoIt_RemAll()
{
	if (!bCoItQty) { CoIt_QtyShow(); }
	if (!bCoItQty) { return; }
	iCoItBS = 0;
	GameInterface.qty_edit.str = -iCoItMe;
	CoIt_QtyChange();
}

void CoIt_Command()
{
	string comName = GetEventData();
	string nodName = GetEventData();
	if (nodName != "QTY_OK_BUTTON" && nodName != "QTY_CANCEL_BUTTON" && nodName != "TABLE_LIST") { return; }
	if (comName == "leftstep") { if (!bCoItQty) { CoIt_QtyShow(); } CoIt_Add(); }
	if (comName == "rightstep") { if (!bCoItQty) { CoIt_QtyShow(); } CoIt_Rem(); }
	if (comName == "speedleft") { CoIt_AddAll(); }
	if (comName == "speedright") { CoIt_RemAll(); }
}

void CoIt_Hint()
{
	if (bCoItQty) { return; }
	CreateTooltip("#Торговля за хоста", "Сделки совершает хост: его деньги, его цены. Купленные вещи идут в ваш инвентарь, проданные - из него (надетое не продаётся). Двойной клик или Enter - покупка / продажа, лево / право - по одной, Shift - максимум.", argb(255,255,255,255), "", argb(255,192,192,192), "", argb(255,255,255,255), "", argb(255,255,255,255), "none", "none", "none", 64, 64);
}
