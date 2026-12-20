// ================================================================================================
// s50z: the items of the officer of a coop player (F2 of the client at the location of the host), like the window of single
// player (interface\items.c, RESOURCE\INI\INTERFACES\items.ini) without the other tabs. The things are NCCoopIt, the mirror
// of the coop profile (net\coop\CoopClient.c NetClient_CoopItemsFill); "wear" / "take off" / "give to the host" go to the
// host (NSC_COOP_ITEMACT): he does them on the officer in his save by the rules of single player and sends the list again
// (NSC_COOP_HITEMS, then the event NetCoopItems_Refresh)
// ================================================================================================
int iCoItMode = 1;
string sCoItSel = "";

void InitInterface(string iniName)
{
	GameInterface.title = "titleItems";
	SendMessage(&GameInterface, "ls", MSG_INTERFACE_INIT, iniName);

	SetEventHandler("InterfaceBreak", "CoIt_Cancel", 0);
	SetEventHandler("exitCancel", "CoIt_Cancel", 0);
	SetEventHandler("ievnt_command", "CoIt_Command", 0);
	SetEventHandler("TableSelectChange", "CoIt_TableSelect", 0);
	SetEventHandler("eTabControlPress", "CoIt_TabPress", 0);
	SetEventHandler("NetCoopItems_Refresh", "CoIt_Refresh", 0);
	SetEventHandler("NetCoopItems_Close", "CoIt_Cancel", 0);

	XI_RegistryExitKey("IExit_F2");
	SetNewGroupPicture("Weight_PIC", "ICONS_CHAR", "weight");
	SetNewGroupPicture("Money_PIC", "ICONS_CHAR", "Money");
	SendMessage(&GameInterface, "lsls", MSG_INTERFACE_MSG_TO_NODE, "GIVE_BUTTON", 0, "#Отдать хосту 1 шт.");
	SendMessage(&GameInterface, "lsls", MSG_INTERFACE_MSG_TO_NODE, "GIVEALL_BUTTON", 0, "#Отдать хосту все");
	SetFormatedText("HINT_TEXT", "Вещи вашего офицера в сохранении хоста. Надеть, снять и отдать хосту: хост делает это у себя по правилам одиночной игры. Вещи от хоста к вам - обмен с офицером у хоста.");
	iCoItMode = 1;
	sCoItSel = "";
	NetClient_CoopItemsShown(true);
	CoIt_Refresh();
}

void CoIt_Cancel()
{
	CoIt_Exit(RC_INTERFACE_NET_DUMP);
}

void CoIt_Exit(int exitCode)
{
	DelEventHandler("InterfaceBreak", "CoIt_Cancel");
	DelEventHandler("exitCancel", "CoIt_Cancel");
	DelEventHandler("ievnt_command", "CoIt_Command");
	DelEventHandler("TableSelectChange", "CoIt_TableSelect");
	DelEventHandler("eTabControlPress", "CoIt_TabPress");
	DelEventHandler("NetCoopItems_Refresh", "CoIt_Refresh");
	DelEventHandler("NetCoopItems_Close", "CoIt_Cancel");
	NetClient_CoopItemsShown(false);
	interfaceResultCommand = exitCode;
	EndCancelInterface(true);
}

void CoIt_Command()
{
	string comName = GetEventData();
	string nodName = GetEventData();
	bool bPress = false;
	if (comName == "activate") { bPress = true; }
	if (comName == "click") { bPress = true; }
	if (!bPress) { return; }
	// s52: the other pages of F2 (net\interfaces\CoopInfo.c)
	if (nodName == "I_CHARACTER" || nodName == "I_CHARACTER_2") { CoIt_Go(1); return; }
	if (nodName == "I_SHIP" || nodName == "I_SHIP_2") { CoIt_Go(2); return; }
	if (nodName == "I_QUESTBOOK" || nodName == "I_QUESTBOOK_2") { CoIt_Go(3); return; }
	if (nodName == "I_NATIONS" || nodName == "I_NATIONS_2") { CoIt_Go(4); return; }
	if (nodName == "I_TRADEBOOK" || nodName == "I_TRADEBOOK_2") { CoIt_Go(5); return; }
	if (nodName == "EQUIP_BUTTON") { CoIt_EquipPress(); return; }
	if (nodName == "GIVE_BUTTON") { CoIt_Give(false); return; }
	if (nodName == "GIVEALL_BUTTON") { CoIt_Give(true); return; }
}

void CoIt_Go(int iT)
{
	NetClient_CoopF2Last(iT);
	CoIt_Exit(RC_INTERFACE_NET_DUMP);
	PostEvent("NetCoopF2_Go", 150, "l", iT);
}

// the list has come again from the host (or the window opens)
void CoIt_Refresh()
{
	SetFormatedText("SETUP_FRAME_CAPTION", XI_ConvertString("Equipment") + ": " + NCCoopIt.name);
	SetFormatedText("Weight_TEXT", XI_ConvertString("weight") + ": " + FloatToString(NetClient_CoopItemsWeight(), 1));
	SetFormatedText("Money_TEXT", MakeMoneyShow(sti(NCCoopIt.money), MONEY_SIGN, MONEY_DELIVER));
	CoIt_TabMode(iCoItMode);
}

void CoIt_TabPress()
{
	int iComIndex = GetEventData();
	string sNodName = GetEventData();
	SetCurrentNode("TABLE_ITEMS");
	if (sNodName == "TABBTN_1") { CoIt_TabMode(1); return; }
	if (sNodName == "TABBTN_2") { CoIt_TabMode(2); return; }
	if (sNodName == "TABBTN_3") { CoIt_TabMode(3); return; }
	if (sNodName == "TABBTN_4") { CoIt_TabMode(4); return; }
}

void CoIt_TabMode(int nMode)
{
	iCoItMode = nMode;
	int nColor1 = argb(255,196,196,196);
	int nColor2 = nColor1;
	int nColor3 = nColor1;
	int nColor4 = nColor1;
	string sPic1 = "TabSelected";
	string sPic2 = sPic1;
	string sPic3 = sPic1;
	string sPic4 = sPic1;
	if (nMode == 1) { sPic1 = "TabDeSelected"; nColor1 = argb(255,255,255,255); }
	if (nMode == 2) { sPic2 = "TabDeSelected"; nColor2 = argb(255,255,255,255); }
	if (nMode == 3) { sPic3 = "TabDeSelected"; nColor3 = argb(255,255,255,255); }
	if (nMode == 4) { sPic4 = "TabDeSelected"; nColor4 = argb(255,255,255,255); }
	SetNewGroupPicture("TABBTN_1", "TABS", sPic1);
	SetNewGroupPicture("TABBTN_2", "TABS", sPic2);
	SetNewGroupPicture("TABBTN_3", "TABS", sPic3);
	SetNewGroupPicture("TABBTN_4", "TABS", sPic4);
	SendMessage(&GameInterface,"lslll",MSG_INTERFACE_MSG_TO_NODE,"TABSTR_1", 8,0,nColor1);
	SendMessage(&GameInterface,"lslll",MSG_INTERFACE_MSG_TO_NODE,"TABSTR_2", 8,0,nColor2);
	SendMessage(&GameInterface,"lslll",MSG_INTERFACE_MSG_TO_NODE,"TABSTR_3", 8,0,nColor3);
	SendMessage(&GameInterface,"lslll",MSG_INTERFACE_MSG_TO_NODE,"TABSTR_4", 8,0,nColor4);
	CoIt_Fill(nMode);
}

// 1 all, 2 weapons and support, 3 the other things, 4 the maps (as interface\items.c FillItemsTable)
void CoIt_Fill(int nMode)
{
	int i, k, q;
	string row, sGood, sType;
	aref rootItems;
	aref curItem;
	GameInterface.TABLE_ITEMS.hr.td1.str = "Наименование предмета";
	GameInterface.TABLE_ITEMS.hr.td1.scale = 0.8;
	GameInterface.TABLE_ITEMS.hr.td2.str = "Вес шт.";
	GameInterface.TABLE_ITEMS.hr.td2.scale = 0.8;
	GameInterface.TABLE_ITEMS.hr.td3.str = "Кол-во";
	GameInterface.TABLE_ITEMS.hr.td3.scale = 0.8;
	GameInterface.TABLE_ITEMS.hr.td4.str = "Вес";
	GameInterface.TABLE_ITEMS.hr.td4.scale = 0.8;
	GameInterface.TABLE_ITEMS.top = 0;
	Table_Clear("TABLE_ITEMS", false, true, false);
	int idLngFile = LanguageOpenFile("ItemsDescribe.txt");
	int n = 1;
	int iSelRow = 0;
	makearef(rootItems, NCCoopIt.items);
	int iNum = GetAttributesNum(rootItems);
	for (i=0; i<iNum; i++)
	{
		curItem = GetAttributeN(rootItems, i);
		sGood = GetAttributeName(curItem);
		q = sti(GetAttributeValue(curItem));
		if (q <= 0) { continue; }
		k = GetItemIndex(sGood);
		if (k < 0) { continue; }
		sType = "";
		if (CheckAttribute(&Items[k], "ItemType")) { sType = Items[k].ItemType; }
		bool bWS = false;
		if (sType == "WEAPON") { bWS = true; }
		if (sType == "SUPPORT") { bWS = true; }
		bool bMap = false;
		if (sType == "MAP") { bMap = true; }
		if (nMode == 2) { if (!bWS) { continue; } }
		if (nMode == 3) { if (bWS) { continue; } if (bMap) { continue; } }
		if (nMode == 4) { if (!bMap) { continue; } }
		row = "tr" + n;
		GameInterface.TABLE_ITEMS.(row).index = k;
		GameInterface.TABLE_ITEMS.(row).id = sGood;
		GameInterface.TABLE_ITEMS.(row).td1.icon.group = Items[k].picTexture;
		GameInterface.TABLE_ITEMS.(row).td1.icon.image = "itm" + Items[k].picIndex;
		GameInterface.TABLE_ITEMS.(row).td1.icon.offset = "2, 0";
		GameInterface.TABLE_ITEMS.(row).td1.icon.width = 32;
		GameInterface.TABLE_ITEMS.(row).td1.icon.height = 32;
		GameInterface.TABLE_ITEMS.(row).td1.textoffset = "31,0";
		string sName = LanguageConvertString(idLngFile, Items[k].name);
		if (CoIt_IsWornList(sGood)) { sName = sName + " (надето)"; }
		GameInterface.TABLE_ITEMS.(row).td1.str = sName;
		GameInterface.TABLE_ITEMS.(row).td1.scale = 0.85;
		float fW = 0.0;
		if (CheckAttribute(&Items[k], "Weight")) { fW = stf(Items[k].Weight); }
		GameInterface.TABLE_ITEMS.(row).td2.str = FloatToString(fW, 1);
		GameInterface.TABLE_ITEMS.(row).td2.scale = 0.9;
		GameInterface.TABLE_ITEMS.(row).td3.str = q;
		GameInterface.TABLE_ITEMS.(row).td3.scale = 0.9;
		GameInterface.TABLE_ITEMS.(row).td4.str = FloatToString(fW * q, 1);
		GameInterface.TABLE_ITEMS.(row).td4.scale = 0.9;
		if (sGood == sCoItSel) { iSelRow = n; }
		n++;
	}
	LanguageCloseFile(idLngFile);
	GameInterface.TABLE_ITEMS.select = iSelRow;
	Table_UpdateWindow("TABLE_ITEMS");
	CoIt_Worn();
	if (iSelRow > 0) { CoIt_Info("tr" + iSelRow); }
	else
	{
		sCoItSel = "";
		CoIt_HideInfo();
	}
}

bool CoIt_IsWorn(string sId)
{
	aref arE;
	makearef(arE, NCCoopIt.equip);
	int n = GetAttributesNum(arE);
	for (int i=0; i<n; i++)
	{
		if (GetAttributeName(GetAttributeN(arE, i)) == "gunback") { continue; }		// s88: the button takes it (key 3)
		if (GetAttributeValue(GetAttributeN(arE, i)) == sId) { return true; }
	}
	return false;
}

// s88: worn, the musket on the back (the second set of weapswitch) too
bool CoIt_IsWornList(string sId)
{
	if (CoIt_IsWorn(sId)) { return true; }
	if (CheckAttribute(&NCCoopIt, "equip.gunback")) { if (NCCoopIt.equip.gunback == sId) { return true; } }
	return false;
}

void CoIt_WornPic(string sNode, string sSlot)
{
	if (!CheckAttribute(&NCCoopIt, "equip." + sSlot)) { return; }
	string sId = NCCoopIt.equip.(sSlot);
	int k = GetItemIndex(sId);
	if (k < 0) { return; }
	SetNewGroupPicture(sNode, Items[k].picTexture, "itm" + Items[k].picIndex);
	SetNodeUsing(sNode, true);
}

void CoIt_Worn()
{
	SetNodeUsing("ITEM_1", false);
	SetNodeUsing("ITEM_2", false);
	SetNodeUsing("ITEM_3", false);
	SetNodeUsing("ITEM_4", false);
	SetNodeUsing("ITEM_5", false);
	CoIt_WornPic("ITEM_1", "blade");
	string sG = "";
	if (CheckAttribute(&NCCoopIt, "equip.gun")) { sG = NCCoopIt.equip.gun; }
	if (NetLand_IsMushItem(sG)) { CoIt_WornPic("ITEM_5", "gun"); CoIt_WornPic("ITEM_2", "gunbelt"); }		// s87: the pistol on the belt
	else { CoIt_WornPic("ITEM_2", "gun"); CoIt_WornPic("ITEM_5", "gunback"); }		// s88: the musket on the back
	CoIt_WornPic("ITEM_3", "spyglass");
	CoIt_WornPic("ITEM_4", "cirass");
}

void CoIt_TableSelect()
{
	string sControl = GetEventData();
	int iSel = GetEventData();
	string sRow = "tr" + iSel;
	if (!CheckAttribute(&GameInterface, "TABLE_ITEMS." + sRow + ".id")) { CoIt_HideInfo(); return; }
	sCoItSel = GameInterface.TABLE_ITEMS.(sRow).id;
	CoIt_Info(sRow);
}

bool CoIt_Wearable(string sGrp)
{
	if (sGrp == BLADE_ITEM_TYPE) { return true; }
	if (sGrp == GUN_ITEM_TYPE) { return true; }
	if (sGrp == SPYGLASS_ITEM_TYPE) { return true; }
	if (sGrp == CIRASS_ITEM_TYPE) { return true; }
	return false;
}

void CoIt_Info(string sRow)
{
	int k = sti(GameInterface.TABLE_ITEMS.(sRow).index);
	SetFormatedText("INFO_TEXT", GetItemDescribe(k));
	SetNewGroupPicture("INFO_PIC", Items[k].picTexture, "itm" + Items[k].picIndex);
	SetNodeUsing("INFO_TEXT", true);
	SetNodeUsing("INFO_PIC", true);
	SetVAligmentFormatedText("INFO_TEXT");
	string sId = GameInterface.TABLE_ITEMS.(sRow).id;
	string sGrp = "";
	if (CheckAttribute(&Items[k], "groupID")) { sGrp = Items[k].groupID; }
	bool bCan = CoIt_Wearable(sGrp);
	string sT = "#" + XI_ConvertString("Equip that");
	if (CoIt_IsWorn(sId))
	{
		sT = "#" + XI_ConvertString("Remove that");
		if (sGrp == BLADE_ITEM_TYPE) { bCan = false; }
	}
	SendMessage(&GameInterface, "lsls", MSG_INTERFACE_MSG_TO_NODE, "EQUIP_BUTTON", 0, sT);
	SetSelectable("EQUIP_BUTTON", bCan);
	SetSelectable("GIVE_BUTTON", true);
	SetSelectable("GIVEALL_BUTTON", true);
}

void CoIt_HideInfo()
{
	SetNodeUsing("INFO_TEXT", false);
	SetNodeUsing("INFO_PIC", false);
	SendMessage(&GameInterface, "lsls", MSG_INTERFACE_MSG_TO_NODE, "EQUIP_BUTTON", 0, "#" + XI_ConvertString("Equip that"));
	SetSelectable("EQUIP_BUTTON", false);
	SetSelectable("GIVE_BUTTON", false);
	SetSelectable("GIVEALL_BUTTON", false);
}

// the buttons wait for the answer of the host (the list comes again)
void CoIt_EquipPress()
{
	if (sCoItSel == "") { return; }
	if (CoIt_IsWorn(sCoItSel)) { NetClient_CoopItemAct(2, sCoItSel, 1); }
	else { NetClient_CoopItemAct(1, sCoItSel, 1); }
	SetSelectable("EQUIP_BUTTON", false);
}

void CoIt_Give(bool bAll)
{
	if (sCoItSel == "") { return; }
	int q = 0;
	if (CheckAttribute(&NCCoopIt, "items." + sCoItSel)) { q = sti(NCCoopIt.items.(sCoItSel)); }
	if (q < 1) { return; }
	if (!bAll) { q = 1; }
	NetClient_CoopItemAct(3, sCoItSel, q);
	SetSelectable("GIVE_BUTTON", false);
	SetSelectable("GIVEALL_BUTTON", false);
}
