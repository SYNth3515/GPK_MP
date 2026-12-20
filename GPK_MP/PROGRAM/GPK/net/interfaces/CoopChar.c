// ================================================================================================
// s56: the F2 window of the character of single player (interface\character_all.c on RESOURCE\INI\INTERFACES\LSCchar_all.ini)
// on the client of a coop player: the team of the host as the host sees it (the host, the posts, the boarders, the companions,
// the passengers), the officer of this player chosen at the start. The host writes the page 1 (net\coop\CoopHost.c CoopPg_Char,
// CoopPg_CharSp, CoopPg_Scroll), the client keeps it in NCCoopPg.p1 (net\coop\CoopClient.c). Nothing here touches the
// characters of the client: a perk is taken on the host (NSC_COOP_ITEMACT 6), for the own officer only
// ================================================================================================
int iCoChCur = -1;			// the picture of the list shown now
string sCoChWho = "";		// the character asked from the host ("" the own officer)
bool bCoChScroll = false;	// the list has the team of the host
string sCoChTable = "";
string sCoChRow = "";
int iCoChSel = 0;
int iCoChTab = 1;
bool bCoChData = false;		// the tables show a character

void InitInterface(string iniName)
{
	GameInterface.title = "titleCharacter";
	sCoChWho = "";
	iCoChCur = -1;
	iCoChTab = 1;
	sCoChTable = "";
	sCoChRow = "";
	bCoChData = false;
	bCoChScroll = false;
	DeleteAttribute(&NCCoopPg, "p1");		// s58: the old page: the list kept its old levels (it is not filled again)
	CoCh_FillScroll();
	// the window of the officers of single player (hidden) needs its list as interface\character_all.c FillPassengerScroll makes it
	DeleteAttribute(&GameInterface, "PASSENGERSLIST");
	GameInterface.PASSENGERSLIST.current = 0;
	GameInterface.PASSENGERSLIST.NotUsed = 6;
	GameInterface.PASSENGERSLIST.ListSize = 2;
	GameInterface.PASSENGERSLIST.ImagesGroup.t0 = "EMPTYFACE";
	GameInterface.PASSENGERSLIST.BadTex1 = 0;
	GameInterface.PASSENGERSLIST.BadPic1 = "emptyface";
	GameInterface.StatusLine.LOYALITY.Max = 1;
	GameInterface.StatusLine.LOYALITY.Min = 0;
	GameInterface.StatusLine.LOYALITY.Value = 0;
	GameInterface.StatusLine.BAR_HEALTH.Max = 1;
	GameInterface.StatusLine.BAR_HEALTH.Min = 0;
	GameInterface.StatusLine.BAR_HEALTH.Value = 0;
	GameInterface.StatusLine.BAR_REPUTATION.Max = 1;
	GameInterface.StatusLine.BAR_REPUTATION.Min = 0;
	GameInterface.StatusLine.BAR_REPUTATION.Value = 0;

	SendMessage(&GameInterface, "ls", MSG_INTERFACE_INIT, iniName);

	SetEventHandler("InterfaceBreak", "CoCh_Cancel", 0);
	SetEventHandler("exitCancel", "CoCh_Cancel", 0);
	SetEventHandler("ievnt_command", "CoCh_Command", 0);
	SetEventHandler("frame", "CoCh_Frame", 1);
	SetEventHandler("ShowInfoWindow", "CoCh_InfoShow", 0);
	SetEventHandler("MouseRClickUp", "CoCh_InfoHide", 0);
	SetEventHandler("TableSelectChange", "CoCh_TableSel", 0);
	SetEventHandler("eTabControlPress", "CoCh_TabPress", 0);
	SetEventHandler("ChoosePerk", "CoCh_PerkChoose", 0);
	SetEventHandler("ExitPerkMenu", "CoCh_PerkExit", 0);
	SetEventHandler("AcceptPerk", "CoCh_PerkAccept", 0);
	SetEventHandler("NetCoopInfo_Refresh", "CoCh_Refresh", 0);
	SetEventHandler("NetCoopItems_Close", "CoCh_Close", 0);

	XI_RegistryExitKey("IExit_F2");

	EI_CreateFrame("CHARACTER_BIG_PICTURE_BORDER", XI_WX + 369,78, XI_WX + 579,315);
	EI_CreateHLine("CHARACTER_BIG_PICTURE_BORDER", XI_WX + 373,104, XI_WX + 575,1, 4);

	SetNodeUsing("B_SKILLUP", false);
	SetNodeUsing("B_SKILLDOWN", false);
	SetNodeUsing("CHARACTER_NATION_PICTURE", false);
	SetFormatedText("LOYALITY_STR", XI_ConvertString("Loyality"));
	SetFormatedText("HERO_NAME", "Запрос к хосту...");
	SetCurrentNode("CHARACTERS_SCROLL");
	SetNodeUsing("CHARACTERS_SCROLL", true);
	NetClient_CoopInfoShown(true);
	CoCh_Request();
	CoCh_Show();
}

void CoCh_Cancel()
{
	CoCh_Exit();
}

void CoCh_Close()
{
	CoCh_Exit();
}

void CoCh_Exit()
{
	DelEventHandler("InterfaceBreak", "CoCh_Cancel");
	DelEventHandler("exitCancel", "CoCh_Cancel");
	DelEventHandler("ievnt_command", "CoCh_Command");
	DelEventHandler("frame", "CoCh_Frame");
	DelEventHandler("ShowInfoWindow", "CoCh_InfoShow");
	DelEventHandler("MouseRClickUp", "CoCh_InfoHide");
	DelEventHandler("TableSelectChange", "CoCh_TableSel");
	DelEventHandler("eTabControlPress", "CoCh_TabPress");
	DelEventHandler("ChoosePerk", "CoCh_PerkChoose");
	DelEventHandler("ExitPerkMenu", "CoCh_PerkExit");
	DelEventHandler("AcceptPerk", "CoCh_PerkAccept");
	DelEventHandler("NetCoopInfo_Refresh", "CoCh_Refresh");
	DelEventHandler("NetCoopItems_Close", "CoCh_Close");
	CloseTooltip();
	NetClient_CoopInfoShown(false);
	interfaceResultCommand = RC_INTERFACE_NET_DUMP;
	EndCancelInterface(true);
}

// the top buttons: the other F2 windows of the coop (net\coop\CoopClient.c NetClient_CoopF2Go)
void CoCh_GoTab(int iT)
{
	if (iT == 6) { NetClient_CoopF2Last(0); }
	else { NetClient_CoopF2Last(iT); }
	CoCh_Exit();
	PostEvent("NetCoopF2_Go", 150, "l", iT);
}

void CoCh_Command()
{
	string comName = GetEventData();
	string nodName = GetEventData();
	if (comName != "click" && comName != "activate") { return; }
	if (nodName == "I_SHIP" || nodName == "I_SHIP_2") { CoCh_GoTab(2); return; }
	if (nodName == "I_QUESTBOOK" || nodName == "I_QUESTBOOK_2") { CoCh_GoTab(3); return; }
	if (nodName == "I_NATIONS" || nodName == "I_NATIONS_2") { CoCh_GoTab(4); return; }
	if (nodName == "I_TRADEBOOK" || nodName == "I_TRADEBOOK_2") { CoCh_GoTab(5); return; }
	if (nodName == "I_ITEMS" || nodName == "I_ITEMS_2") { CoCh_GoTab(6); return; }
}

// ------------------------------------------------------------------------------------------------ the page of the host
string CoCh_P(string sK)
{
	string sA = "p1." + sK;
	if (CheckAttribute(&NCCoopPg, sA)) { return NCCoopPg.(sA); }
	return "";
}

int CoCh_PI(string sK)
{
	string s = CoCh_P(sK);
	if (s == "") { return 0; }
	return sti(s);
}

// "a|b|c": the field n (from 0)
string CoCh_Part(string s, int n)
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

void CoCh_Request()
{
	NetClient_CoopItemAct(5, sCoChWho, 1);
}

void CoCh_Refresh()
{
	int iPg = GetEventData();
	if (iPg != 1) { return; }
	if (!bCoChScroll)
	{
		CoCh_FillScroll();
		if (bCoChScroll) { SendMessage(&GameInterface, "lsl", MSG_INTERFACE_SCROLL_CHANGE, "CHARACTERS_SCROLL", -1); }
	}
	CoCh_Show();
}

// ------------------------------------------------------------------------------------------------ the list of the team
// as interface\character_all.h FillCharactersScroll (the rows of the host: "id|face|role|name|lastname|rank|line4")
void CoCh_FillScroll()
{
	DeleteAttribute(&GameInterface, "CHARACTERS_SCROLL");
	GameInterface.CHARACTERS_SCROLL.current = 0;
	GameInterface.CHARACTERS_SCROLL.NotUsed = 0;
	GameInterface.CHARACTERS_SCROLL.ImagesGroup.t0 = "EMPTYFACE";
	GameInterface.CHARACTERS_SCROLL.BadTex1 = 0;
	GameInterface.CHARACTERS_SCROLL.BadPic1 = "emptyface";
	int n = 0;
	int k;
	string sA, sRow, sId, sFace, s4;
	while (n < 60)
	{
		if (CoCh_P("sc.c" + (n + 1)) == "") { break; }
		n++;
	}
	if (n <= 0)
	{
		GameInterface.CHARACTERS_SCROLL.pic1.coop = "0";
		GameInterface.CHARACTERS_SCROLL.pic1.img1 = "emptyface";
		GameInterface.CHARACTERS_SCROLL.pic1.tex1 = 0;
		GameInterface.CHARACTERS_SCROLL.ListSize = 1;
		bCoChScroll = false;
		return;
	}
	for (k=0; k<n; k++)
	{
		sRow = CoCh_P("sc.c" + (k + 1));
		AddFaceGroup("CHARACTERS_SCROLL.ImagesGroup", "FACE128_" + CoCh_Part(sRow, 1));
	}
	int iOwn = 0;
	for (k=0; k<n; k++)
	{
		sRow = CoCh_P("sc.c" + (k + 1));
		sA = "pic" + (k + 1);
		sId = CoCh_Part(sRow, 0);
		sFace = CoCh_Part(sRow, 1);
		s4 = CoCh_Part(sRow, 6);
		if (s4 == "!na") { s4 = XI_ConvertString("not assigned"); }
		if (sId == "own") { iOwn = k; }
		GameInterface.CHARACTERS_SCROLL.(sA).coop = sId;
		GameInterface.CHARACTERS_SCROLL.(sA).character = "0";
		GameInterface.CHARACTERS_SCROLL.(sA).img1 = "face";
		GameInterface.CHARACTERS_SCROLL.(sA).tex1 = FindFaceGroupNum("CHARACTERS_SCROLL.ImagesGroup", "FACE128_" + sFace);
		GameInterface.CHARACTERS_SCROLL.(sA).str1 = "#" + XI_ConvertString(CoCh_Part(sRow, 2));
		GameInterface.CHARACTERS_SCROLL.(sA).str2 = "#" + CoCh_Part(sRow, 3);
		GameInterface.CHARACTERS_SCROLL.(sA).str3 = "#" + CoCh_Part(sRow, 4);
		GameInterface.CHARACTERS_SCROLL.(sA).str4 = "#" + s4;
		GameInterface.CHARACTERS_SCROLL.(sA).str5 = "#" + CoCh_Part(sRow, 5);
	}
	GameInterface.CHARACTERS_SCROLL.ListSize = n;
	GameInterface.CHARACTERS_SCROLL.current = iOwn;
	iCoChCur = iOwn;
	bCoChScroll = true;
}

void CoCh_Frame()
{
	if (!bCoChScroll) { return; }
	if (GetCurrentNode() != "CHARACTERS_SCROLL") { return; }
	int iC = sti(GameInterface.CHARACTERS_SCROLL.current);
	if (iC == iCoChCur) { return; }
	iCoChCur = iC;
	string sA = "pic" + (iC + 1);
	if (!CheckAttribute(&GameInterface, "CHARACTERS_SCROLL." + sA + ".coop")) { return; }
	string sId = GameInterface.CHARACTERS_SCROLL.(sA).coop;
	if (sId == "0") { CoCh_Empty(); return; }
	if (sId == "own") { sId = ""; }
	sCoChWho = sId;
	CoCh_Request();
	CoCh_Show();
}

// ------------------------------------------------------------------------------------------------ the character
void CoCh_Show()
{
	if (!CheckAttribute(&NCCoopPg, "p1.ok")) { CoCh_Wait(); return; }
	if (CoCh_P("who") != sCoChWho) { CoCh_Wait(); return; }
	if (CoCh_P("fid") == "") { CoCh_Wait(); return; }
	CoCh_Fill();
}

void CoCh_Wait()
{
	SetFormatedText("HERO_NAME", "Запрос к хосту...");
}

void CoCh_ClearTables()
{
	Table_Clear("TABLE_SPECIAL", false, true, false);
	Table_Clear("TABLE_SKILL_1", false, true, false);
	Table_Clear("TABLE_SKILL_2", false, true, false);
	Table_Clear("TABLE_PERKS", false, true, false);
	Table_Clear("TABLE_OTHER", false, true, false);
	Table_UpdateWindow("TABLE_SPECIAL");
	Table_UpdateWindow("TABLE_SKILL_1");
	Table_UpdateWindow("TABLE_SKILL_2");
	Table_UpdateWindow("TABLE_PERKS");
	Table_UpdateWindow("TABLE_OTHER");
}

// a post nobody has
void CoCh_Empty()
{
	bCoChData = false;
	SetFormatedText("HERO_NAME", XI_ConvertString("not assigned"));
	SetNodeUsing("CHARACTER_NATION_PICTURE", false);
	SetFormatedText("FREE_SKILL", "");
	SetFormatedText("FREE_SPECIAL", "");
	CoCh_ClearTables();
}

void CoCh_DiffCell(string sT, string sRow, string sTd, int iD)
{
	if (iD == 0)
	{
		GameInterface.(sT).(sRow).(sTd).str = "";
		DeleteAttribute(&GameInterface, sT + "." + sRow + "." + sTd + ".color");
		return;
	}
	if (iD > 0)
	{
		GameInterface.(sT).(sRow).(sTd).str = "(+" + iD + ")";
		GameInterface.(sT).(sRow).(sTd).color = argb(255,196,255,196);
		return;
	}
	GameInterface.(sT).(sRow).(sTd).str = "(" + iD + ")";
	GameInterface.(sT).(sRow).(sTd).color = argb(255,255,196,196);
}

void CoCh_SkillTable(string sT, string sStr, int iFrom, string sOff)
{
	int i, v, p;
	string row, sR, skillName;
	GameInterface.(sT).select = 0;
	GameInterface.(sT).hr.td1.str = "";
	SetFormatedText(sStr, "");
	for (i=1; i<=7; i++)
	{
		row = "tr" + i;
		sR = CoCh_P("sk.k" + (iFrom + i));
		skillName = CoCh_Part(sR, 0);
		v = sti(CoCh_Part(sR, 1));
		p = sti(CoCh_Part(sR, 3));
		GameInterface.(sT).(row).UserData.ID = skillName;
		GameInterface.(sT).(row).UserData.K = iFrom + i;
		GameInterface.(sT).(row).td1.icon.group = "ICONS_SPEC";
		GameInterface.(sT).(row).td1.icon.image = skillName + " skill icon";
		GameInterface.(sT).(row).td1.icon.width = 30;
		GameInterface.(sT).(row).td1.icon.height = 30;
		GameInterface.(sT).(row).td1.icon.offset = sOff;
		GameInterface.(sT).(row).td2.align = "left";
		GameInterface.(sT).(row).td2.scale = 0.75;
		GameInterface.(sT).(row).td2.textoffset = "3,0";
		GameInterface.(sT).(row).td5.fontidx = 0;
		GameInterface.(sT).(row).td5.scale = 0.65;
		GameInterface.(sT).(row).td5.align = "left";
		GameInterface.(sT).(row).td3.scale = 0.75;
		GameInterface.(sT).(row).td4.scale = 0.85;
		GameInterface.(sT).(row).td2.str = XI_ConvertString(skillName);
		GameInterface.(sT).(row).td5.str = v;
		if (p >= 0 && CoCh_Part(sR, 3) != "") { GameInterface.(sT).(row).td3.str = p + "%"; }
		else { GameInterface.(sT).(row).td3.str = ""; }
		CoCh_DiffCell(sT, row, "td4", sti(CoCh_Part(sR, 2)));
	}
}

void CoCh_OtherRow(int i, string sId, string sVal)
{
	string row = "tr" + i;
	GameInterface.TABLE_OTHER.(row).td1.icon.width = 26;
	GameInterface.TABLE_OTHER.(row).td1.icon.height = 26;
	GameInterface.TABLE_OTHER.(row).td1.icon.offset = "-1, 0";
	GameInterface.TABLE_OTHER.(row).td2.align = "left";
	GameInterface.TABLE_OTHER.(row).td2.scale = 0.85;
	GameInterface.TABLE_OTHER.(row).td2.textoffset = "3,0";
	GameInterface.TABLE_OTHER.(row).td3.align = "right";
	GameInterface.TABLE_OTHER.(row).UserData.ID = sId;
	GameInterface.TABLE_OTHER.(row).td1.icon.group = "ICONS_CHAR";
	GameInterface.TABLE_OTHER.(row).td1.icon.image = sId;
	GameInterface.TABLE_OTHER.(row).td2.str = XI_ConvertString(sId);
	GameInterface.TABLE_OTHER.(row).td3.str = sVal;
}

void CoCh_Fill()
{
	int i, v;
	string row, sR, skillName;
	bCoChData = true;
	SetNewPicture("CHARACTER_BIG_PICTURE", "interfaces\portraits\256\face_" + CoCh_P("fid") + ".tga");
	SetFormatedText("HERO_NAME", CoCh_P("name"));
	if (CoCh_P("nat") != "")
	{
		SetNewGroupPicture("CHARACTER_NATION_PICTURE", "NATION_ICONS", CoCh_P("nat"));
		SetNodeUsing("CHARACTER_NATION_PICTURE", true);
	}
	else { SetNodeUsing("CHARACTER_NATION_PICTURE", false); }

	GameInterface.StatusLine.LOYALITY.Max = MAX_LOYALITY;
	GameInterface.StatusLine.LOYALITY.Min = 0;
	GameInterface.StatusLine.LOYALITY.Value = CoCh_PI("loy");
	if (CoCh_P("main") == "1")
	{
		v = CoCh_PI("hb");
		if (v > 54) { v = 54; }
		GameInterface.StatusLine.BAR_HEALTH.Max = 54;
		GameInterface.StatusLine.BAR_HEALTH.Min = 1;
		GameInterface.StatusLine.BAR_HEALTH.Value = v;
	}
	else
	{
		GameInterface.StatusLine.BAR_HEALTH.Max = 1;
		GameInterface.StatusLine.BAR_HEALTH.Min = 0;
		GameInterface.StatusLine.BAR_HEALTH.Value = 0;
	}
	GameInterface.StatusLine.BAR_REPUTATION.Max = REPUTATION_MAX;
	GameInterface.StatusLine.BAR_REPUTATION.Min = REPUTATION_MIN;
	GameInterface.StatusLine.BAR_REPUTATION.Value = CoCh_PI("repv");
	SendMessage(&GameInterface, "lsl", MSG_INTERFACE_MSG_TO_NODE, "LOYALITY", 0);
	SendMessage(&GameInterface, "lsl", MSG_INTERFACE_MSG_TO_NODE, "BAR_HEALTH", 0);
	SendMessage(&GameInterface, "lsl", MSG_INTERFACE_MSG_TO_NODE, "BAR_REPUTATION", 0);
	if (CoCh_PI("fsk") > 0) { SetFormatedText("FREE_SKILL", CoCh_P("fsk")); }
	else { SetFormatedText("FREE_SKILL", ""); }
	if (CoCh_PI("fspc") > 0) { SetFormatedText("FREE_SPECIAL", CoCh_P("fspc")); }
	else { SetFormatedText("FREE_SPECIAL", ""); }

	SetFormatedText("TABSTR_1", XI_ConvertString("Personal_abilities") + " " + CoCh_PI("fps"));
	SetFormatedText("TABSTR_2", XI_ConvertString("Ship_abilities") + " " + CoCh_PI("fpp"));

	// SPECIAL
	GameInterface.TABLE_SPECIAL.select = 0;
	GameInterface.TABLE_SPECIAL.hr.td1.str = "";
	SetFormatedText("STR_1", XI_ConvertString("Characteristics"));
	for (i=1; i<=7; i++)
	{
		row = "tr" + i;
		sR = CoCh_P("sp.s" + i);
		skillName = CoCh_Part(sR, 0);
		GameInterface.TABLE_SPECIAL.(row).UserData.ID = skillName;
		GameInterface.TABLE_SPECIAL.(row).td1.fontidx = 0;
		GameInterface.TABLE_SPECIAL.(row).td1.textoffset = "0,-6";
		GameInterface.TABLE_SPECIAL.(row).td1.scale = 0.88;
		GameInterface.TABLE_SPECIAL.(row).td2.textoffset = "5,0";
		GameInterface.TABLE_SPECIAL.(row).td2.scale = 0.88;
		GameInterface.TABLE_SPECIAL.(row).td3.align = "center";
		GameInterface.TABLE_SPECIAL.(row).td4.scale = 0.88;
		GameInterface.TABLE_SPECIAL.(row).td4.fontidx = 1;
		GameInterface.TABLE_SPECIAL.(row).td1.str = XI_ConvertString(skillName + "T");
		GameInterface.TABLE_SPECIAL.(row).td2.str = XI_ConvertString(skillName);
		GameInterface.TABLE_SPECIAL.(row).td4.str = CoCh_Part(sR, 1);
		CoCh_DiffCell("TABLE_SPECIAL", row, "td3", sti(CoCh_Part(sR, 2)));
	}
	CoCh_SkillTable("TABLE_SKILL_1", "STR_2", 0, "-4, 0");
	SetFormatedText("STR_2", XI_ConvertString("Personal skill"));
	CoCh_SkillTable("TABLE_SKILL_2", "STR_3", 7, "-1, 0");
	SetFormatedText("STR_3", XI_ConvertString("Ship skill"));

	// the rest
	GameInterface.TABLE_OTHER.select = 0;
	GameInterface.TABLE_OTHER.hr.td1.str = "";
	CoCh_OtherRow(1, "Rank", CoCh_P("rank"));
	CoCh_OtherRow(2, "Life", CoCh_P("hp"));
	CoCh_OtherRow(3, "Health", CoCh_P("health"));
	GameInterface.TABLE_OTHER.tr3.td3.scale = 0.75;
	if (CoCh_P("hc") != "") { GameInterface.TABLE_OTHER.tr3.td3.color = CoCh_PI("hc"); }
	CoCh_OtherRow(4, "Energy", CoCh_P("enc"));
	v = CoCh_PI("end");
	if (v > 0) { GameInterface.TABLE_OTHER.tr4.td3.color = argb(255,196,255,196); }
	if (v < 0) { GameInterface.TABLE_OTHER.tr4.td3.color = argb(255,255,196,196); }
	if (v == 0) { DeleteAttribute(&GameInterface, "TABLE_OTHER.tr4.td3.color"); }
	CoCh_OtherRow(5, "Money", CoCh_P("mon"));
	CoCh_OtherRow(6, "Reputation", CoCh_P("rep"));
	GameInterface.TABLE_OTHER.tr6.td3.scale = 0.78;
	CoCh_OtherRow(7, "weight", CoCh_P("wt"));
	CoCh_OtherRow(8, "Title", CoCh_P("ttl"));
	GameInterface.TABLE_OTHER.tr8.td3.scale = 0.9;
	DeleteAttribute(&GameInterface, "TABLE_OTHER.tr8.td2.icon");
	if (CoCh_P("tnat") != "")
	{
		GameInterface.TABLE_OTHER.tr8.td2.icon.group = "NATIONS";
		GameInterface.TABLE_OTHER.tr8.td2.icon.image = CoCh_P("tnat");
		GameInterface.TABLE_OTHER.tr8.td2.icon.offset = "60, 1";
		GameInterface.TABLE_OTHER.tr8.td2.icon.width = 24;
		GameInterface.TABLE_OTHER.tr8.td2.icon.height = 24;
	}
	CoCh_OtherRow(9, "NextExp", "");

	CoCh_TabMode(iCoChTab);
	Table_UpdateWindow("TABLE_SPECIAL");
	Table_UpdateWindow("TABLE_SKILL_1");
	Table_UpdateWindow("TABLE_SKILL_2");
	Table_UpdateWindow("TABLE_PERKS");
	Table_UpdateWindow("TABLE_OTHER");
}

// ------------------------------------------------------------------------------------------------ the perks
void CoCh_TabPress()
{
	int iComIndex = GetEventData();
	string sNodName = GetEventData();
	SetCurrentNode("TABLE_PERKS");
	if (sNodName == "TABBTN_1") { iCoChTab = 1; }
	if (sNodName == "TABBTN_2") { iCoChTab = 2; }
	if (bCoChData) { CoCh_TabMode(iCoChTab); }
}

void CoCh_TabMode(int nMode)
{
	int nColor1 = argb(255,196,196,196);
	int nColor2 = nColor1;
	string sPic1 = "TabSelected";
	string sPic2 = sPic1;
	if (nMode == 1)
	{
		sPic1 = "TabDeSelected";
		nColor1 = argb(255,255,255,255);
		GameInterface.TABLE_OTHER.tr9.td3.str = CoCh_P("pse");
	}
	else
	{
		sPic2 = "TabDeSelected";
		nColor2 = argb(255,255,255,255);
		GameInterface.TABLE_OTHER.tr9.td3.str = CoCh_P("ppe");
	}
	Table_UpdateWindow("TABLE_OTHER");
	SetNewGroupPicture("TABBTN_1", "TABS", sPic1);
	SetNewGroupPicture("TABBTN_2", "TABS", sPic2);
	SendMessage(&GameInterface, "lslll", MSG_INTERFACE_MSG_TO_NODE, "TABSTR_1", 8, 0, nColor1);
	SendMessage(&GameInterface, "lslll", MSG_INTERFACE_MSG_TO_NODE, "TABSTR_2", 8, 0, nColor2);
	if (nMode == 1) { CoCh_Perks("self", true); }
	else { CoCh_Perks("ship", true); }
}

void CoCh_Perks(string sType, bool bRefresh)
{
	int perksQ, i, n;
	string perkName, row, icoGroup, sBT;
	aref arPerksRoot;
	bool bMain = (CoCh_P("main") == "1");
	Table_Clear("TABLE_PERKS", false, true, false);
	GameInterface.TABLE_PERKS.hr.td1.str = "";
	if (bRefresh)
	{
		GameInterface.TABLE_PERKS.select = 0;
		GameInterface.TABLE_PERKS.top = 0;
	}
	SetFormatedText("STR_4", XI_ConvertString("Abilities"));
	makearef(arPerksRoot, ChrPerksList.list);
	perksQ = GetAttributesNum(arPerksRoot);
	n = 1;
	for (i=0; i<perksQ; i++)
	{
		row = "tr" + n;
		perkName = GetAttributeName(GetAttributeN(arPerksRoot, i));
		if (bMain) { if (CheckAttribute(arPerksRoot, perkName + ".NPCOnly")) { continue; } }
		if (!bMain) { if (CheckAttribute(arPerksRoot, perkName + ".PlayerOnly")) { continue; } }
		if (CheckAttribute(arPerksRoot, perkName + ".Hiden")) { continue; }
		sBT = "self";
		if (CheckAttribute(arPerksRoot, perkName + ".BaseType")) { sBT = arPerksRoot.(perkName).BaseType; }
		if (sBT != sType) { continue; }
		GameInterface.TABLE_PERKS.(row).UserData.ID = perkName;
		GameInterface.TABLE_PERKS.(row).UserData.Type = sType;
		if (CheckAttribute(&NCCoopPg, "p1.pk." + perkName))
		{
			icoGroup = "PERK_ENABLE";
			GameInterface.TABLE_PERKS.(row).td2.color = argb(255,255,255,255);
		}
		else
		{
			icoGroup = "PERK_DISABLE";
			if (CheckAttribute(&NCCoopPg, "p1.pko." + perkName)) { GameInterface.TABLE_PERKS.(row).td2.color = argb(255,196,255,196); }
			else { GameInterface.TABLE_PERKS.(row).td2.color = argb(255,196,196,196); }
		}
		GameInterface.TABLE_PERKS.(row).td1.icon.group = icoGroup;
		GameInterface.TABLE_PERKS.(row).td1.icon.image = perkName;
		GameInterface.TABLE_PERKS.(row).td1.icon.width = 28;
		GameInterface.TABLE_PERKS.(row).td1.icon.height = 28;
		GameInterface.TABLE_PERKS.(row).td1.icon.offset = "-1, 0";
		GameInterface.TABLE_PERKS.(row).td2.str = GetConvertStr(perkName, "AbilityDescribe.txt");
		GameInterface.TABLE_PERKS.(row).td2.scale = 0.80;
		n++;
	}
	Table_UpdateWindow("TABLE_PERKS");
}

void CoCh_PerkChoose()
{
	if (!bCoChData) { return; }
	if (sCoChTable != "TABLE_PERKS") { return; }
	if (!CheckAttribute(&GameInterface, "TABLE_PERKS." + sCoChRow + ".UserData.ID")) { return; }
	bool ok = true;
	bool showCondition = true;
	string perkName = GameInterface.TABLE_PERKS.(sCoChRow).UserData.ID;
	string sType = GameInterface.TABLE_PERKS.(sCoChRow).UserData.Type;
	string descr = GetConvertStr("perk" + perkName, "AbilityDescribe.txt");
	aref rootItems;
	int i;
	string row, perkCond, icoGroup;
	SetNewGroupPicture("PERK_PICTURE", "PERK_ENABLE", perkName);
	SetFormatedText("PERK_WINDOW_CAPTION", GetConvertStr(perkName, "AbilityDescribe.txt"));
	if (CheckAttribute(&ChrPerksList, "list." + perkName + ".OfficerType"))
	{
		descr += "\n\n Способность будет работать и в том случае, если назначен офицер " + XI_ConvertString(ChrPerksList.list.(perkName).OfficerType) + ", у которого она есть.";
	}
	if (sCoChWho != "") { descr += "\n\n Кооп: умения берутся только своему офицеру."; ok = false; }
	SetFormatedText("PERK_WINDOW_TEXT", descr);
	SetVAligmentFormatedText("PERK_WINDOW_TEXT");
	if (sType == "self")
	{
		SetFormatedText("PERK_TEXT_FREE", XI_ConvertString("Personal abilities") + ": " + CoCh_PI("fps"));
		if (CoCh_PI("fps") <= 0) { ok = false; }
	}
	else
	{
		SetFormatedText("PERK_TEXT_FREE", XI_ConvertString("Ship abilities") + ": " + CoCh_PI("fpp"));
		if (CoCh_PI("fpp") <= 0) { ok = false; }
	}
	if (CheckAttribute(&ChrPerksList, "list." + perkName + ".condition"))
	{
		makearef(rootItems, ChrPerksList.list.(perkName).condition);
		Table_Clear("PERK_TABLE_NEED", false, true, false);
		GameInterface.PERK_TABLE_NEED.select = 0;
		GameInterface.PERK_TABLE_NEED.hr.td1.str = "";
		GameInterface.PERK_TABLE_NEED.top = 0;
		for (i=0; i<GetAttributesNum(rootItems); i++)
		{
			row = "tr" + (i + 1);
			perkCond = GetAttributeName(GetAttributeN(rootItems, i));
			if (CheckAttribute(&NCCoopPg, "p1.pk." + perkCond))
			{
				icoGroup = "PERK_ENABLE";
				GameInterface.PERK_TABLE_NEED.(row).td2.color = argb(255,255,255,255);
			}
			else
			{
				icoGroup = "PERK_DISABLE";
				GameInterface.PERK_TABLE_NEED.(row).td2.color = argb(255,196,196,196);
				ok = false;
			}
			GameInterface.PERK_TABLE_NEED.(row).td1.icon.group = icoGroup;
			GameInterface.PERK_TABLE_NEED.(row).td1.icon.image = perkCond;
			GameInterface.PERK_TABLE_NEED.(row).td1.icon.width = 24;
			GameInterface.PERK_TABLE_NEED.(row).td1.icon.height = 24;
			GameInterface.PERK_TABLE_NEED.(row).td1.icon.offset = "-2, 3";
			GameInterface.PERK_TABLE_NEED.(row).td2.str = GetConvertStr(perkCond, "AbilityDescribe.txt");
			GameInterface.PERK_TABLE_NEED.(row).td2.scale = 0.68;
		}
		Table_UpdateWindow("PERK_TABLE_NEED");
	}
	else { showCondition = false; }
	XI_WindowShow("PERK_WINDOW", true);
	XI_WindowDisable("PERK_WINDOW", false);
	XI_WindowDisable("MAIN_WINDOW", true);
	if (CheckAttribute(&NCCoopPg, "p1.pk." + perkName))
	{
		SetNodeUsing("PERK_ON", true);
		ok = false;
	}
	else
	{
		SetNodeUsing("PERK_ON", false);
		SetNewGroupPicture("PERK_PICTURE", "PERK_DISABLE", perkName);
	}
	SetSelectable("PERK_ACCEPT", ok);
	SetNodeUsing("PERK_TABLE_NEED", showCondition);
	SetCurrentNode("PERK_CANCEL");
}

void CoCh_PerkExit()
{
	XI_WindowShow("PERK_WINDOW", false);
	XI_WindowDisable("PERK_WINDOW", true);
	XI_WindowDisable("MAIN_WINDOW", false);
	SetCurrentNode("TABLE_PERKS");
}

// the perk is taken on the host by the rules of single player (net\coop\CoopHost.c CoopPg_BuyPerk), the page 1 comes again
void CoCh_PerkAccept()
{
	if (sCoChWho != "") { CoCh_PerkExit(); return; }
	if (!CheckAttribute(&GameInterface, "TABLE_PERKS." + sCoChRow + ".UserData.ID")) { CoCh_PerkExit(); return; }
	string perkName = GameInterface.TABLE_PERKS.(sCoChRow).UserData.ID;
	NetClient_CoopItemAct(6, perkName, 0);
	CoCh_PerkExit();
	SetFormatedText("HERO_NAME", "Запрос к хосту...");
}

// ------------------------------------------------------------------------------------------------ the tables
void CoCh_NullSel(string sControl)
{
	if (sControl != sCoChTable)
	{
		GameInterface.(sControl).select = 0;
		Table_UpdateWindow(sControl);
	}
}

void CoCh_TableSel()
{
	string sControl = GetEventData();
	iCoChSel = GetEventData();
	sCoChTable = sControl;
	sCoChRow = "tr" + iCoChSel;
	CoCh_NullSel("TABLE_SPECIAL");
	CoCh_NullSel("TABLE_SKILL_1");
	CoCh_NullSel("TABLE_SKILL_2");
	CoCh_NullSel("TABLE_PERKS");
	CoCh_NullSel("TABLE_OTHER");
	if (!bCoChData) { return; }
	GameInterface.TABLE_OTHER.tr9.td3.str = "";
	if (sCoChTable == "TABLE_OTHER" && sCoChRow == "tr1") { GameInterface.TABLE_OTHER.tr9.td3.str = CoCh_P("rexp"); }
	if (sCoChTable == "TABLE_SKILL_1" || sCoChTable == "TABLE_SKILL_2")
	{
		if (CheckAttribute(&GameInterface, sCoChTable + "." + sCoChRow + ".UserData.K"))
		{
			string sK = GameInterface.(sCoChTable).(sCoChRow).UserData.K;
			GameInterface.TABLE_OTHER.tr9.td3.str = CoCh_P("kx.k" + sK);
		}
	}
	Table_UpdateWindow("TABLE_OTHER");
}

// ------------------------------------------------------------------------------------------------ the hints (RMB)
void CoCh_InfoShow()
{
	string sCurrentNode = GetCurrentNode();
	string sHeader = "";
	string sText1 = "";
	string sText2 = "";
	string sText3 = "";
	string sPicture = "-1";
	string sGroup = "";
	string sGroupPicture = "";
	switch (sCurrentNode)
	{
		case "CHARACTERS_SCROLL":
			int nChooseNum = SendMessage(&GameInterface, "lsl", MSG_INTERFACE_MSG_TO_NODE, "CHARACTERS_SCROLL", 2);
			string sRow = CoCh_P("sc.c" + (nChooseNum + 1));
			sHeader = XI_ConvertString(CoCh_Part(sRow, 2));
			sText1 = CoCh_Part(sRow, 3) + " " + CoCh_Part(sRow, 4);
			sText2 = CoCh_Part(sRow, 6);
			if (sText2 == "!na") { sText2 = XI_ConvertString("not assigned"); }
			if (CoCh_Part(sRow, 0) != "0") { sPicture = "interfaces\portraits\64\face_" + CoCh_Part(sRow, 1) + ".tga"; }
			sText3 = "Кооп: команда хоста, как её видит хост. Своему офицеру можно брать умения.";
		break;
		case "TABLE_SPECIAL":
			sHeader = XI_ConvertString("Characteristics");
			sText1 = CoCh_RowText("TABLE_SPECIAL");
		break;
		case "TABLE_SKILL_1":
			sHeader = XI_ConvertString("Personal skill");
			sText1 = CoCh_RowText("TABLE_SKILL_1");
		break;
		case "TABLE_SKILL_2":
			sHeader = XI_ConvertString("Ship skill");
			sText1 = CoCh_RowText("TABLE_SKILL_2");
		break;
		case "LOYALITY_STR":
			sHeader = XI_ConvertString("Loyality");
			sText1 = GetRPGText("Loyality");
		break;
		case "TABBTN_1":
			sHeader = XI_ConvertString("Personal abilities");
			sText1 = GetRPGText("Personal_abilities");
		break;
		case "TABBTN_2":
			sHeader = XI_ConvertString("Ship abilities");
			sText1 = GetRPGText("Ship_abilities");
		break;
		case "TABLE_OTHER":
			if (CheckAttribute(&GameInterface, "TABLE_OTHER." + sCoChRow + ".UserData.ID"))
			{
				sHeader = XI_ConvertString(GameInterface.TABLE_OTHER.(sCoChRow).UserData.ID);
				sText1 = GetRPGText(GameInterface.TABLE_OTHER.(sCoChRow).UserData.ID);
			}
		break;
		case "TABLE_PERKS":
			sHeader = GetRPGText("TABLE_PERKS");
			sText1 = GetRPGText("TABLE_PERKS_desc");
		break;
		case "PERK_TABLE_NEED":
			sHeader = GetRPGText("PERK_TABLE_NEED");
			sText1 = GetRPGText("PERK_TABLE_NEED_desc");
		break;
		case "CHARACTER_NATION_PICTURE":
			sHeader = XI_ConvertString("Nation");
			sText1 = GetRPGText("Nation_hint");
		break;
	}
	if (sHeader == "") { return; }
	CreateTooltip("#" + sHeader, sText1, argb(255,255,255,255), sText2, argb(255,255,192,192), sText3, argb(255,192,255,192), "", argb(255,255,255,255), sPicture, sGroup, sGroupPicture, 64, 64);
}

string CoCh_RowText(string sT)
{
	if (sCoChTable != sT) { return ""; }
	if (!CheckAttribute(&GameInterface, sT + "." + sCoChRow + ".UserData.ID")) { return ""; }
	return GetRPGText(GameInterface.(sT).(sCoChRow).UserData.ID);
}

void CoCh_InfoHide()
{
	CloseTooltip();
}
