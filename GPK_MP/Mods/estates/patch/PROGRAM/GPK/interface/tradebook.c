// mod "estates": the trade book window gets two sub-tabs: "Цены" (the base price lists) and "Предприятия"

void InitInterface(string iniName)
{
    InterfaceStack.SelectMenu_node = "LaunchTradeBook"; // запоминаем, что звать по Ф2
	GameInterface.title = "titleTradeBook";
	SendMessage(&GameInterface,"ls",MSG_INTERFACE_INIT,iniName);

	SetEventHandler("InterfaceBreak","ProcessExitCancel",0);
	SetEventHandler("exitCancel","ProcessExitCancel",0);
    SetEventHandler("ievnt_command","ProcessCommandExecute",0);
    SetEventHandler("TableSelectChange", "TableSelectChange", 0);
    SetEventHandler("ShowInfoWindow","ShowInfoWindow",0);
    SetEventHandler("MouseRClickUp","HideInfoWindow",0);
    
    XI_RegistryExitKey("IExit_F2");
    FillPriceListTown("TABLE_CITY");
	SetEventHandler("eTabControlPress", "Est_TB_Tab", 0);
	Est_TB_Show();
}

void IDoExit(int exitCode)
{
	DelEventHandler("eTabControlPress", "Est_TB_Tab");
	DelEventHandler("InterfaceBreak","ProcessExitCancel");
	DelEventHandler("exitCancel","ProcessExitCancel");
    DelEventHandler("ievnt_command","ProcessCommandExecute");
    DelEventHandler("TableSelectChange", "TableSelectChange");
    DelEventHandler("ShowInfoWindow","ShowInfoWindow");
    DelEventHandler("MouseRClickUp","HideInfoWindow");
    
	interfaceResultCommand = exitCode;
	if( CheckAttribute(&InterfaceStates,"ReloadMenuExit"))
	{
        DeleteAttribute(&InterfaceStates,"ReloadMenuExit");
		EndCancelInterface(false);
	}
	else
	{
		EndCancelInterface(true);
	}
}

void TableSelectChange()
{
	string sControl = GetEventData();
	int iSelected = GetEventData();
    CurTable = sControl;
    CurRow   =  "tr" + (iSelected);
 	//NullSelectTable("TABLE_CITY");
    NullSelectTable("TABLE_GOODS");
    // перерисуем "прайс"
    if (CurTable == "TABLE_CITY")
    {
    	FillPriceList("TABLE_GOODS", GameInterface.(CurTable).(CurRow).UserData.CityID);
    }
	if (CurTable == "TABLE_ESTATES") { Est_TB_Info(iSelected); }
}

void Est_TB_Hide()
{
	SetNodeUsing("TABBTN_EST_PRICES", false);
	SetNodeUsing("TABSTR_EST_PRICES", false);
	SetNodeUsing("TABBTN_EST_ENT", false);
	SetNodeUsing("TABSTR_EST_ENT", false);
	SetNodeUsing("TABLE_ESTATES", false);
	SetNodeUsing("SCROLL_ESTATES", false);
	SetNodeUsing("EST_INFO", false);
}

void Est_TB_Show()
{
	int iSub = 0;
	if (CheckAttribute(&GameInterface, "EstSub")) iSub = sti(GameInterface.EstSub);
	SetNodeUsing("TABBTN_EST_PRICES", true);
	SetNodeUsing("TABSTR_EST_PRICES", true);
	SetNodeUsing("TABBTN_EST_ENT", true);
	SetNodeUsing("TABSTR_EST_ENT", true);
	SetFormatedText("TABSTR_EST_PRICES", "Цены");
	SetFormatedText("TABSTR_EST_ENT", "Предприятия");
	Est_TB_Sub(iSub);
}

void Est_TB_Sub(int iSub)
{
	GameInterface.EstSub = iSub;
	bool bE = false;
	if (iSub == 1) bE = true;
	SetNodeUsing("TABLE_CITY", !bE);
	SetNodeUsing("SCROLL_CITY", !bE);
	SetNodeUsing("TABLE_GOODS", !bE);
	SetNodeUsing("SCROLL_GOODS", !bE);
	SetNodeUsing("TABLE_ESTATES", bE);
	SetNodeUsing("SCROLL_ESTATES", bE);
	SetNodeUsing("EST_INFO", bE);
	string sP1 = "TabDeSelected";
	string sP2 = "TabSelected";
	int c1 = argb(255,255,255,255);
	int c2 = argb(255,196,196,196);
	if (bE)
	{
		sP1 = "TabSelected";
		sP2 = "TabDeSelected";
		c1 = argb(255,196,196,196);
		c2 = argb(255,255,255,255);
	}
	SetNewGroupPicture("TABBTN_EST_PRICES", "TABS", sP1);
	SetNewGroupPicture("TABBTN_EST_ENT", "TABS", sP2);
	SendMessage(&GameInterface,"lslll",MSG_INTERFACE_MSG_TO_NODE,"TABSTR_EST_PRICES", 8,0,c1);
	SendMessage(&GameInterface,"lslll",MSG_INTERFACE_MSG_TO_NODE,"TABSTR_EST_ENT", 8,0,c2);
	if (bE) Est_TB_Fill();
}

void Est_TB_Cell(string sTab, string sRow, string sTd, string sText, float fScale)
{
	GameInterface.(sTab).(sRow).(sTd).str = sText;
	GameInterface.(sTab).(sRow).(sTd).scale = fScale;
}

void Est_TB_Fill()
{
	string sTab = "TABLE_ESTATES";
	string sRow, sC, sR, sK, sM;
	int n, i, cnt, iCol, iNat, iG;
	aref arB, arE;
	Est_Update();
	for (i = 1; i <= 80; i++) { DeleteAttribute(&GameInterface, sTab + ".tr" + i); }
	GameInterface.(sTab).select = 0;
	Est_TB_Cell(sTab, "hr", "td1", "Город", 0.9);
	Est_TB_Cell(sTab, "hr", "td2", "Предприятие", 0.9);
	Est_TB_Cell(sTab, "hr", "td3", "Куплено", 0.9);
	Est_TB_Cell(sTab, "hr", "td4", "Доход в мес.", 0.9);
	Est_TB_Cell(sTab, "hr", "td5", "В кассе", 0.9);
	Est_TB_Cell(sTab, "hr", "td6", "Всего", 0.9);
	cnt = 0;
	if (CheckAttribute(pchar, "Estates.B"))
	{
		makearef(arB, pchar.Estates.B);
		n = GetAttributesNum(arB);
		for (i = 0; i < n; i++)
		{
			arE = GetAttributeN(arB, i);
			cnt++;
			sRow = "tr" + cnt;
			sC = arE.City;
			sR = arE.Role;
			iCol = FindColony(sC);
			if (iCol >= 0)
			{
				iNat = sti(Colonies[iCol].nation);
				GameInterface.(sTab).(sRow).td1.icon.group = "NATIONS";
				GameInterface.(sTab).(sRow).td1.icon.image = Nations[iNat].Name;
				GameInterface.(sTab).(sRow).td1.icon.width = 26;
				GameInterface.(sTab).(sRow).td1.icon.height = 26;
				GameInterface.(sTab).(sRow).td1.icon.offset = "0, 3";
				GameInterface.(sTab).(sRow).td1.textoffset = "30, 0";
			}
			Est_TB_Cell(sTab, sRow, "td1", Est_CityName(sC), 0.8);
			sM = Est_RoleName(sR);
			if (sR == "factory") sM = sM + " (" + GetGoodsNameAlt(sti(arE.Good)) + ")";
			Est_TB_Cell(sTab, sRow, "td2", sM, 0.75);
			Est_TB_Cell(sTab, sRow, "td3", arE.Bought, 0.7);
			sM = "" + Est_Monthly(sR);
			if (sR == "factory")
			{
				iG = sti(arE.Good);
				if (sti(arE.Keep) == 1) sM = "на склад";
				else sM = "~" + makeint(makefloat(Est_FactQtyDay(iG) * sti(Goods[iG].Cost)) * Est_FactMul(sC, iG) * 0.75 * 30.0);
			}
			Est_TB_Cell(sTab, sRow, "td4", sM, 0.8);
			Est_TB_Cell(sTab, sRow, "td5", "" + sti(arE.Bank), 0.8);
			Est_TB_Cell(sTab, sRow, "td6", "" + sti(arE.Total), 0.8);
			GameInterface.(sTab).(sRow).UserData.Key = GetAttributeName(arE);
		}
	}
	if (CheckAttribute(pchar, "Estates.H"))
	{
		makearef(arB, pchar.Estates.H);
		n = GetAttributesNum(arB);
		for (i = 0; i < n; i++)
		{
			arE = GetAttributeN(arB, i);
			cnt++;
			sRow = "tr" + cnt;
			sC = GetAttributeName(arE);
			Est_TB_Cell(sTab, sRow, "td1", Est_CityName(sC), 0.8);
			Est_TB_Cell(sTab, sRow, "td2", "Дом", 0.75);
			Est_TB_Cell(sTab, sRow, "td3", "", 0.7);
			Est_TB_Cell(sTab, sRow, "td4", "", 0.8);
			Est_TB_Cell(sTab, sRow, "td5", "", 0.8);
			Est_TB_Cell(sTab, sRow, "td6", "", 0.8);
			GameInterface.(sTab).(sRow).UserData.Key = "H";
			GameInterface.(sTab).(sRow).UserData.City = sC;
		}
	}
	if (cnt == 0)
	{
		Est_TB_Cell(sTab, "tr1", "td1", "", 0.8);
		Est_TB_Cell(sTab, "tr1", "td2", "Пока ничего нет", 0.8);
	}
	Table_UpdateWindow(sTab);
	Est_TB_Info(0);
}

void Est_TB_Info(int iSel)
{
	string sTab = "TABLE_ESTATES";
	string sRow = "tr" + iSel;
	string sT = "";
	string sK, sR, sC;
	int iG;
	if (iSel > 0 && CheckAttribute(&GameInterface, sTab + "." + sRow + ".UserData.Key"))
	{
		sK = GameInterface.(sTab).(sRow).UserData.Key;
		if (sK == "H")
		{
			sC = GameInterface.(sTab).(sRow).UserData.City;
			sT = "Мой дом в городе " + Est_CityName(sC) + ".\nДома можно выспаться (сон полностью восстанавливает силы), хранить вещи в сундуках, а в мыслях вслух - подвести итоги и уйти на покой.";
			if (CheckAttribute(pchar, "Estates.H." + sC + ".Quest")) sT = sT + "\nГде он стоит, губернатор показал лишь рукой: надо найти дверь с надписью 'Мой дом'.";
		}
		else
		{
			if (CheckAttribute(pchar, "Estates.B." + sK))
			{
				sR = pchar.Estates.B.(sK).Role;
				sC = pchar.Estates.B.(sK).City;
				sT = Est_RoleName(sR) + ", " + Est_CityName(sC) + "\nКуплено " + pchar.Estates.B.(sK).Bought + " за " + FindRussianMoneyString(sti(pchar.Estates.B.(sK).Price)) + ".\nВ кассе: " + FindRussianMoneyString(sti(pchar.Estates.B.(sK).Bank)) + "\nВсего принесло: " + FindRussianMoneyString(sti(pchar.Estates.B.(sK).Total)) + ".";
				if (sR == "factory")
				{
					iG = sti(pchar.Estates.B.(sK).Good);
					sT = sT + "\nТовар: " + GetGoodsNameAlt(iG) + ", " + Est_FactQtyDay(iG) + " ед. в день; " + Est_FactStage(Est_FactMul(sC, iG)) + ".";
					if (sti(pchar.Estates.B.(sK).Keep) == 1) sT = sT + "\nТовар копится на складе магазина.";
				}
				else
				{
					sT = sT + "\n" + Est_BonusText(sR);
				}
				if (Est_CityHostile(sC)) sT = sT + "\nКолония во вражде с нами: управляющий не присылает доход.";
			}
		}
	}
	else
	{
		sT = "Предприятий: " + Est_Count() + ".\nК получению: " + FindRussianMoneyString(Est_BankTotal()) + ".\nДоход забирают у управляющего, у любого ростовщика или через казначея.";
		if (CheckAttribute(pchar, "Estates.Loan.Sum")) sT = sT + "\nБеспроцентная ссуда: " + FindRussianMoneyString(sti(pchar.Estates.Loan.Sum)) + ".";
		if (CheckAttribute(pchar, "Estates.Ship.Type"))
		{
			sT = sT + "\nКорабль на заказ (" + Est_CityName(pchar.Estates.Ship.City) + "): ";
			if (sti(pchar.Estates.Ship.Stage) == 0) sT = sT + "нужны материалы.";
			else sT = sT + "строится.";
		}
	}
	SetFormatedText("EST_INFO", sT);
}


void Est_TB_Tab()
{
	int iComIndex = GetEventData();
	string sNodName = GetEventData();
	if (sNodName == "TABBTN_EST_PRICES") { Est_TB_Sub(0); return; }
	if (sNodName == "TABBTN_EST_ENT") { Est_TB_Sub(1); return; }
}
