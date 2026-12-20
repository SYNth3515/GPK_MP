// ================================================================================================
// s52: the F2 pages of the officer of a coop player (the client at the location of the host), like the windows of single
// player: the character with his perks (interface\character_all.c), the ship (ship.c), the journal (questbook.c), the
// nations (NationRelation.c), the trade book (tradebook.c). The host writes each page from his save (net\coop\CoopHost.c
// CoopPg_*), the client keeps it in NCCoopPg.p<page> (net\coop\CoopClient.c); a perk is taken on the host by the rules of
// single player (NSC_COOP_ITEMACT 6), then the page 1 comes again. Pages: 1 character, 2 ship, 3 journal, 4 nations,
// 5 the towns of the trade book, 6 the prices of a town
// ================================================================================================
int iCoInTab = 1;
int iCoInWho = -1;		// s55: the character of the team of the host shown on the pages 1 and 2 (-1 his own officer)
int iCoInSub = 1;
string sCoInSel = "";
string sCoInCity = "";
string sCoInTown = "";
int iCoInQTop = 0;
bool bCoInQText = false;

void InitInterface(string iniName)
{
	iCoInTab = iNCCoopInfoTab;
	if (iCoInTab < 1 || iCoInTab > 5) { iCoInTab = 1; }
	GameInterface.title = "titleCharacter";
	if (iCoInTab == 2) { GameInterface.title = "titleShip"; }
	if (iCoInTab == 3) { GameInterface.title = "titleQuestBook"; }
	if (iCoInTab == 4) { GameInterface.title = "titleNationRelation"; }
	if (iCoInTab == 5) { GameInterface.title = "titleTradeBook"; }
	SendMessage(&GameInterface, "ls", MSG_INTERFACE_INIT, iniName);

	SetEventHandler("InterfaceBreak", "CoIn_Cancel", 0);
	SetEventHandler("exitCancel", "CoIn_Cancel", 0);
	SetEventHandler("ievnt_command", "CoIn_Command", 0);
	SetEventHandler("TableSelectChange", "CoIn_TableSelect", 0);
	SetEventHandler("eTabControlPress", "CoIn_TabPress", 0);
	SetEventHandler("NetCoopInfo_Refresh", "CoIn_Refresh", 0);
	SetEventHandler("NetCoopItems_Close", "CoIn_Close", 0);
	SetEventHandler("QuestTopChange", "CoIn_QTopChange", 0);
	SetEventHandler("QuestActivate", "CoIn_QActivate", 0);
	SetEventHandler("BackToTitle", "CoIn_QBack", 0);
	SetEventHandler("QuestDeActivate", "CoIn_QBack", 0);
	SetEventHandler("SetScrollerPos", "CoIn_QScrollSet", 0);
	SetEventHandler("ScrollPosChange", "CoIn_QScrollPos", 0);
	SetEventHandler("ScrollTopChange", "CoIn_QScrollTop", 0);

	XI_RegistryExitKey("IExit_F2");
	iCoInSub = 1;
	iCoInWho = -1;
	sCoInSel = "";
	bCoInQText = false;
	NetClient_CoopInfoShown(true);
	CoIn_Request();
	CoIn_Show();
}

void CoIn_Cancel()
{
	if (bCoInQText) { CoIn_QBack(); return; }
	CoIn_Exit();
}

void CoIn_Close()
{
	CoIn_Exit();
}

void CoIn_Exit()
{
	DelEventHandler("InterfaceBreak", "CoIn_Cancel");
	DelEventHandler("exitCancel", "CoIn_Cancel");
	DelEventHandler("ievnt_command", "CoIn_Command");
	DelEventHandler("TableSelectChange", "CoIn_TableSelect");
	DelEventHandler("eTabControlPress", "CoIn_TabPress");
	DelEventHandler("NetCoopInfo_Refresh", "CoIn_Refresh");
	DelEventHandler("NetCoopItems_Close", "CoIn_Close");
	DelEventHandler("QuestTopChange", "CoIn_QTopChange");
	DelEventHandler("QuestActivate", "CoIn_QActivate");
	DelEventHandler("BackToTitle", "CoIn_QBack");
	DelEventHandler("QuestDeActivate", "CoIn_QBack");
	DelEventHandler("SetScrollerPos", "CoIn_QScrollSet");
	DelEventHandler("ScrollPosChange", "CoIn_QScrollPos");
	DelEventHandler("ScrollTopChange", "CoIn_QScrollTop");
	NetClient_CoopInfoShown(false);
	interfaceResultCommand = RC_INTERFACE_NET_DUMP;
	EndCancelInterface(true);
}

void CoIn_Command()
{
	string comName = GetEventData();
	string nodName = GetEventData();
	bool bPress = false;
	if (comName == "activate") { bPress = true; }
	if (comName == "click") { bPress = true; }
	if (!bPress) { return; }
	if (nodName == "I_CHARACTER" || nodName == "I_CHARACTER_2") { CoIn_GoTab(1); return; }
	if (nodName == "I_SHIP" || nodName == "I_SHIP_2") { CoIn_GoTab(2); return; }
	if (nodName == "I_QUESTBOOK" || nodName == "I_QUESTBOOK_2") { CoIn_GoTab(3); return; }
	if (nodName == "I_NATIONS" || nodName == "I_NATIONS_2") { CoIn_GoTab(4); return; }
	if (nodName == "I_TRADEBOOK" || nodName == "I_TRADEBOOK_2") { CoIn_GoTab(5); return; }
	if (nodName == "I_ITEMS" || nodName == "I_ITEMS_2") { CoIn_GoTab(6); return; }
	if (nodName == "ACTION_BUTTON") { CoIn_Action(); return; }
}

void CoIn_GoTab(int iT)
{
	if (iT == 1 || iT == 2)		// s56: the character, s57: the ship are the windows of single player (net\interfaces\CoopChar.c, CoopShip.c)
	{
		NetClient_CoopF2Last(iT);
		CoIn_Exit();
		PostEvent("NetCoopF2_Go", 150, "l", iT);
		return;
	}
	if (iT == 6)
	{
		NetClient_CoopF2Last(0);
		CoIn_Exit();
		PostEvent("NetCoopF2_Go", 150, "l", 6);
		return;
	}
	if (iT == iCoInTab) { return; }
	iCoInTab = iT;
	iCoInSub = 1;
	sCoInSel = "";
	bCoInQText = false;
	NetClient_CoopF2Last(iT);
	CoIn_Request();
	CoIn_Show();
}

int CoIn_Page()
{
	if (iCoInTab == 1 && iCoInSub == 4) { return 7; }		// s55: the team
	if (iCoInTab == 2 && iCoInSub == 3) { return 7; }		// s55: the squadron
	if (iCoInTab == 5)
	{
		if (iCoInSub == 2) { return 6; }
		return 5;
	}
	return iCoInTab;
}

void CoIn_Request()
{
	int iPg = CoIn_Page();
	string sArg = "";
	if (iPg == 6) { sArg = sCoInCity; }
	if (iPg == 1 || iPg == 2) { if (iCoInWho >= 0) { sArg = "" + iCoInWho; } }		// s55
	NetClient_CoopItemAct(5, sArg, iPg);
}

void CoIn_Refresh()
{
	int iPg = GetEventData();
	if (iPg != CoIn_Page()) { return; }
	CoIn_Show();
}

void CoIn_TabPress()
{
	int iComIndex = GetEventData();
	string sNodName = GetEventData();
	int k = 0;
	if (sNodName == "TABBTN_1") { k = 1; }
	if (sNodName == "TABBTN_2") { k = 2; }
	if (sNodName == "TABBTN_3") { k = 3; }
	if (sNodName == "TABBTN_4") { k = 4; }
	if (k == 0) { return; }
	if (k == iCoInSub) { return; }
	if (iCoInTab == 5)
	{
		if (k == 2)
		{
			if (sCoInCity == "") { return; }
		}
	}
	int iOld = CoIn_Page();
	iCoInSub = k;
	sCoInSel = "";
	bCoInQText = false;
	if (CoIn_Page() != iOld) { CoIn_Request(); }
	CoIn_Show();
}

// "a|b|c": the field n (from 0)
string CoIn_Part(string s, int n)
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

string CoIn_A(aref ar, string sK)
{
	if (CheckAttribute(ar, sK)) { return ar.(sK); }
	return "";
}

string CoIn_A2(aref ar, string sG, string sK)
{
	if (CheckAttribute(ar, sG + "." + sK)) { return ar.(sG).(sK); }
	return "";
}

string CoIn_Diff(string sD)
{
	if (sD == "" || sD == "0") { return ""; }
	if (sti(sD) > 0) { return "(+" + sD + ")"; }
	return "(" + sD + ")";
}

string CoIn_Rel(int iR)
{
	if (iR == RELATION_FRIEND) { return "союз"; }
	if (iR == RELATION_ENEMY) { return "война"; }
	if (iR == RELATION_NEUTRAL) { return "нейтралитет"; }
	return "?";
}

void CoIn_Tab(int k, string s)
{
	string sB = "TABBTN_" + k;
	string sS = "TABSTR_" + k;
	if (s == "")
	{
		SetNodeUsing(sB, false);
		SetNodeUsing(sS, false);
		return;
	}
	SetNodeUsing(sB, true);
	SetNodeUsing(sS, true);
	SetFormatedText(sS, s);
	string sPic = "TabSelected";
	int nC = argb(255,196,196,196);
	if (k == iCoInSub)
	{
		sPic = "TabDeSelected";
		nC = argb(255,255,255,255);
	}
	SetNewGroupPicture(sB, "TABS", sPic);
	SendMessage(&GameInterface, "lslll", MSG_INTERFACE_MSG_TO_NODE, sS, 8, 0, nC);
}

void CoIn_Tabs()
{
	string s1 = "";
	string s2 = "";
	string s3 = "";
	string s4 = "";
	aref arP;
	makearef(arP, NCCoopPg.p1);
	if (iCoInTab == 1)
	{
		s1 = "Навыки";
		s2 = XI_ConvertString("Personal_abilities") + " " + CoIn_A(arP, "fps");
		s3 = XI_ConvertString("Ship_abilities") + " " + CoIn_A(arP, "fpp");
		s4 = "Команда";		// s55
	}
	if (iCoInTab == 2) { s1 = "Корабль"; s2 = "Трюм"; s3 = "Эскадра"; }
	if (iCoInTab == 3) { s1 = "Текущие"; s2 = "Завершённые"; s3 = "Информация"; }
	if (iCoInTab == 4) { s1 = "Нации"; }
	if (iCoInTab == 5)
	{
		s1 = "Города";
		s2 = "Цены";
		if (sCoInTown != "") { s2 = "Цены: " + sCoInTown; }
	}
	CoIn_Tab(1, s1);
	CoIn_Tab(2, s2);
	CoIn_Tab(3, s3);
	CoIn_Tab(4, s4);
}

void CoIn_Show()
{
	CoIn_Tabs();
	bool bQ = false;
	if (iCoInTab == 3) { bQ = true; }
	SetNodeUsing("TABLE_A", false);
	SetNodeUsing("SCROLL_A", false);
	SetNodeUsing("TABLE_B", false);
	SetNodeUsing("SCROLL_B", false);
	SetNodeUsing("INFO_TEXT", false);
	SetNodeUsing("ACTION_BUTTON", false);
	SetNodeUsing("QUEST_TITLE", false);
	SetNodeUsing("QUEST_TEXT", false);
	SetNodeUsing("QUESTSCROLL", false);
	SetNodeUsing("INFO_FRAME", true);
	SetNodeUsing("JOURNAL_FRAME", false);
	if (bQ)
	{
		SetNodeUsing("INFO_FRAME", false);
		SetNodeUsing("JOURNAL_FRAME", true);
	}
	string sP = "p" + CoIn_Page();
	if (!CheckAttribute(&NCCoopPg, sP + ".ok"))
	{
		SetFormatedText("STATUS_TEXT", "Ждём данные от хоста...");
		return;
	}
	if (CoIn_Page() == 6)
	{
		if (CoIn_A2(&NCCoopPg, "p6", "city") != sCoInCity)
		{
			SetFormatedText("STATUS_TEXT", "Ждём данные от хоста...");
			return;
		}
	}
	if (CoIn_Page() == 1 || CoIn_Page() == 2)		// s55: the page of the character asked for
	{
		string sWho = "";
		if (iCoInWho >= 0) { sWho = "" + iCoInWho; }
		if (CoIn_A2(&NCCoopPg, sP, "who") != sWho)
		{
			SetFormatedText("STATUS_TEXT", "Ждём данные от хоста...");
			return;
		}
	}
	SetFormatedText("STATUS_TEXT", "");
	if (CoIn_Page() == 7) { CoIn_Team(); return; }		// s55
	if (iCoInTab == 1)
	{
		if (iCoInSub == 1) { CoIn_Skills(); }
		else { CoIn_Perks(); }
		return;
	}
	if (iCoInTab == 2)
	{
		if (iCoInSub == 1) { CoIn_Ship(); }
		else { CoIn_Cargo(); }
		return;
	}
	if (iCoInTab == 3) { CoIn_Journal(); return; }
	if (iCoInTab == 4) { CoIn_Nations(); return; }
	if (iCoInTab == 5)
	{
		if (iCoInSub == 1) { CoIn_Towns(); }
		else { CoIn_Prices(); }
		return;
	}
}

// ------------------------------------------------------------------------------------------------ the tables
void CoIn_HeadA(string s1, string s2, string s3, string s4, string s5)
{
	Table_Clear("TABLE_A", false, true, false);
	GameInterface.TABLE_A.hr.td1.str = s1;
	GameInterface.TABLE_A.hr.td1.scale = 0.8;
	GameInterface.TABLE_A.hr.td2.str = s2;
	GameInterface.TABLE_A.hr.td2.scale = 0.8;
	GameInterface.TABLE_A.hr.td3.str = s3;
	GameInterface.TABLE_A.hr.td3.scale = 0.8;
	GameInterface.TABLE_A.hr.td4.str = s4;
	GameInterface.TABLE_A.hr.td4.scale = 0.8;
	GameInterface.TABLE_A.hr.td5.str = s5;
	GameInterface.TABLE_A.hr.td5.scale = 0.8;
	GameInterface.TABLE_A.top = 0;
	GameInterface.TABLE_A.select = 0;
}

void CoIn_HeadB(string s1, string s2)
{
	Table_Clear("TABLE_B", false, true, false);
	GameInterface.TABLE_B.hr.td1.str = s1;
	GameInterface.TABLE_B.hr.td1.scale = 0.8;
	GameInterface.TABLE_B.hr.td2.str = s2;
	GameInterface.TABLE_B.hr.td2.scale = 0.8;
	GameInterface.TABLE_B.top = 0;
	GameInterface.TABLE_B.select = 0;
}

int CoIn_RowA(int n, string sId, string sIcoG, string sIcoI, string s1, string s2, string s3, string s4, string s5)
{
	string row = "tr" + n;
	GameInterface.TABLE_A.(row).UserData.id = sId;
	if (sIcoG != "")
	{
		GameInterface.TABLE_A.(row).td1.icon.group = sIcoG;
		GameInterface.TABLE_A.(row).td1.icon.image = sIcoI;
		GameInterface.TABLE_A.(row).td1.icon.width = 28;
		GameInterface.TABLE_A.(row).td1.icon.height = 28;
		GameInterface.TABLE_A.(row).td1.icon.offset = "0, 0";
		GameInterface.TABLE_A.(row).td1.textoffset = "30,0";
	}
	GameInterface.TABLE_A.(row).td1.str = s1;
	GameInterface.TABLE_A.(row).td1.scale = 0.8;
	GameInterface.TABLE_A.(row).td2.str = s2;
	GameInterface.TABLE_A.(row).td2.scale = 0.8;
	GameInterface.TABLE_A.(row).td3.str = s3;
	GameInterface.TABLE_A.(row).td3.scale = 0.8;
	GameInterface.TABLE_A.(row).td4.str = s4;
	GameInterface.TABLE_A.(row).td4.scale = 0.8;
	GameInterface.TABLE_A.(row).td5.str = s5;
	GameInterface.TABLE_A.(row).td5.scale = 0.8;
	return n + 1;
}

int CoIn_RowB(int n, string sId, string sIcoG, string sIcoI, string s1, string s2)
{
	string row = "tr" + n;
	GameInterface.TABLE_B.(row).UserData.id = sId;
	if (sIcoG != "")
	{
		GameInterface.TABLE_B.(row).td1.icon.group = sIcoG;
		GameInterface.TABLE_B.(row).td1.icon.image = sIcoI;
		GameInterface.TABLE_B.(row).td1.icon.width = 26;
		GameInterface.TABLE_B.(row).td1.icon.height = 26;
		GameInterface.TABLE_B.(row).td1.icon.offset = "0, 2";
		GameInterface.TABLE_B.(row).td1.textoffset = "30,0";
	}
	GameInterface.TABLE_B.(row).td1.str = s1;
	GameInterface.TABLE_B.(row).td1.scale = 0.8;
	GameInterface.TABLE_B.(row).td2.str = s2;
	GameInterface.TABLE_B.(row).td2.scale = 0.8;
	return n + 1;
}

void CoIn_ShowA()
{
	Table_UpdateWindow("TABLE_A");
	SetNodeUsing("TABLE_A", true);
	SetNodeUsing("SCROLL_A", true);
	SetCurrentNode("TABLE_A");
}

void CoIn_ShowB()
{
	Table_UpdateWindow("TABLE_B");
	SetNodeUsing("TABLE_B", true);
	SetNodeUsing("SCROLL_B", true);
	SetCurrentNode("TABLE_B");
}

void CoIn_Info(string s)
{
	SetFormatedText("INFO_TEXT", s);
	SetNodeUsing("INFO_TEXT", true);
}

void CoIn_Button(string s, bool bCan)
{
	SetNodeUsing("ACTION_BUTTON", true);
	SendMessage(&GameInterface, "lsls", MSG_INTERFACE_MSG_TO_NODE, "ACTION_BUTTON", 0, "#" + s);
	SetSelectable("ACTION_BUTTON", bCan);
}

void CoIn_TableSelect()
{
	string sControl = GetEventData();
	int iSel = GetEventData();
	string sRow = "tr" + iSel;
	if (!CheckAttribute(&GameInterface, sControl + "." + sRow + ".UserData.id")) { return; }
	string sId = GameInterface.(sControl).(sRow).UserData.id;
	if (sId == "") { return; }
	sCoInSel = sId;
	if (CoIn_Page() == 7) { CoIn_Button("Показать", true); return; }		// s55
	if (iCoInTab == 1)
	{
		if (iCoInSub == 1) { CoIn_SkillInfo(sId); }
		else { CoIn_PerkInfo(sId); }
		return;
	}
	if (iCoInTab == 4) { CoIn_NationInfo(sId); return; }
	if (iCoInTab == 2)		// s55: the actions of the ship page
	{
		SetNodeUsing("ACTION_BUTTON", false);
		if (sId == "am") { CoIn_Button("Сбросить мину", true); }
		if (sId == "ab") { CoIn_Button("Брандер", true); }
		return;
	}
	if (iCoInTab == 5)
	{
		if (iCoInSub == 1)
		{
			sCoInTown = "";
			if (CheckAttribute(&GameInterface, sControl + "." + sRow + ".UserData.town")) { sCoInTown = GameInterface.(sControl).(sRow).UserData.town; }
			CoIn_Button("Цены: " + sCoInTown, true);
		}
		return;
	}
}

void CoIn_Action()
{
	if (sCoInSel == "") { return; }
	if (CoIn_Page() == 7)		// s55: show this one of the team
	{
		iCoInWho = -1;
		if (sCoInSel != "own") { iCoInWho = sti(sCoInSel); }
		iCoInSub = 1;
		sCoInSel = "";
		CoIn_Request();
		CoIn_Show();
		return;
	}
	if (iCoInTab == 2)		// s55
	{
		if (sCoInSel == "am") { NetClient_CoopItemAct(7, "", 0); SetFormatedText("STATUS_TEXT", "Запрос к хосту..."); }
		if (sCoInSel == "ab") { NetClient_CoopItemAct(8, "", 0); }
		return;
	}
	if (iCoInTab == 1)
	{
		if (iCoInSub == 1) { return; }
		NetClient_CoopItemAct(6, sCoInSel, 0);
		SetSelectable("ACTION_BUTTON", false);
		SetFormatedText("STATUS_TEXT", "Запрос к хосту...");
		return;
	}
	if (iCoInTab == 5)
	{
		if (iCoInSub != 1) { return; }
		sCoInCity = sCoInSel;
		iCoInSub = 2;
		sCoInSel = "";
		CoIn_Request();
		CoIn_Show();
		return;
	}
}

// ------------------------------------------------------------------------------------------------ 1: the character
void CoIn_Skills()
{
	aref arP;
	makearef(arP, NCCoopPg.p1);
	ref mc = GetMainCharacter();
	int i, n;
	string s, sN, sPc;
	string sHp = "" + MakeInt(LAi_GetCharacterHP(mc)) + " / " + MakeInt(LAi_GetCharacterMaxHP(mc));
	if (iCoInWho >= 0) { sHp = CoIn_A(arP, "hp"); }		// s55: another one of the team
	CoIn_HeadA(CoIn_A(arP, "name"), XI_ConvertString("Rank") + " " + CoIn_A(arP, "rank"), "", "", "");
	n = 1;
	n = CoIn_RowA(n, "Rank", "ICONS_CHAR", "Rank", XI_ConvertString("Rank"), CoIn_A(arP, "rank"), "", CoIn_A(arP, "rexp"), "");
	n = CoIn_RowA(n, "Life", "ICONS_CHAR", "Life", XI_ConvertString("Life"), sHp, "", "", "");
	n = CoIn_RowA(n, "Health", "ICONS_CHAR", "Health", XI_ConvertString("Health"), CoIn_A(arP, "health"), "", "", "");
	n = CoIn_RowA(n, "Energy", "ICONS_CHAR", "Energy", XI_ConvertString("Energy"), CoIn_A(arP, "en"), "", "", "");
	n = CoIn_RowA(n, "Reputation", "ICONS_CHAR", "Reputation", XI_ConvertString("Reputation"), CoIn_A(arP, "rep"), "", "", "");
	for (i=1; i<=7; i++)
	{
		s = CoIn_A2(arP, "sp", "s" + i);
		if (s == "") { continue; }
		sN = CoIn_Part(s, 0);
		n = CoIn_RowA(n, sN, "", "", XI_ConvertString(sN), CoIn_Part(s, 1), CoIn_Diff(CoIn_Part(s, 2)), "", "");
	}
	for (i=1; i<=14; i++)
	{
		s = CoIn_A2(arP, "sk", "k" + i);
		if (s == "") { continue; }
		sN = CoIn_Part(s, 0);
		sPc = CoIn_Part(s, 3);
		if (sPc == "-1") { sPc = ""; }
		else { sPc = sPc + "%"; }
		n = CoIn_RowA(n, sN, "ICONS_SPEC", sN + " skill icon", XI_ConvertString(sN), CoIn_Part(s, 1), CoIn_Diff(CoIn_Part(s, 2)), sPc, "");
	}
	CoIn_ShowA();
	CoIn_Info("Персонаж вашего офицера в сохранении хоста. Опыт навыков - сколько процентов до следующего значения.");
}

void CoIn_SkillInfo(string sId)
{
	CoIn_Info(XI_ConvertString(sId) + ": " + GetRPGText(sId));
}

void CoIn_Perks()
{
	string sType = "self";
	if (iCoInSub == 3) { sType = "ship"; }
	CoIn_HeadA(XI_ConvertString("Abilities"), "", "", "", "");
	aref arR;
	makearef(arR, ChrPerksList.list);
	int iN = GetAttributesNum(arR);
	int i;
	int n = 1;
	int iSelRow = 0;
	string sPk, sBT, sG, row;
	bool bHas;
	for (i=0; i<iN; i++)
	{
		sPk = GetAttributeName(GetAttributeN(arR, i));
		if (CheckAttribute(arR, sPk + ".PlayerOnly")) { continue; }
		if (CheckAttribute(arR, sPk + ".Hiden")) { continue; }
		sBT = "self";
		if (CheckAttribute(arR, sPk + ".BaseType")) { sBT = arR.(sPk).BaseType; }
		if (sBT != sType) { continue; }
		bHas = CheckAttribute(&NCCoopPg, "p1.pk." + sPk);
		sG = "PERK_DISABLE";
		if (bHas) { sG = "PERK_ENABLE"; }
		row = "tr" + n;
		n = CoIn_RowA(n, sPk, sG, sPk, GetConvertStr(sPk, "AbilityDescribe.txt"), "", "", "", "");
		if (bHas) { GameInterface.TABLE_A.(row).td1.color = argb(255,255,255,255); }
		else { GameInterface.TABLE_A.(row).td1.color = argb(255,196,196,196); }
		if (sPk == sCoInSel) { iSelRow = n - 1; }
	}
	GameInterface.TABLE_A.select = iSelRow;
	CoIn_ShowA();
	if (iSelRow > 0) { CoIn_PerkInfo(sCoInSel); }
	else
	{
		CoIn_Info("Выберите умение. Свободных очков: личных " + CoIn_A2(&NCCoopPg, "p1", "fps") + ", корабельных " + CoIn_A2(&NCCoopPg, "p1", "fpp") + ". Умение берёт хост у вашего офицера по правилам одиночной игры.");
		CoIn_Button("Взять умение", false);
	}
}

void CoIn_PerkInfo(string sPk)
{
	if (!CheckAttribute(&ChrPerksList, "list." + sPk)) { return; }
	string sD = GetConvertStr(sPk, "AbilityDescribe.txt") + ". " + GetConvertStr("perk" + sPk, "AbilityDescribe.txt");
	bool bOk = true;
	bool bHas = CheckAttribute(&NCCoopPg, "p1.pk." + sPk);
	string sBT = "self";
	if (CheckAttribute(&ChrPerksList, "list." + sPk + ".BaseType")) { sBT = ChrPerksList.list.(sPk).BaseType; }
	string sFP = CoIn_A2(&NCCoopPg, "p1", "fps");
	if (sBT == "ship") { sFP = CoIn_A2(&NCCoopPg, "p1", "fpp"); }
	if (sFP == "") { sFP = "0"; }
	if (sti(sFP) <= 0) { bOk = false; }
	aref arC;
	int i, iN;
	string sC;
	if (CheckAttribute(&ChrPerksList, "list." + sPk + ".condition"))
	{
		makearef(arC, ChrPerksList.list.(sPk).condition);
		iN = GetAttributesNum(arC);
		sD = sD + " Нужно:";
		for (i=0; i<iN; i++)
		{
			sC = GetAttributeName(GetAttributeN(arC, i));
			if (CheckAttribute(&NCCoopPg, "p1.pk." + sC)) { sD = sD + " " + GetConvertStr(sC, "AbilityDescribe.txt") + " (есть);"; }
			else
			{
				sD = sD + " " + GetConvertStr(sC, "AbilityDescribe.txt") + " (нет);";
				bOk = false;
			}
		}
	}
	if (bHas)
	{
		bOk = false;
		sD = sD + " Умение уже есть.";
	}
	sD = sD + " Свободных очков: " + sFP + ".";
	if (iCoInWho >= 0) { bOk = false; sD = sD + " Умения берутся только своему офицеру."; }		// s55
	CoIn_Info(sD);
	CoIn_Button("Взять умение", bOk);
}

// ------------------------------------------------------------------------------------------------ 2: the ship
void CoIn_Ship()
{
	aref arP;
	makearef(arP, NCCoopPg.p2);
	CoIn_HeadB("Параметр", "Значение");
	if (CheckAttribute(arP, "none"))
	{
		CoIn_ShowB();
		CoIn_Info("У вашего офицера и у хоста нет корабля.");
		return;
	}
	int i, n;
	string s;
	n = 1;
	for (i=1; i<=30; i++)
	{
		s = CoIn_A2(arP, "r", "r" + i);
		if (s == "") { continue; }
		n = CoIn_RowB(n, "r" + i, "", "", CoIn_Part(s, 0), CoIn_Part(s, 1));
	}
	string sAct = "";
	if (CheckAttribute(arP, "am")) { n = CoIn_RowB(n, "am", "", "", "> Сбросить мину", "порох " + arP.am + " (мина " + MINE_POWDER + ")"); sAct = " Строки со знаком > - действия: выберите строку и нажмите кнопку."; }
	if (CheckAttribute(arP, "ab")) { n = CoIn_RowB(n, "ab", "", "", "> Брандер", "дважды за 30 с"); sAct = " Строки со знаком > - действия: выберите строку и нажмите кнопку."; }
	CoIn_ShowB();
	CoIn_Info("Свой корабль офицера, если он капитан компаньона, иначе корабль хоста." + sAct);
}

void CoIn_Cargo()
{
	aref arP, arG;
	makearef(arP, NCCoopPg.p2);
	CoIn_HeadA(XI_ConvertString("Good name"), "Кол-во", "Вес", "", "");
	int i, n, iN;
	string s, sN;
	n = 1;
	if (CheckAttribute(arP, "g"))
	{
		makearef(arG, arP.g);
		iN = GetAttributesNum(arG);
		for (i=0; i<iN; i++)
		{
			s = GetAttributeValue(GetAttributeN(arG, i));
			sN = CoIn_Part(s, 0);
			n = CoIn_RowA(n, sN, "GOODS", sN, XI_ConvertString(sN), CoIn_Part(s, 1), CoIn_Part(s, 2), "", "");
		}
	}
	CoIn_ShowA();
	CoIn_Info("Трюм: " + CoIn_Part(CoIn_A2(arP, "r", "r10"), 1));
}

// ------------------------------------------------------------------------------------------------ 3: the journal of the host
void CoIn_Journal()
{
	NetClient_CoopQuestUse();
	aref arQ, arT, arI, arNew;
	makearef(arQ, NCCoopPg.p3.q);
	DeleteAttribute(&NCCoopPg, "qtmp");
	NCCoopPg.qtmp = "";
	makearef(arT, NCCoopPg.qtmp);
	int iN = GetAttributesNum(arQ);
	int i;
	string sQ;
	bool bInfo, bDone, bOk;
	for (i=0; i<iN; i++)
	{
		arI = GetAttributeN(arQ, i);
		sQ = GetAttributeName(arI);
		bInfo = CheckAttribute(arI, "InfoType");
		bDone = false;
		if (CheckAttribute(arI, "Complete")) { if (sti(arI.Complete)) { bDone = true; } }
		bOk = false;
		if (iCoInSub == 1) { if (!bInfo) { if (!bDone) { bOk = true; } } }
		if (iCoInSub == 2) { if (!bInfo) { if (bDone) { bOk = true; } } }
		if (iCoInSub == 3) { if (bInfo) { bOk = true; } }
		if (!bOk) { continue; }
		arT.(sQ) = "";
		makearef(arNew, arT.(sQ));
		CopyAttributes(arNew, arI);
	}
	iCoInQTop = 0;
	bCoInQText = false;
	XI_SetQuestTitles("QUEST_TITLE", arT, 0);
	SetNodeUsing("QUEST_TITLE", true);
	SetNodeUsing("QUEST_TEXT", false);
	SetNodeUsing("QUESTSCROLL", true);
	SetCurrentNode("QUEST_TITLE");
	SetFormatedText("STATUS_TEXT", "Журнал хоста, " + CoIn_A2(&NCCoopPg, "p3", "d"));
}

void CoIn_QActivate()
{
	int aq = iCoInQTop + GetEventData();
	aref arT;
	makearef(arT, NCCoopPg.qtmp);
	if (aq < 0 || aq >= GetAttributesNum(arT)) { return; }
	bCoInQText = true;
	SetNodeUsing("QUEST_TITLE", false);
	SetNodeUsing("QUEST_TEXT", true);
	SendMessage(&GameInterface, "lsal", MSG_INTERFACE_INIT_QTEXT_SHOW, "QUEST_TEXT", arT, aq);
	SetCurrentNode("QUEST_TEXT");
}

void CoIn_QBack()
{
	if (iCoInTab != 3) { return; }
	aref arT;
	makearef(arT, NCCoopPg.qtmp);
	bCoInQText = false;
	XI_SetQuestTitles("QUEST_TITLE", arT, iCoInQTop);
	SetNodeUsing("QUEST_TITLE", true);
	SetNodeUsing("QUEST_TEXT", false);
	SetCurrentNode("QUEST_TITLE");
}

void CoIn_QScroller(float pos)
{
	SendMessage(&GameInterface, "lsf", MSG_INTERFACE_SET_SCROLLER, "QUESTSCROLL", pos);
}

void CoIn_QTopChange()
{
	int iCh = GetEventData();
	if (iCoInTab != 3) { return; }
	if (!GetSelectable("QUEST_TITLE")) { return; }
	aref arT;
	makearef(arT, NCCoopPg.qtmp);
	int maxVal = GetAttributesNum(arT);
	int newTop = iCoInQTop + iCh;
	if (newTop >= maxVal) { newTop = maxVal - 1; }
	if (newTop < 0) { newTop = 0; }
	if (newTop == iCoInQTop) { return; }
	iCoInQTop = newTop;
	XI_SetQuestTitles("QUEST_TITLE", arT, iCoInQTop);
	if (maxVal > 0) { CoIn_QScroller(MakeFloat(newTop) / MakeFloat(maxVal)); }
}

void CoIn_QScrollSet()
{
	string nodName = GetEventData();
	float pos = GetEventData();
	if (iCoInTab != 3) { return; }
	CoIn_QScroller(pos);
}

void CoIn_QScrollPos()
{
	float newPos = GetEventData();
	string scrollName = GetEventData();
	if (iCoInTab != 3) { return; }
	if (scrollName != "QUESTSCROLL") { return; }
	aref arT;
	int maxVal, newTop;
	makearef(arT, NCCoopPg.qtmp);
	if (GetSelectable("QUEST_TITLE"))
	{
		maxVal = GetAttributesNum(arT);
		newTop = makeint(newPos * maxVal);
		if (newTop != iCoInQTop)
		{
			iCoInQTop = newTop;
			XI_SetQuestTitles("QUEST_TITLE", arT, iCoInQTop);
		}
		return;
	}
	SendMessage(&GameInterface, "lslf", MSG_INTERFACE_MSG_TO_NODE, "QUEST_TEXT", 1, newPos);
}

void CoIn_QScrollTop()
{
	int changeNum = GetEventData();
	if (iCoInTab != 3) { return; }
	if (changeNum == 0) { return; }
	string controlNode = "";
	if (GetSelectable("QUEST_TITLE")) { controlNode = "QUEST_TITLE"; }
	if (GetSelectable("QUEST_TEXT")) { controlNode = "QUEST_TEXT"; }
	if (controlNode == "") { return; }
	if (changeNum > 0) { SendMessage(&GameInterface, "lslll", MSG_INTERFACE_MSG_TO_NODE, controlNode, -1, 0, ACTION_DOWNSTEP); }
	else { SendMessage(&GameInterface, "lslll", MSG_INTERFACE_MSG_TO_NODE, controlNode, -1, 0, ACTION_UPSTEP); }
}

// ------------------------------------------------------------------------------------------------ 4: the nations
void CoIn_Nations()
{
	aref arP;
	makearef(arP, NCCoopPg.p4);
	CoIn_HeadB(XI_ConvertString("Nation"), "Отношение к хосту, охотники");
	int i, n, iR;
	string s, sN, sH;
	n = 1;
	for (i=0; i<MAX_NATIONS; i++)
	{
		s = CoIn_A2(arP, "n", "n" + i);
		if (s == "") { continue; }
		sN = CoIn_Part(s, 0);
		iR = sti(CoIn_Part(s, 1));
		sH = CoIn_A2(arP, "h", "h" + i);
		if (sH != "") { sH = ", " + sH; }
		n = CoIn_RowB(n, "" + i, "NATIONS", sN, XI_ConvertString(sN), CoIn_Rel(iR) + sH);
	}
	CoIn_ShowB();
	CoIn_Info("Отношения наций к хосту и ваших охотников за головами - как в окне наций хоста. Выберите нацию, чтобы увидеть её отношения с другими.");
}

void CoIn_NationInfo(string sId)
{
	aref arP;
	makearef(arP, NCCoopPg.p4);
	int i = sti(sId);
	int j;
	string s = "";
	string sR, sJ;
	string sI = CoIn_Part(CoIn_A2(arP, "n", "n" + i), 0);
	s = XI_ConvertString(sI) + ":";
	for (j=0; j<MAX_NATIONS; j++)
	{
		if (j == i) { continue; }
		sR = CoIn_A2(arP, "m", "m" + i + "_" + j);
		if (sR == "") { continue; }
		sJ = CoIn_Part(CoIn_A2(arP, "n", "n" + j), 0);
		s = s + " " + XI_ConvertString(sJ) + " - " + CoIn_Rel(sti(sR)) + ";";
	}
	CoIn_Info(s);
}

// ------------------------------------------------------------------------------------------------ 5: the trade book of the host
void CoIn_Towns()
{
	aref arP, arC;
	makearef(arP, NCCoopPg.p5);
	CoIn_HeadB("Город", "Остров, актуальность");
	int i, n, iN;
	string s, sId, row;
	n = 1;
	if (CheckAttribute(arP, "c"))
	{
		makearef(arC, arP.c);
		iN = GetAttributesNum(arC);
		for (i=0; i<iN; i++)
		{
			s = GetAttributeValue(GetAttributeN(arC, i));
			sId = CoIn_Part(s, 0);
			row = "tr" + n;
			n = CoIn_RowB(n, sId, "NATIONS", CoIn_Part(s, 1), CoIn_Part(s, 2), CoIn_Part(s, 3) + ", " + CoIn_Part(s, 4));
			GameInterface.TABLE_B.(row).UserData.town = CoIn_Part(s, 2);
		}
	}
	CoIn_ShowB();
	CoIn_Info("Журнал торговли хоста: цены магазинов, которые он видел. Выберите город и нажмите кнопку.");
	CoIn_Button("Цены", false);
}

void CoIn_Prices()
{
	aref arP, arG;
	makearef(arP, NCCoopPg.p6);
	CoIn_HeadA(XI_ConvertString("Good name"), "Тип", XI_ConvertString("Price sell"), XI_ConvertString("Price buy"), XI_ConvertString("In the store"));
	int i, n, iN;
	string s, sN, row;
	n = 1;
	if (CheckAttribute(arP, "g"))
	{
		makearef(arG, arP.g);
		iN = GetAttributesNum(arG);
		for (i=0; i<iN; i++)
		{
			s = GetAttributeValue(GetAttributeN(arG, i));
			sN = CoIn_Part(s, 0);
			row = "tr" + n;
			n = CoIn_RowA(n, sN, "GOODS", sN, XI_ConvertString(sN), "", CoIn_Part(s, 2), CoIn_Part(s, 3), CoIn_Part(s, 4));
			GameInterface.TABLE_A.(row).td2.icon.group = "TRADE_TYPE";
			GameInterface.TABLE_A.(row).td2.icon.image = "ico_" + CoIn_Part(s, 1);
			GameInterface.TABLE_A.(row).td2.icon.offset = "0, 1";
			GameInterface.TABLE_A.(row).td2.icon.width = 16;
			GameInterface.TABLE_A.(row).td2.icon.height = 28;
		}
	}
	CoIn_ShowA();
	CoIn_Info(sCoInTown + ". Цвета значков: красный - контрабанда, синий - импорт, зеленый - экспорт.");
}

// ------------------------------------------------------------------------------------------------ s55: the team of the host
// page 7: "id|name|post|ship|rank" (net\coop\CoopHost.c CoopPg_Team); the character tab shows all of them, the ship tab the
// captains with a ship. "Показать" puts the pages 1 and 2 on that one
void CoIn_Team()
{
	aref arP, arT;
	makearef(arP, NCCoopPg.p7);
	CoIn_HeadA("Имя", "Должность", "Корабль", XI_ConvertString("Rank"), "");
	int i, n, iN, iSel;
	string s, sId, sMine;
	n = 1;
	iSel = 0;
	sMine = "own";
	if (iCoInWho >= 0) { sMine = "" + iCoInWho; }
	if (CheckAttribute(arP, "t"))
	{
		makearef(arT, arP.t);
		iN = GetAttributesNum(arT);
		for (i=0; i<iN; i++)
		{
			s = GetAttributeValue(GetAttributeN(arT, i));
			sId = CoIn_Part(s, 0);
			if (sId == "") { continue; }
			if (iCoInTab == 2) { if (CoIn_Part(s, 3) == "") { continue; } }
			n = CoIn_RowA(n, sId, "", "", CoIn_Part(s, 1), CoIn_Part(s, 2), CoIn_Part(s, 3), CoIn_Part(s, 4), "");
			if (sId == sMine) { iSel = n - 1; }
		}
	}
	GameInterface.TABLE_A.select = iSel;
	CoIn_ShowA();
	if (iCoInTab == 2) { CoIn_Info("Корабли эскадры хоста. Выберите корабль и нажмите 'Показать': вкладки 'Корабль' и 'Трюм' покажут его."); }
	else { CoIn_Info("Команда хоста: капитан эскадры, компаньоны, офицеры и кооп-офицеры. Выберите и нажмите 'Показать': вкладки навыков и умений покажут его."); }
	if (iSel > 0)
	{
		sCoInSel = sMine;
		CoIn_Button("Показать", true);
	}
}
