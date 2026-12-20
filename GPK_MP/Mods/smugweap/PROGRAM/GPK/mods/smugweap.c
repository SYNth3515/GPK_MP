// mod "smugweap": weapons to order through the smuggler agent of a tavern. Data: pchar.SmugW (one deal at a time).
object SWDlg;

int SW_Rel() { return ChangeContrabandRelation(pchar, 0); }

void SW_DlgStart()
{
	DelEventHandler("DialogEvent", "SW_DlgEv");
	DeleteAttribute(&SWDlg, "");
	if (!dialogRun) return;
	if (iDlgCoopW >= 0) return;
	if (bNetActive) return;
	if (!CheckAttribute(CharacterRef, "City")) return;
	if (CharacterRef.id != CharacterRef.City + "_Smuggler") return;
	SWDlg.city = CharacterRef.City;
	SWDlg.start = Dialog.CurrentNode;
	SetEventHandler("DialogEvent", "SW_DlgEv", 0);
	SW_Decorate();
}

void SW_DlgEnd()
{
	DelEventHandler("DialogEvent", "SW_DlgEv");
}

void SW_DlgEv()
{
	if (!dialogRun) return;
	if (!CheckAttribute(&SWDlg, "city")) return;
	string sN = Dialog.CurrentNode;
	if (findsubstr(sN, "ModSW_", 0) == 0)
	{
		SW_Node(sN);
		return;
	}
	SW_Decorate();
}

// the agent shows his trade menu (links to the usual deals): our link goes there too
bool SW_TradeMenu()
{
	if (!CheckAttribute(&Dialog, "Links")) return false;
	aref arL, arO;
	int i, n;
	string sG;
	makearef(arL, Dialog.Links);
	n = GetAttributesNum(arL);
	for (i = 0; i < n; i++)
	{
		arO = GetAttributeN(arL, i);
		if (!CheckAttribute(arO, "go")) continue;
		sG = arO.go;
		if (sG == "Meeting" || sG == "meeting" || sG == "Travel" || sG == "Meeting_3") return true;
	}
	return false;
}

void SW_L(string sL, string sT, string sGo)
{
	Dialog.Links.(sL) = sT;
	Dialog.Links.(sL).go = sGo;
}

void SW_Decorate()
{
	string sN = Dialog.CurrentNode;
	if (sN != SWDlg.start && sN != "First time") return;
	if (!SW_TradeMenu()) return;
	if (CheckAttribute(pchar, "SmugW.Item")) SW_L("l95", "Насчёт моего заказа на оружие...", "ModSW_state");
	else SW_L("l95", "Мне нужно особое оружие. Достанешь?", "ModSW_menu");
}

void SW_Back()
{
	DeleteAttribute(&Dialog, "Links");
	Dialog.CurrentNode = SWDlg.start;
	ProcessDialogEvent();
	SW_Decorate();
}

void SW_Node(string sN)
{
	DeleteAttribute(&Dialog, "Links");
	string sArg = "";
	string sBase = sN;
	int p = findsubstr(sN, "#", 0);
	if (p > 0)
	{
		sArg = strcut(sN, p + 1, strlen(sN) - 1);
		sBase = strcut(sN, 0, p - 1);
	}
	if (sBase == "ModSW_back") { SW_Back(); return; }
	if (sBase == "ModSW_menu") { SW_Menu(); return; }
	if (sBase == "ModSW_list") { SW_List(sArg); return; }
	if (sBase == "ModSW_item") { SW_Item(sArg); return; }
	if (sBase == "ModSW_ok") { SW_Ok(); return; }
	if (sBase == "ModSW_state") { SW_State(); return; }
	if (sBase == "ModSW_cancel") { SW_Cancel(); return; }
	SW_Back();
}

void SW_Menu()
{
	if (SW_Rel() < 40)
	{
		Dialog.Text = "Особое оружие? Ха! Такие вещи я достаю только для своих. А тебя я пока плохо знаю. Поработай с нами, тогда и поговорим.";
		SW_L("l1", "Ясно.", "ModSW_back");
		return;
	}
	Dialog.Text = "Особое, говоришь? Достать можно что угодно — хоть японскую катану, хоть двуствольный мушкет, какие голландцы для своих гвардейцев делают. Но и стоить будет соответственно. Что тебя интересует?";
	SW_L("l1", "Клинки.", "ModSW_list#b0");
	SW_L("l2", "Пистолеты и мушкеты.", "ModSW_list#g0");
	SW_L("l3", "Пожалуй, ничего.", "ModSW_back");
}

bool SW_Fits(int i, bool bBlade)
{
	if (!CheckAttribute(&Items[i], "id")) return false;
	if (!CheckAttribute(&Items[i], "groupID")) return false;
	if (CheckAttribute(&Items[i], "DefItemID")) return false;
	if (bBlade)
	{
		if (Items[i].groupID != BLADE_ITEM_TYPE) return false;
	}
	else
	{
		if (Items[i].groupID != GUN_ITEM_TYPE) return false;
	}
	if (Items[i].id == "unarmed") return false;
	if (!CheckAttribute(&Items[i], "price")) return false;
	if (sti(Items[i].price) <= 1) return false;
	if (CheckAttribute(&Items[i], "minlevel"))
	{
		if (sti(Items[i].minlevel) > sti(pchar.rank) + 2) return false;
	}
	return true;
}

int SW_Price(int i)
{
	float f = 1.3 - makefloat(SW_Rel()) / 200.0;
	int iP = makeint((makefloat(sti(Items[i].price)) * 4.0 + 8000.0) * f / 100.0) * 100;
	return iP;
}

string SW_ItemName(int i)
{
	return GetConvertStr(Items[i].name, "ItemsDescribe.txt");
}

// arg: b<page> / g<page>
void SW_List(string sArg)
{
	bool bBlade = true;
	if (strcut(sArg, 0, 0) == "g") bBlade = false;
	int iPage = sti(strcut(sArg, 1, strlen(sArg) - 1));
	string sKind = "b";
	if (!bBlade) sKind = "g";
	int i, k, n;
	string sL;
	k = 0;
	n = 0;
	Dialog.Text = "Вот что я могу достать для тебя:";
	for (i = 0; i < TOTAL_ITEMS; i++)
	{
		if (!SW_Fits(i, bBlade)) continue;
		if (k >= iPage * 8 && k < iPage * 8 + 8)
		{
			n++;
			sL = "l" + n;
			SW_L(sL, SW_ItemName(i) + " — " + FindRussianMoneyString(SW_Price(i)), "ModSW_item#" + i);
		}
		k++;
	}
	if (k > iPage * 8 + 8) SW_L("l20", "Покажи ещё.", "ModSW_list#" + sKind + (iPage + 1));
	if (iPage > 0) SW_L("l21", "Вернись к началу списка.", "ModSW_list#" + sKind + "0");
	SW_L("l22", "Другое.", "ModSW_menu");
	if (k == 0) Dialog.Text = "Ничего такого для тебя пока нет.";
}

string SW_PickShore()
{
	string sC = SWDlg.city;
	int iCol = FindColony(sC);
	if (iCol < 0) return "";
	string sIsl = Colonies[iCol].island;
	string sS = "";
	int k;
	for (k = 0; k < 10; k++)
	{
		sS = GetIslandRandomShoreId(sIsl);
		if (sS != "" && isLocationFreeForQuests(sS)) break;
	}
	return sS;
}

void SW_Item(string sArg)
{
	int i = sti(sArg);
	int iP = SW_Price(i);
	int iDep = iP / 3;
	string sS = SW_PickShore();
	if (sS == "")
	{
		Dialog.Text = "Сейчас на нашем острове слишком много патрулей. Приходи позже.";
		SW_L("l1", "Ладно.", "ModSW_back");
		return;
	}
	int iDays = 3 + rand(25);
	SWDlg.item = i;
	SWDlg.price = iP;
	SWDlg.shore = sS;
	SWDlg.days = iDays;
	Dialog.Text = SW_ItemName(i) + "? Можно. Стоить будет " + FindRussianMoneyString(iP) + ". Треть — сейчас, задатком, остальное — при встрече. Мои люди привезут товар в место под названием " + XI_ConvertString(sS) + " через " + FindRussianDaysString(iDays) + " и будут ждать там четыре дня. Не опаздывай.";
	if (sti(pchar.money) >= iDep) SW_L("l1", "Договорились. Вот задаток: " + FindRussianMoneyString(iDep) + ".", "ModSW_ok");
	SW_L("l2", "Дороговато... Покажи другое.", "ModSW_menu");
}

void SW_Ok()
{
	int iP = sti(SWDlg.price);
	int iDep = iP / 3;
	if (sti(pchar.money) < iDep) { SW_Back(); return; }
	AddMoneyToCharacter(pchar, 0 - iDep);
	int i = sti(SWDlg.item);
	pchar.SmugW.Item = Items[i].id;
	pchar.SmugW.Name = SW_ItemName(i);
	pchar.SmugW.Price = iP;
	pchar.SmugW.Paid = iDep;
	pchar.SmugW.Shore = SWDlg.shore;
	pchar.SmugW.Days = SWDlg.days;
	pchar.SmugW.City = SWDlg.city;
	SaveCurrentQuestDateParam("SmugW.D");
	AddQuestRecord("SmugWeapon", "1");
	AddQuestUserData("SmugWeapon", "sItem", pchar.SmugW.Name);
	AddQuestUserData("SmugWeapon", "sShore", XI_ConvertString(pchar.SmugW.Shore));
	AddQuestUserData("SmugWeapon", "sDays", FindRussianDaysString(sti(pchar.SmugW.Days)));
	AddQuestUserData("SmugWeapon", "sMoney", FindRussianMoneyString(iP - iDep));
	Dialog.Text = "По рукам. И помни: язык за зубами.";
	SW_L("l1", "Само собой.", "ModSW_back");
}

void SW_State()
{
	if (!CheckAttribute(pchar, "SmugW.Item")) { SW_Back(); return; }
	int iLeft = sti(pchar.SmugW.Days) - GetQuestPastDayParam("SmugW.D");
	if (iLeft > 0) Dialog.Text = "Товар в пути. Жди в месте под названием " + XI_ConvertString(pchar.SmugW.Shore) + " через " + FindRussianDaysString(iLeft) + ". И приготовь " + FindRussianMoneyString(sti(pchar.SmugW.Price) - sti(pchar.SmugW.Paid)) + ".";
	else Dialog.Text = "Мои люди уже ждут тебя в месте под названием " + XI_ConvertString(pchar.SmugW.Shore) + ". Поторопись, долго они там торчать не станут.";
	SW_L("l1", "Понял.", "ModSW_back");
	SW_L("l2", "Я передумал" + GetSexPhrase("", "а") + ". Отменяй заказ.", "ModSW_cancel");
}

void SW_Cancel()
{
	DeleteAttribute(pchar, "SmugW");
	ChangeContrabandRelation(pchar, -3);
	AddQuestRecord("SmugWeapon", "4");
	CloseQuestHeader("SmugWeapon");
	Dialog.Text = "Задаток, сам понимаешь, не вернётся. И в следующий раз думай, прежде чем отрывать занятых людей.";
	SW_L("l1", "...", "ModSW_back");
}

// EventLoadLocation: the courier waits on the shore; a missed meeting ends the deal
void SW_OnLocation()
{
	if (bNetActive) return;
	if (!CheckAttribute(pchar, "SmugW.Item")) return;
	int iPast = GetQuestPastDayParam("SmugW.D");
	int iDays = sti(pchar.SmugW.Days);
	if (iPast > iDays + 4)
	{
		int iC = GetCharacterIndex("SmugW_Courier");
		if (iC >= 0) ChangeCharacterAddressGroup(&Characters[iC], "none", "", "");
		DeleteAttribute(pchar, "SmugW");
		ChangeContrabandRelation(pchar, -5);
		AddQuestRecord("SmugWeapon", "3");
		CloseQuestHeader("SmugWeapon");
		return;
	}
	if (pchar.location != pchar.SmugW.Shore) return;
	if (iPast < iDays) return;
	if (GetCharacterIndex("SmugW_Courier") >= 0)
	{
		if (Characters[GetCharacterIndex("SmugW_Courier")].location == pchar.location) return;
	}
	ref rC = GetCharacter(NPC_GenerateCharacter("SmugW_Courier", "pirate_" + (rand(9) + 1), "man", "man", 10, PIRATE, 5, true));
	rC.Dialog.Filename = "Mod\SmugWeap.c";
	rC.Dialog.CurrentNode = "First time";
	rC.greeting = "Gr_Smuggler_OnShore";
	LAi_SetWarriorTypeNoGroup(rC);
	LAi_warrior_DialogEnable(rC, true);
	LAi_warrior_SetStay(rC, true);
	LAi_group_Register("SmugW_Grp");
	LAi_group_MoveCharacter(rC, "SmugW_Grp");
	LAi_group_SetRelation(LAI_GROUP_PLAYER, "SmugW_Grp", LAI_GROUP_NEITRAL);
	LAi_group_SetRelation("SmugW_Grp", "CoastalGuards", LAI_GROUP_NEITRAL);
	aref arLoc;
	if (FindLocator(pchar.location, "Smuggler01", &arLoc, true)) ChangeCharacterAddressGroup(rC, pchar.location, "Smugglers", "Smuggler01");
	else ChangeCharacterAddressGroup(rC, pchar.location, "goto", "goto1");
	Log_Info("Вас ждут люди контрабандистов.");
}

string SW_CourierText()
{
	if (!CheckAttribute(pchar, "SmugW.Item")) return "Чего тебе? Мы тут просто дышим морским воздухом.";
	return "А, вот и ты. Товар при нас: " + pchar.SmugW.Name + ". С тебя ещё " + FindRussianMoneyString(sti(pchar.SmugW.Price) - sti(pchar.SmugW.Paid)) + ".";
}

bool SW_CanPay()
{
	if (!CheckAttribute(pchar, "SmugW.Item")) return false;
	if (sti(pchar.money) < sti(pchar.SmugW.Price) - sti(pchar.SmugW.Paid)) return false;
	return true;
}

void SW_Complete()
{
	if (!CheckAttribute(pchar, "SmugW.Item")) return;
	AddMoneyToCharacter(pchar, 0 - (sti(pchar.SmugW.Price) - sti(pchar.SmugW.Paid)));
	string sItm = pchar.SmugW.Item;
	string sGive = sItm;
	if (IsGenerableItem(sItm)) sGive = GetGeneratedItem(sItm);
	GiveItem2Character(pchar, sGive);
	ChangeContrabandRelation(pchar, 5);
	DeleteAttribute(pchar, "SmugW");
	AddQuestRecord("SmugWeapon", "2");
	CloseQuestHeader("SmugWeapon");
}
