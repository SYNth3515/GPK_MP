// mod "estates": houses and businesses of the towns (store, shipyard, usurer, tavern, port office, brothel), factories,
// ship orders, the own house (sleep, chests, Isabella, retirement). Main segment (included by seadogs.c).
// Dialogs: no base dialog file is replaced. At evntDialogStart a second "DialogEvent" handler (Est_DlgEv) is added
// after the base ProcessDialogEvent: it fills our nodes ("ModEst_*", unknown to the base switch), tweaks some base
// nodes of an owner and adds the entry link (l97/l98/l96) to the menu nodes.
// Data: pchar.Estates.B.<City>_<role> (role store/shipyard/usurer/tavern/portman/brothel/factory),
//       pchar.Estates.H.<City> (house), pchar.Estates.Ord.<City> (map/idol order), pchar.Estates.Ship (ship order),
//       pchar.Estates.Loan (interest free loan).

object EstDlg;

// ================================================================== lists (filled by estates_make.py)
string Est_MapList()   { return "map_normal,map_bermudas,map_jam,map_cayman,map_barbados,map_TORTUGA,map_Curacao,map_martiniqua,map_dominica,map_trinidad,map_puerto,map_cuba,map_Pearl,map_hisp,map_nevis,map_beliz,map_guad,map_santa,map_antigua,map_terks,map_sm,map_maine_1,map_maine_2,map_panama,map_maracaibo,map_cumana"; }
string Est_IdolList()  { return "indian1,indian2,indian3,indian4,indian5,indian6,indian7,indian8,indian9,indian11,indian10,indian12,indian13,indian14,indian15,indian16,indian17,indian18,indian19,indian20,indian21,indian22"; }
string Est_TotemList() { return "Totem_1,Totem_2,Totem_3,Totem_4,Totem_5,Totem_6,Totem_7,Totem_8,Totem_9,Totem_10,Totem_11,Totem_12,Totem_13,Totem_14,Totem_15"; }
string Est_FactGoods() { return "13,11,12,10,16,15,18,19,20,21,24,23,26,28,14,9"; }

int Est_ListCount(string sList)
{
	string sL = sList;
	int c = 1;
	int k, p;
	if (sL == "") return 0;
	for (k = 0; k < 300; k++)
	{
		p = findsubstr(sL, ",", 0);
		if (p < 0) break;
		c++;
		sL = strcut(sL, p + 1, strlen(sL) - 1);
	}
	return c;
}

string Est_ListItem(string sList, int n)
{
	string sL = sList;
	int k, p;
	for (k = 0; k < n; k++)
	{
		p = findsubstr(sL, ",", 0);
		if (p < 0) return "";
		sL = strcut(sL, p + 1, strlen(sL) - 1);
	}
	p = findsubstr(sL, ",", 0);
	if (p < 0) return sL;
	if (p == 0) return "";
	return strcut(sL, 0, p - 1);
}

// ================================================================== business data
string Est_RoleName(string sR)
{
	if (sR == "store") return "Магазин";
	if (sR == "shipyard") return "Верфь";
	if (sR == "usurer") return "Ростовщическая контора";
	if (sR == "tavern") return "Таверна";
	if (sR == "portman") return "Портовое управление";
	if (sR == "brothel") return "Бордель";
	if (sR == "factory") return "Фактория";
	if (sR == "house") return "Дом";
	return sR;
}

int Est_BasePrice(string sR)
{
	if (sR == "store") return 400000;
	if (sR == "shipyard") return 650000;
	if (sR == "usurer") return 500000;
	if (sR == "tavern") return 220000;
	if (sR == "portman") return 320000;
	if (sR == "brothel") return 280000;
	if (sR == "factory") return 180000;
	return 100000;
}

int Est_Monthly(string sR)
{
	if (sR == "store") return 15000;
	if (sR == "shipyard") return 22000;
	if (sR == "usurer") return 18000;
	if (sR == "tavern") return 9000;
	if (sR == "portman") return 11000;
	if (sR == "brothel") return 12000;
	return 0;
}

string Est_CityName(string sC)
{
	return XI_ConvertString("Colony" + sC);
}

bool Est_Owned(string sC, string sR)
{
	return CheckAttribute(pchar, "Estates.B." + sC + "_" + sR);
}

int Est_CityNation(string sC)
{
	int iCol = FindColony(sC);
	if (iCol < 0) return PIRATE;
	return sti(Colonies[iCol].nation);
}

bool Est_CityHostile(string sC)
{
	int iCol = FindColony(sC);
	if (iCol < 0) return false;
	if (sti(Colonies[iCol].nation) == PIRATE) return false;		// s86b (user): pirate towns sell to the hero of any nation
	if (GetNationRelation2MainCharacter(sti(Colonies[iCol].nation)) == RELATION_ENEMY) return true;
	return false;
}

// the price of a business / house / factory: nation relation, nation reputation and the reputation of the hero
float Est_PriceMul(string sC)
{
	float f = 1.0;
	int iNat = Est_CityNation(sC);
	int iRel = GetNationRelation2MainCharacter(iNat);
	if (iRel == RELATION_FRIEND) f = f * 0.85;
	if (iRel == RELATION_ENEMY && iNat != PIRATE) f = f * 1.5;
	int iNR = ChangeCharacterNationReputation(pchar, iNat, 0);
	if (iNR > 60) iNR = 60;
	if (iNR < -60) iNR = -60;
	f = f * (1.0 - makefloat(iNR) / 200.0);
	int iRep = 50;
	if (CheckAttribute(pchar, "reputation")) iRep = sti(pchar.reputation);
	f = f * (1.3 - makefloat(iRep) / 200.0);
	if (f < 0.5) f = 0.5;
	return f;
}

int Est_Price(string sR, string sC)
{
	return makeint(makefloat(Est_BasePrice(sR)) * Est_PriceMul(sC) / 1000.0) * 1000;
}

int Est_Count()
{
	if (!CheckAttribute(pchar, "Estates.B")) return 0;
	aref arB;
	makearef(arB, pchar.Estates.B);
	return GetAttributesNum(arB);
}

int Est_BankTotal()
{
	if (!CheckAttribute(pchar, "Estates.B")) return 0;
	aref arB, arE;
	int i, n, s;
	makearef(arB, pchar.Estates.B);
	n = GetAttributesNum(arB);
	s = 0;
	for (i = 0; i < n; i++)
	{
		arE = GetAttributeN(arB, i);
		if (CheckAttribute(arE, "Bank")) s = s + sti(arE.Bank);
	}
	return s;
}

void Est_AddBusiness(string sC, string sR, int iPrice)
{
	string sK = sC + "_" + sR;
	pchar.Estates.B.(sK).City = sC;
	pchar.Estates.B.(sK).Role = sR;
	pchar.Estates.B.(sK).Price = iPrice;
	pchar.Estates.B.(sK).Bank = 0;
	pchar.Estates.B.(sK).Total = 0;
	pchar.Estates.B.(sK).Bought = GetQuestBookDataDigit();
	SaveCurrentQuestDateParam("Estates.B." + sK + ".Upd");
	AddQuestRecord("EstBiz", "1");
	AddQuestUserData("EstBiz", "sBiz", Est_RoleName(sR));
	AddQuestUserData("EstBiz", "sCity", Est_CityName(sC));
	AddQuestUserData("EstBiz", "sMoney", FindRussianMoneyString(iPrice));
}

// ================================================================== factory
float Est_FactMul(string sC, int iG)
{
	string sK = sC + "_factory";
	if (!CheckAttribute(pchar, "Estates.B." + sK + ".Good")) return 1.0;
	if (sti(pchar.Estates.B.(sK).Good) != iG) return 1.0;
	int iD = GetQuestPastDayParam("Estates.B." + sK + ".Start");
	float f = 1.0 - 0.07 * makefloat(iD) / 30.0;
	if (f < 0.4) f = 0.4;
	return f;
}

string Est_FactStage(float f)
{
	if (f > 0.85) return "в колонии его мало, цены высокие";
	if (f > 0.6) return "колония насыщается, цены обычные";
	return "товара в колонии с избытком, цены низкие";
}

int Est_FactQtyDay(int iG)
{
	int iCost = sti(Goods[iG].Cost);
	if (iCost < 1) iCost = 1;
	int q = 600 / iCost;
	if (q < 1) q = 1;
	return q;
}

void Est_StorageOn(string sC)
{
	int iT = GetCharacterIndex(sC + "_trader");
	if (iT < 0) return;
	ref rT = &Characters[iT];
	if (CheckAttribute(rT, "Storage.Activate")) { rT.Storage.MoneyForStorage = 0; return; }
	rT.Storage = true;
	rT.Storage.Activate = true;
	rT.Storage.MoneyForStorage = 0;
	DeleteAttribute(rT, "Storage.NoActivate");
	SaveCurrentNpcQuestDateParam(rT, "Storage.Date");
}

int Est_FactoryDays(aref arE, int iDays)
{
	int iG = sti(arE.Good);
	int iQ = Est_FactQtyDay(iG) * iDays;
	if (sti(arE.Keep) == 1)
	{
		int iCol = FindColony(arE.City);
		if (iCol < 0) return 0;
		Est_StorageOn(arE.City);
		AddStorageGoods(&Stores[sti(Colonies[iCol].StoreNum)], iG, iQ);
		arE.Stock = sti(arE.Stock) + iQ;
		return 0;
	}
	float fP = makefloat(sti(Goods[iG].Cost)) * Est_FactMul(arE.City, iG) * 0.75;
	return makeint(fP * makefloat(iQ));
}

// ================================================================== income (lazy, by the days since the last update)
void Est_Update()
{
	if (!CheckAttribute(pchar, "Estates.B")) return;
	aref arB, arE;
	int i, n, iDays, iInc;
	string sK, sR;
	makearef(arB, pchar.Estates.B);
	n = GetAttributesNum(arB);
	for (i = 0; i < n; i++)
	{
		arE = GetAttributeN(arB, i);
		sK = GetAttributeName(arE);
		iDays = GetQuestPastDayParam("Estates.B." + sK + ".Upd");
		if (iDays <= 0) continue;
		SaveCurrentQuestDateParam("Estates.B." + sK + ".Upd");
		sR = arE.Role;
		if (sR == "factory")
		{
			iInc = Est_FactoryDays(arE, iDays);
		}
		else
		{
			iInc = makeint(makefloat(Est_Monthly(sR)) * makefloat(iDays) / 30.0);
			iInc = iInc * (80 + rand(40)) / 100;
		}
		if (Est_CityHostile(arE.City)) iInc = 0;		// the colony is at war with us: the manager keeps the money
		arE.Bank = sti(arE.Bank) + iInc;
		arE.Total = sti(arE.Total) + iInc;
	}
	Est_LoanCheck();
}

// takes all the money of the banks; returns the sum
int Est_TakeAll()
{
	Est_Update();
	if (!CheckAttribute(pchar, "Estates.B")) return 0;
	aref arB, arE;
	int i, n, s;
	makearef(arB, pchar.Estates.B);
	n = GetAttributesNum(arB);
	s = 0;
	for (i = 0; i < n; i++)
	{
		arE = GetAttributeN(arB, i);
		s = s + sti(arE.Bank);
		arE.Bank = 0;
	}
	if (s > 0) AddMoneyToCharacter(pchar, s);
	return s;
}

// ================================================================== interest free loan of an own usurer
void Est_LoanCheck()
{
	if (!CheckAttribute(pchar, "Estates.Loan.Sum")) return;
	int iDays = GetQuestPastDayParam("Estates.Loan.Date");
	if (iDays < sti(pchar.Estates.Loan.Days)) return;
	int iDebt = sti(pchar.Estates.Loan.Sum);
	aref arB, arE;
	int i, n, t;
	makearef(arB, pchar.Estates.B);
	n = GetAttributesNum(arB);
	for (i = 0; i < n; i++)
	{
		if (iDebt <= 0) break;
		arE = GetAttributeN(arB, i);
		t = sti(arE.Bank);
		if (t > iDebt) t = iDebt;
		arE.Bank = sti(arE.Bank) - t;
		iDebt = iDebt - t;
	}
	if (iDebt != sti(pchar.Estates.Loan.Sum))
	{
		Log_Info("Срок беспроцентной ссуды вышел: долг удержан из доходов предприятий.");
	}
	if (iDebt <= 0)
	{
		DeleteAttribute(pchar, "Estates.Loan");
		AddQuestRecord("EstLoan", "3");
		CloseQuestHeader("EstLoan");
		return;
	}
	pchar.Estates.Loan.Sum = iDebt;
}

// ================================================================== prices (called by the patched base functions)
float Est_GoodsMul(ref rStore, int iG, int iPT, ref rChr, int iTT)
{
	if (!CheckAttribute(pchar, "Estates.B")) return 1.0;
	if (!CheckAttribute(rStore, "Colony")) return 1.0;
	string sC = rStore.Colony;
	float f = Est_FactMul(sC, iG);
	if (!CheckAttribute(rChr, "index")) return f;
	if (sti(rChr.index) != GetMainCharacterIndex()) return f;
	if (iPT != PRICE_TYPE_BUY) return f;
	if (iTT == TRADE_TYPE_CANNONS)
	{
		if (Est_Owned(sC, "shipyard")) f = f * 0.75;
	}
	else
	{
		if (Est_Owned(sC, "store")) f = f * 0.85;
	}
	return f;
}

bool Est_OwnedBy(ref rNpc, string sR)
{
	if (!CheckAttribute(pchar, "Estates.B")) return false;
	if (!CheckAttribute(rNpc, "City")) return false;
	return Est_Owned(rNpc.City, sR);
}

// ================================================================== dialog hook
string Est_Role(ref rCh)
{
	if (sti(rCh.index) == GetMainCharacterIndex())
	{
		if (dialogSelf) return "self";
		return "";
	}
	string sC = "";
	if (CheckAttribute(rCh, "City")) sC = rCh.City;
	if (sC != "")
	{
		if (rCh.id == sC + "_trader") return "store";
		if (rCh.id == sC + "_shipyarder") return "shipyard";
		if (rCh.id == sC + "_usurer") return "usurer";
		if (rCh.id == sC + "_tavernkeeper") return "tavern";
		if (rCh.id == sC + "_PortMan") return "portman";
		if (rCh.id == sC + "_Hostess") return "brothel";
		if (rCh.id == sC + "_Mayor") return "mayor";
	}
	if (CheckAttribute(rCh, "treasurer"))
	{
		if (sti(rCh.treasurer) == 1) return "treasurer";
	}
	return "";
}

void Est_DlgStart()
{
	DelEventHandler("DialogEvent", "Est_DlgEv");
	DeleteAttribute(&EstDlg, "");
	if (!dialogRun) return;
	if (iDlgCoopW >= 0) return;		// the remote dialog of a coop player
	if (bNetActive) return;
	string sR = Est_Role(CharacterRef);
	if (sR == "") return;
	EstDlg.role = sR;
	EstDlg.city = "";
	if (CheckAttribute(CharacterRef, "City")) EstDlg.city = CharacterRef.City;
	EstDlg.start = Dialog.CurrentNode;
	if (sR == "brothel")
	{
		if (Est_Owned(EstDlg.city, "brothel")) Est_FreeGirls(EstDlg.city);
	}
	SetEventHandler("DialogEvent", "Est_DlgEv", 0);
	Est_Decorate();
}

void Est_DlgEnd()
{
	DelEventHandler("DialogEvent", "Est_DlgEv");
}

void Est_DlgEv()
{
	if (!dialogRun) return;
	if (!CheckAttribute(&EstDlg, "role")) return;
	string sN = Dialog.CurrentNode;
	if (findsubstr(sN, "ModEst_", 0) == 0)
	{
		Est_Node(sN);
		return;
	}
	Est_Tweak(sN);
	Est_Decorate();
}

bool Est_IsMenu(string sN)
{
	if (sN == EstDlg.start) return true;
	if (sN == "First time" || sN == "Second time" || sN == "node_1" || sN == "node_2") return true;
	if (sN == "Meeting" || sN == "hired" || sN == "TalkSelf_Main") return true;
	return false;
}

void Est_L(string sL, string sT, string sGo)
{
	Dialog.Links.(sL) = sT;
	Dialog.Links.(sL).go = sGo;
}

void Est_Decorate()
{
	string sN = Dialog.CurrentNode;
	if (!Est_IsMenu(sN)) return;
	string sR = EstDlg.role;
	string sC = EstDlg.city;
	if (sR == "self")
	{
		if (Est_HouseHere() != "") Est_L("l97", "Я дома... Чем бы заняться?", "ModEst_home");
		return;
	}
	if (sR == "mayor")
	{
		if (!CheckAttribute(pchar, "Estates.H." + sC) && sti(CharacterRef.nation) != PIRATE)
		{
			Est_L("l97", "Я хотел" + GetSexPhrase("", "а") + " бы купить дом в вашем городе.", "ModEst_hbuy");
		}
		return;
	}
	if (sR == "treasurer")
	{
		if (Est_Count() > 0) Est_L("l97", "Доложи о доходах моих предприятий.", "ModEst_treas");
		return;
	}
	if (Est_Owned(sC, sR))
	{
		Est_L("l97", "Поговорим о делах моего предприятия.", "ModEst_own");
	}
	else
	{
		if (sti(CharacterRef.nation) != PIRATE || sR == "tavern" || sR == "brothel" || sR == "store")
		{
			Est_L("l97", "Не продадите ли вы мне своё дело?", "ModEst_buy");
		}
	}
	if (sR == "usurer" && Est_Count() > 0)
	{
		Est_L("l98", "Я хочу получить доход со своих предприятий.", "ModEst_collect");
	}
	if (sR == "store")
	{
		if (Est_Owned(sC, "factory")) Est_L("l96", "Как дела на моей фактории?", "ModEst_fact");
		else Est_L("l96", "Говорят, вы знаете людей, готовых продать землю под факторию?", "ModEst_fbuy");
	}
}

void Est_Back()
{
	DeleteAttribute(&Dialog, "Links");
	Dialog.CurrentNode = EstDlg.start;
	ProcessDialogEvent();
	Est_Decorate();
}

void Est_Exit()
{
	DeleteAttribute(&Dialog, "Links");
	Dialog.CurrentNode = "exit";
	ProcessDialogEvent();
	if (dialogRun) DialogExit();
}

// base nodes of an owner
void Est_Tweak(string sN)
{
	string sR = EstDlg.role;
	string sC = EstDlg.city;
	if (sR == "tavern" && Est_Owned(sC, "tavern"))
	{
		if (sN == "room_day" || sN == "room_day_next" || sN == "room_night")
		{
			Dialog.Text = "Для хозяина комната всегда готова. И, разумеется, бесплатно.";
			if (sN == "room_night") Est_L("l1", "Отлично, пойду отдохну до вечера.", "ModEst_roomn");
			else Est_L("l1", "Отлично, пойду высплюсь.", "ModEst_roomd");
		}
		if (sN == "rumours_tavern" && CheckAttribute(&Dialog, "Links.l2.go"))
		{
			if (Dialog.Links.l2.go == "rumours_tavern_yes" || Dialog.Links.l2.go == "rumours_tavern_no")
			{
				Dialog.Text = "Для хозяина — бесплатно, само собой. Слушайте...";
				Est_L("l2", "Рассказывай.", "ModEst_rum");
			}
		}
		return;
	}
	if (sR == "brothel" && Est_Owned(sC, "brothel"))
	{
		if (sN == "Hostess_NotChoice" && CheckAttribute(&Dialog, "Links.l2") && CheckAttribute(CharacterRef, "quest.choiceIdx"))
		{
			Dialog.Text = "Для хозяина заведения — лучшее и за счёт заведения! Сейчас свободна " + GetFullName(&Characters[sti(CharacterRef.quest.choiceIdx)]) + ". Согласен?";
		}
		if (sN == "ForCrew")
		{
			Dialog.Text = "Команду хозяина мои девочки обслужат за счёт заведения. Ребята будут довольны!";
			Est_L("l1", "Отлично, зови ребят.", "ModEst_crewp");
		}
		return;
	}
	if (sR == "usurer" && Est_Owned(sC, "usurer"))
	{
		if (sN == "loan" && !CheckAttribute(&Dialog, "Links.l2") && sti(CharacterRef.nation) != PIRATE)
		{
			DeleteAttribute(&Dialog, "Links");
			Dialog.Text = "Хозяину — всегда пожалуйста, на что мне ваша репутация? Какая сумма вам необходима?";
			Est_L("l1", "Совсем небольшая.", "small");
			Est_L("l2", "Весьма значительная.", "Medium");
			Est_L("l3", "Чем больше, тем лучше.", "Large");
		}
		if (sN == "small" || sN == "Medium" || sN == "Large")
		{
			if (CheckAttribute(pchar, "Quest.Loans." + sC + ".Interest"))
			{
				int iI = sti(pchar.Quest.Loans.(sC).Interest) / 2;
				if (iI < 1) iI = 1;
				pchar.Quest.Loans.(sC).Interest = iI;
			}
		}
		return;
	}
}

void Est_FreeGirls(string sC)
{
	int i;
	string sLoc = sC + "_Brothel";
	for (i = 1; i < MAX_CHARACTERS; i++)
	{
		if (!CheckAttribute(&Characters[i], "quest.price")) continue;
		if (!CheckAttribute(&Characters[i], "location")) continue;
		if (Characters[i].location != sLoc) continue;
		Characters[i].quest.price = 0;
	}
}

// ================================================================== our nodes
void Est_Node(string sN)
{
	DeleteAttribute(&Dialog, "Links");
	string sR = EstDlg.role;
	string sC = EstDlg.city;
	string sArg = "";
	int p = findsubstr(sN, "#", 0);
	string sBase = sN;
	if (p > 0)
	{
		sArg = strcut(sN, p + 1, strlen(sN) - 1);
		sBase = strcut(sN, 0, p - 1);
	}
	if (sBase == "ModEst_back") { Est_Back(); return; }
	if (sBase == "ModEst_exit") { Est_Exit(); return; }
	if (sBase == "ModEst_buy") { Est_NBuy(sR, sC); return; }
	if (sBase == "ModEst_buyok") { Est_NBuyOk(sR, sC); return; }
	if (sBase == "ModEst_own") { Est_NOwn(sR, sC); return; }
	if (sBase == "ModEst_take")
	{
		if (sArg != "") Est_NTake(sArg, sC);
		else Est_NTake(sR, sC);
		return;
	}
	if (sBase == "ModEst_collect") { Est_NCollect(); return; }
	if (sBase == "ModEst_treas") { Est_NTreas(); return; }
	if (sBase == "ModEst_roomd") { Est_NRoom("wait_day"); return; }
	if (sBase == "ModEst_roomn") { Est_NRoom("wait_night"); return; }
	if (sBase == "ModEst_rum") { Est_NRumours(); return; }
	if (sBase == "ModEst_crewp") { Est_NCrewParty(); return; }
	if (sBase == "ModEst_rest") { Est_NRest(sC); return; }
	if (sBase == "ModEst_stor") { Est_NStorage(sC); return; }
	if (sBase == "ModEst_ord") { Est_NOrder(sC, sArg); return; }
	if (sBase == "ModEst_ordi") { Est_NOrderItem(sC, sArg); return; }
	if (sBase == "ModEst_ordok") { Est_NOrderOk(sC); return; }
	if (sBase == "ModEst_ordchk") { Est_NOrderCheck(sC); return; }
	if (sBase == "ModEst_fbuy") { Est_NFactBuy(sC); return; }
	if (sBase == "ModEst_fbuyok") { Est_NFactBuyOk(sC); return; }
	if (sBase == "ModEst_fact") { Est_NFact(sC); return; }
	if (sBase == "ModEst_fgood") { Est_NFactGood(sC, sArg); return; }
	if (sBase == "ModEst_fkeep") { Est_NFactKeep(sC, sArg); return; }
	if (sBase == "ModEst_floan") { Est_NLoan(sC); return; }
	if (sBase == "ModEst_flok") { Est_NLoanOk(sC); return; }
	if (sBase == "ModEst_fret") { Est_NLoanRet(); return; }
	if (sBase == "ModEst_sy") { Est_NShipCls(); return; }
	if (sBase == "ModEst_sycls") { Est_NShipList(sArg); return; }
	if (sBase == "ModEst_syt") { Est_NShipType(sC, sArg); return; }
	if (sBase == "ModEst_syok") { Est_NShipOk(sC, sArg); return; }
	if (sBase == "ModEst_syst") { Est_NShipState(sC); return; }
	if (sBase == "ModEst_symat") { Est_NShipMat(sC); return; }
	if (sBase == "ModEst_sytake") { Est_NShipTake(sC); return; }
	if (sBase == "ModEst_hbuy") { Est_NHouseBuy(sC); return; }
	if (sBase == "ModEst_hbuyok") { Est_NHouseBuyOk(sC); return; }
	if (sBase == "ModEst_hbuy2") { Est_NHouseBuy2(); return; }
	if (sBase == "ModEst_home") { Est_NHome(); return; }
	if (sBase == "ModEst_sleep") { Est_NSleep(sArg); return; }
	if (sBase == "ModEst_isa") { Est_NIsabella(); return; }
	if (sBase == "ModEst_ret1") { Est_NRetire1(); return; }
	if (sBase == "ModEst_ret2") { Est_NRetire2(); return; }
	if (sBase == "ModEst_ret3") { Est_NRetire3(); return; }
	Est_Back();
}

string Est_BuyText(string sR)
{
	if (sR == "store") return "Продать мой магазин? Хм... Дела идут неплохо, но за хорошие деньги — почему бы и нет. Я останусь управляющим, а прибыль будет вашей.";
	if (sR == "shipyard") return "Верфь — дело всей моей жизни... Но годы берут своё. Если заплатите как следует, я буду строить корабли уже для вас и под вашим именем.";
	if (sR == "usurer") return "Вы хотите стать хозяином моей конторы? Деньги к деньгам... Что ж, я назову цену, а сам останусь при деле — вести счета.";
	if (sR == "tavern") return "Таверну? Ха! Пьяницы, драки, вечный долг пивоварам... Хотя доход стабильный. За хорошую сумму — она ваша, а я буду наливать.";
	if (sR == "portman") return "Портовое управление выкупили у короны ещё при моём предшественнике. Если готовы выложить солидную сумму — я уступлю права, а сам останусь служить.";
	if (sR == "brothel") return "Моё заведение? Девочки, клиенты, связи... Это стоит дорого, дорог" + GetSexPhrase("ой", "уша") + ". Но если сойдёмся в цене — я останусь хозяйкой зала, а прибыль будет твоей.";
	return "";
}

string Est_BonusText(string sR)
{
	if (sR == "store") return "Хозяину — скидка на товары, бесплатный склад и мои связи: смогу достать карты и редкие индейские идолы.";
	if (sR == "shipyard") return "Хозяину — бесплатный ремонт, скидка на пушки и корабли, а ещё я смогу построить вам корабль на заказ — лучше любого серийного.";
	if (sR == "usurer") return "Хозяину — ссуды под половину обычного процента, беспроцентная ссуда на срок и никаких вопросов о репутации.";
	if (sR == "tavern") return "Хозяину — бесплатная комната, бесплатные слухи и отдых для команды за счёт заведения.";
	if (sR == "portman") return "Хозяину — бесплатная стоянка кораблей в порту.";
	if (sR == "brothel") return "Хозяину — девочки бесплатно, и для команды тоже.";
	return "";
}

void Est_NBuy(string sR, string sC)
{
	if (Est_CityHostile(sC))
	{
		Dialog.Text = "Продать дело врагу нашей нации? Да меня повесят на площади! Нет уж.";
		Est_L("l1", "Жаль.", "ModEst_back");
		return;
	}
	int iP = Est_Price(sR, sC);
	EstDlg.price = iP;
	Dialog.Text = Est_BuyText(sR) + "\n" + Est_BonusText(sR) + "\nЦена — " + FindRussianMoneyString(iP) + ". Доход — около " + FindRussianMoneyString(Est_Monthly(sR)) + " в месяц, забирать его можно здесь, у любого ростовщика или через вашего казначея.";
	if (sti(pchar.money) >= iP) Est_L("l1", "По рукам. Вот деньги.", "ModEst_buyok");
	Est_L("l2", "Мне надо подумать.", "ModEst_back");
}

void Est_NBuyOk(string sR, string sC)
{
	int iP = sti(EstDlg.price);
	if (sti(pchar.money) < iP) { Est_Back(); return; }
	AddMoneyToCharacter(pchar, 0 - iP);
	Est_AddBusiness(sC, sR, iP);
	if (sR == "store") Est_StorageOn(sC);
	Dialog.Text = "Поздравляю, теперь это ваше предприятие. Я буду вести дела как прежде, а доход копить для вас.";
	Est_L("l1", "Отлично.", "ModEst_own");
}

void Est_NOwn(string sR, string sC)
{
	Est_Update();
	string sK = sC + "_" + sR;
	if (!CheckAttribute(pchar, "Estates.B." + sK)) { Est_Back(); return; }
	int iBank = sti(pchar.Estates.B.(sK).Bank);
	string sT = "Дела идут исправно. Накоплено для вас: " + FindRussianMoneyString(iBank) + ". Всего предприятие принесло " + FindRussianMoneyString(sti(pchar.Estates.B.(sK).Total)) + ".";
	if (iBank > 0) Est_L("l1", "Я заберу накопленное.", "ModEst_take");
	if (sR == "store")
	{
		Est_StorageOn(sC);
		sT = sT + "\nСклад для вас открыт и бесплатен.";
		Est_L("l5", "Проводи меня на склад.", "ModEst_stor");
		if (CheckAttribute(pchar, "Estates.Ord." + sC)) Est_L("l2", "Как там мой заказ?", "ModEst_ordchk");
		else
		{
			Est_L("l2", "Можешь достать мне карту?", "ModEst_ord#map:0");
			Est_L("l3", "Мне нужен редкий индейский идол.", "ModEst_ord#idol:0");
			Est_L("l4", "Мне нужен индейский тотем.", "ModEst_ord#totem:0");
		}
	}
	if (sR == "shipyard")
	{
		if (CheckAttribute(pchar, "Estates.Ship")) Est_L("l2", "Насчёт моего заказа на корабль...", "ModEst_syst");
		else Est_L("l2", "Я хочу заказать постройку корабля.", "ModEst_sy");
	}
	if (sR == "tavern") Est_L("l2", "Устроим отдых моей команде.", "ModEst_rest");
	if (sR == "usurer")
	{
		if (CheckAttribute(pchar, "Estates.Loan.Sum"))
		{
			sT = sT + "\nЗа вами беспроцентная ссуда: " + FindRussianMoneyString(sti(pchar.Estates.Loan.Sum)) + ".";
			Est_L("l2", "Я хочу вернуть ссуду.", "ModEst_fret");
		}
		else Est_L("l2", "Мне нужна беспроцентная ссуда.", "ModEst_floan");
	}
	Dialog.Text = sT;
	Est_L("l9", "Продолжай в том же духе.", "ModEst_back");
}

void Est_NTake(string sR, string sC)
{
	string sK = sC + "_" + sR;
	int iBank = sti(pchar.Estates.B.(sK).Bank);
	pchar.Estates.B.(sK).Bank = 0;
	if (iBank > 0) AddMoneyToCharacter(pchar, iBank);
	Dialog.Text = "Вот, всё до последней монеты: " + FindRussianMoneyString(iBank) + ".";
	if (sR == "factory") Est_L("l1", "Благодарю.", "ModEst_fact");
	else Est_L("l1", "Благодарю.", "ModEst_own");
}

void Est_NCollect()
{
	int s = Est_TakeAll();
	if (s > 0) Dialog.Text = "Ваши управляющие исправно присылают деньги через нашу контору. Вот ваш доход: " + FindRussianMoneyString(s) + ".";
	else Dialog.Text = "Пока для вас ничего не поступало.";
	Est_L("l1", "Хорошо.", "ModEst_back");
}

void Est_NTreas()
{
	Est_Update();
	aref arB, arE;
	int i, n;
	string sT = "Вот отчёт, капитан:";
	makearef(arB, pchar.Estates.B);
	n = GetAttributesNum(arB);
	for (i = 0; i < n; i++)
	{
		arE = GetAttributeN(arB, i);
		sT = sT + "\n" + Est_RoleName(arE.Role) + ", " + Est_CityName(arE.City) + ": " + FindRussianMoneyString(sti(arE.Bank));
	}
	sT = sT + "\nВсего к получению: " + FindRussianMoneyString(Est_BankTotal()) + ". Я могу забрать деньги у управляющих по векселям.";
	Dialog.Text = sT;
	if (Est_BankTotal() > 0) Est_L("l1", "Забери и передай мне.", "ModEst_collect");
	Est_L("l2", "Хорошо, свободен.", "ModEst_back");
}

void Est_NRoom(string sWhen)
{
	Est_Exit();
	AddDialogExitQuest("sleep_in_tavern");
	TavernWaitDate(sWhen);
}

void Est_NRumours()
{
	int iM = sti(pchar.money);
	pchar.money = iM + 1000;
	Dialog.CurrentNode = "rumours_tavern_yes";
	ProcessDialogEvent();
	if (sti(pchar.money) > iM) pchar.money = iM;
}

void Est_NCrewParty()
{
	if (GetCrewQuantity(pchar) > 0)
	{
		AddCrewMorale(pchar, 10);
		LAi_Fade("", "");
		AddTimeToCurrent(5 + rand(1), rand(30));
	}
	Est_Exit();
}

void Est_NRest(string sC)
{
	string sP = "Estates.B." + sC + "_tavern.Rest";
	if (CheckAttribute(pchar, sP + ".control_day"))
	{
		if (GetQuestPastDayParam(sP) < 1)
		{
			Dialog.Text = "Ребята ещё не отошли от прошлой гулянки, капитан. Дайте им хотя бы день.";
			Est_L("l1", "Ладно.", "ModEst_own");
			return;
		}
	}
	if (GetCrewQuantity(pchar) <= 0)
	{
		Dialog.Text = "А кому гулять-то? Команды у вас нет.";
		Est_L("l1", "И то верно.", "ModEst_own");
		return;
	}
	SaveCurrentQuestDateParam(sP);
	AddCrewMorale(pchar, 15);
	int iNew = 0;
	int iFree = 0;
	if (rand(100) < 45)
	{
		iNew = 3 + rand(12);
		iFree = GetMaxCrewQuantity(pchar) - GetCrewQuantity(pchar);
		if (iNew > iFree) iNew = iFree;
		if (iNew > 0) SetCrewQuantity(pchar, GetCrewQuantity(pchar) + iNew);
	}
	LAi_Fade("", "");
	AddTimeToCurrent(6, rand(30));
	if (iNew > 0)
	{
		Dialog.Text = "Ну и гулянка была! Ром рекой, песни до утра... Боевой дух команды поднялся, а " + iNew + " местных парней так прониклись, что попросились к вам в команду. Бесплатно, разумеется.";
	}
	else
	{
		Dialog.Text = "Ну и гулянка была! Ром рекой, песни до утра... Боевой дух команды заметно поднялся. И всё за счёт заведения.";
	}
	Est_L("l1", "Отлично.", "ModEst_own");
}

void Est_NStorage(string sC)
{
	Est_StorageOn(sC);
	int iCol = FindColony(sC);
	Est_Exit();
	if (iCol >= 0) LaunchStorage(sti(Colonies[iCol].StoreNum));
}

// ---------------------------------------------------------------- map / idol / totem orders of an own store: the hero picks the item
// node args: ModEst_ord#<kind>:<page> (list), ModEst_ordi#<kind>:<n> (one item of the list)
string Est_OrdList(string sKind)
{
	if (sKind == "idol") return Est_IdolList();
	if (sKind == "totem") return Est_TotemList();
	return Est_MapList();
}

string Est_OrdName(string sItm)
{
	int t = FindItem(sItm);
	if (t < 0) return sItm;
	return GetConvertStr(Items[t].name, "ItemsDescribe.txt");
}

int Est_OrdPrice(string sC, string sKind, string sItm)
{
	int iBase = 12000;
	if (sKind == "idol") iBase = 40000;
	if (sKind == "totem") iBase = 70000;
	int t = FindItem(sItm);
	int iPrice = iBase;
	if (t >= 0) iPrice = iBase + sti(Items[t].price) * 3;
	return makeint(makefloat(iPrice) * Est_PriceMul(sC) / 100.0) * 100;
}

void Est_NOrder(string sC, string sArg)
{
	string sKind = sArg;
	int iPage = 0;
	int p = findsubstr(sArg, ":", 0);
	if (p > 0)
	{
		sKind = strcut(sArg, 0, p - 1);
		iPage = sti(strcut(sArg, p + 1, strlen(sArg) - 1));
	}
	string sList = Est_OrdList(sKind);
	int n = Est_ListCount(sList);
	if (n <= 0) { Est_Back(); return; }
	int k, c;
	string sItm, sL;
	c = 0;
	for (k = iPage * 8; k < n && k < iPage * 8 + 8; k++)
	{
		sItm = Est_ListItem(sList, k);
		c++;
		sL = "l" + c;
		Est_L(sL, Est_OrdName(sItm) + " - " + FindRussianMoneyString(Est_OrdPrice(sC, sKind, sItm)), "ModEst_ordi#" + sKind + ":" + k);
	}
	if (n > iPage * 8 + 8) Est_L("l20", "Что ещё есть?", "ModEst_ord#" + sKind + ":" + (iPage + 1));
	if (iPage > 0) Est_L("l21", "Вернёмся к началу списка.", "ModEst_ord#" + sKind + ":0");
	Est_L("l22", "Не сейчас.", "ModEst_own");
	if (sKind == "map") Dialog.Text = "Карты? Найдутся. Какая нужна?";
	if (sKind == "idol") Dialog.Text = "Идолы... Знаю пару людей, что торгуют с индейцами. Какой именно ищете?";
	if (sKind == "totem") Dialog.Text = "Тотемы - редкость, но спросить можно. Какой вам нужен?";
}

void Est_NOrderItem(string sC, string sArg)
{
	int p = findsubstr(sArg, ":", 0);
	if (p <= 0) { Est_Back(); return; }
	string sKind = strcut(sArg, 0, p - 1);
	int k = sti(strcut(sArg, p + 1, strlen(sArg) - 1));
	string sItm = Est_ListItem(Est_OrdList(sKind), k);
	if (sItm == "") { Est_Back(); return; }
	int iDays = 5 + rand(20);
	if (sKind == "idol") iDays = 7 + rand(140);
	if (sKind == "totem") iDays = 14 + rand(170);
	int iPrice = Est_OrdPrice(sC, sKind, sItm);
	EstDlg.ordItem = sItm;
	EstDlg.ordPrice = iPrice;
	EstDlg.ordDays = iDays;
	string sT = Est_OrdName(sItm) + "? Можно попробовать. Стоить будет " + FindRussianMoneyString(iPrice) + ".";
	if (sKind == "map") sT = sT + " Карты ищутся быстро - думаю, дней за " + iDays + ".";
	else sT = sT + " Только вот поиск таких вещиц - дело тёмное: может, через неделю привезут, а может, и через полгода.";
	Dialog.Text = sT;
	if (sti(pchar.money) >= iPrice) Est_L("l1", "Заказываю. Вот деньги.", "ModEst_ordok");
	Est_L("l2", "Покажи другие.", "ModEst_ord#" + sKind + ":" + (k / 8));
	Est_L("l3", "Не сейчас.", "ModEst_own");
}

void Est_NOrderOk(string sC)
{
	int iPrice = sti(EstDlg.ordPrice);
	if (sti(pchar.money) < iPrice) { Est_Back(); return; }
	AddMoneyToCharacter(pchar, 0 - iPrice);
	pchar.Estates.Ord.(sC).Item = EstDlg.ordItem;
	pchar.Estates.Ord.(sC).Days = EstDlg.ordDays;
	SaveCurrentQuestDateParam("Estates.Ord." + sC + ".D");
	int t = FindItem(EstDlg.ordItem);
	string sName = EstDlg.ordItem;
	if (t >= 0) sName = GetConvertStr(Items[t].name, "ItemsDescribe.txt");
	AddQuestRecord("EstOrder", "1");
	AddQuestUserData("EstOrder", "sItem", sName);
	AddQuestUserData("EstOrder", "sCity", Est_CityName(sC));
	Dialog.Text = "Договорились. Загляните ко мне позже — как только вещь будет у меня, я её придержу для вас.";
	Est_L("l1", "Буду ждать.", "ModEst_own");
}

void Est_NOrderCheck(string sC)
{
	if (!CheckAttribute(pchar, "Estates.Ord." + sC)) { Est_Back(); return; }
	int iPast = GetQuestPastDayParam("Estates.Ord." + sC + ".D");
	if (iPast < sti(pchar.Estates.Ord.(sC).Days))
	{
		Dialog.Text = "Пока ищем. Мои люди уже наводят справки, наберитесь терпения.";
		Est_L("l1", "Ладно.", "ModEst_own");
		return;
	}
	string sItm = pchar.Estates.Ord.(sC).Item;
	string sGive = sItm;
	if (IsGenerableItem(sItm)) sGive = GetGeneratedItem(sItm);
	GiveItem2Character(pchar, sGive);
	DeleteAttribute(pchar, "Estates.Ord." + sC);
	AddQuestRecord("EstOrder", "2");
	CloseQuestHeader("EstOrder");
	Dialog.Text = "Есть! Вот ваша вещь, в целости и сохранности.";
	Est_L("l1", "Отличная работа.", "ModEst_own");
}

// ---------------------------------------------------------------- factory (any store owner knows people)
void Est_NFactBuy(string sC)
{
	if (Est_CityHostile(sC))
	{
		Dialog.Text = "Землю под факторию? Врагу? Нет, нет и нет.";
		Est_L("l1", "Жаль.", "ModEst_back");
		return;
	}
	int iP = Est_Price("factory", sC);
	EstDlg.price = iP;
	Dialog.Text = "Знаю я пару плантаторов, что устали от этой жары и хотят вернуться в Старый Свет. Земля, хижины для работников, сараи, пристань... Они согласятся продать всё за " + FindRussianMoneyString(iP) + ". Что производить — решите сами, а я буду продавать товар через свой магазин или держать его для вас на складе.\nТолько учтите: чем больше товара в колонии, тем ниже на него цены.";
	if (sti(pchar.money) >= iP) Est_L("l1", "Я покупаю.", "ModEst_fbuyok");
	Est_L("l2", "Подумаю.", "ModEst_back");
}

void Est_NFactBuyOk(string sC)
{
	int iP = sti(EstDlg.price);
	if (sti(pchar.money) < iP) { Est_Back(); return; }
	AddMoneyToCharacter(pchar, 0 - iP);
	Est_AddBusiness(sC, "factory", iP);
	string sK = sC + "_factory";
	pchar.Estates.B.(sK).Good = GOOD_SUGAR;
	pchar.Estates.B.(sK).Keep = 0;
	pchar.Estates.B.(sK).Stock = 0;
	SaveCurrentQuestDateParam("Estates.B." + sK + ".Start");
	Dialog.Text = "Бумаги подписаны, фактория ваша! Пока там растят сахарный тростник — скажите, если захотите производить что-то другое.";
	Est_L("l1", "Посмотрим, что там.", "ModEst_fact");
}

void Est_NFact(string sC)
{
	Est_Update();
	string sK = sC + "_factory";
	if (!CheckAttribute(pchar, "Estates.B." + sK)) { Est_Back(); return; }
	int iG = sti(pchar.Estates.B.(sK).Good);
	float f = Est_FactMul(sC, iG);
	string sT = "Фактория производит: " + GetGoodsNameAlt(iG) + ", около " + Est_FactQtyDay(iG) + " ед. в день. Этот товар: " + Est_FactStage(f) + ".";
	if (sti(pchar.Estates.B.(sK).Keep) == 1) sT = sT + "\nТовар не продаётся, а копится на вашем складе (всего свезено: " + sti(pchar.Estates.B.(sK).Stock) + " ед.).";
	else sT = sT + "\nТовар продаётся через магазин. Накоплено для вас: " + FindRussianMoneyString(sti(pchar.Estates.B.(sK).Bank)) + ".";
	Dialog.Text = sT;
	if (sti(pchar.Estates.B.(sK).Bank) > 0) Est_L("l1", "Я заберу деньги.", "ModEst_take#factory");
	Est_L("l2", "Я хочу производить другой товар.", "ModEst_fgood#list");
	if (sti(pchar.Estates.B.(sK).Keep) == 1) Est_L("l3", "Продавай товар, как раньше.", "ModEst_fkeep#0");
	else Est_L("l3", "Не продавай товар — оставляй его на моём складе.", "ModEst_fkeep#1");
	Est_L("l9", "Хорошо.", "ModEst_back");
}

void Est_NFactGood(string sC, string sArg)
{
	string sK = sC + "_factory";
	int i, n, iG;
	string sL;
	if (sArg == "list")
	{
		Dialog.Text = "Что будем производить? Учтите: новый товар поначалу дорог, а со временем колония им насытится.";
		n = Est_ListCount(Est_FactGoods());
		for (i = 0; i < n; i++)
		{
			iG = sti(Est_ListItem(Est_FactGoods(), i));
			sL = "l" + (i + 1);
			Est_L(sL, GetGoodsNameAlt(iG), "ModEst_fgood#" + iG);
		}
		Est_L("l30", "Оставим как есть.", "ModEst_fact");
		return;
	}
	iG = sti(sArg);
	if (iG != sti(pchar.Estates.B.(sK).Good))
	{
		Est_Update();
		pchar.Estates.B.(sK).Good = iG;
		SaveCurrentQuestDateParam("Estates.B." + sK + ".Start");
		AddQuestRecord("EstBiz", "2");
		AddQuestUserData("EstBiz", "sGood", GetGoodsNameAlt(iG));
		AddQuestUserData("EstBiz", "sCity", Est_CityName(sC));
	}
	Est_NFact(sC);
}

void Est_NFactKeep(string sC, string sArg)
{
	Est_Update();
	string sK = sC + "_factory";
	pchar.Estates.B.(sK).Keep = sti(sArg);
	if (sti(sArg) == 1) Est_StorageOn(sC);
	Est_NFact(sC);
}

// ---------------------------------------------------------------- interest free loan of an own usurer
int Est_LoanMax()
{
	int s = 15000 * sti(pchar.rank);
	if (s > 250000) s = 250000;
	if (s < 30000) s = 30000;
	return s;
}

void Est_NLoan(string sC)
{
	Dialog.Text = "Для хозяина — без процентов. Могу дать до " + FindRussianMoneyString(Est_LoanMax()) + " на три месяца. Не вернёте в срок — удержу из доходов ваших предприятий.";
	Est_L("l1", "Давай.", "ModEst_flok");
	Est_L("l2", "Не нужно.", "ModEst_own");
}

void Est_NLoanOk(string sC)
{
	int s = Est_LoanMax();
	AddMoneyToCharacter(pchar, s);
	pchar.Estates.Loan.Sum = s;
	pchar.Estates.Loan.Days = 90;
	pchar.Estates.Loan.City = sC;
	SaveCurrentQuestDateParam("Estates.Loan.Date");
	AddQuestRecord("EstLoan", "1");
	AddQuestUserData("EstLoan", "sMoney", FindRussianMoneyString(s));
	AddQuestUserData("EstLoan", "sCity", Est_CityName(sC));
	Dialog.Text = "Извольте. И никаких процентов.";
	Est_L("l1", "Благодарю.", "ModEst_own");
}

void Est_NLoanRet()
{
	int s = sti(pchar.Estates.Loan.Sum);
	if (sti(pchar.money) < s)
	{
		Dialog.Text = "У вас не хватает денег, капитан. Нужно " + FindRussianMoneyString(s) + ".";
		Est_L("l1", "Позже.", "ModEst_own");
		return;
	}
	AddMoneyToCharacter(pchar, 0 - s);
	DeleteAttribute(pchar, "Estates.Loan");
	AddQuestRecord("EstLoan", "2");
	CloseQuestHeader("EstLoan");
	Dialog.Text = "Ссуда погашена. Приятно иметь дело с хозяином, который платит по счетам.";
	Est_L("l1", "Ещё бы.", "ModEst_own");
}

// ---------------------------------------------------------------- ship to order at an own shipyard
int Est_ShipDays(int iCls)
{
	if (iCls <= 1) return 120;
	if (iCls == 2) return 90;
	if (iCls == 3) return 60;
	if (iCls == 4) return 40;
	if (iCls == 5) return 25;
	return 14;
}

// the materials: "good:qty,good:qty" by class
string Est_ShipMat(int iCls)
{
	if (iCls <= 1) return "9:1200,8:600,24:300,23:150,21:80,19:250";
	if (iCls == 2) return "9:800,8:400,24:200,23:80,21:30,19:150";
	if (iCls == 3) return "9:500,8:250,24:100,23:30,19:100";
	if (iCls == 4) return "9:300,8:150,24:50,19:50";
	if (iCls == 5) return "9:150,8:80,24:20";
	return "9:60,8:40";
}

string Est_F2(float v)
{
	int w = makeint(v);
	int fr = makeint(v * 100.0) - w * 100;
	string s = "" + w + ".";
	if (fr < 10) s = s + "0";
	return s + fr;
}

int Est_MatGood(string sPair) { return sti(strcut(sPair, 0, findsubstr(sPair, ":", 0) - 1)); }
int Est_MatQty(string sPair) { return sti(strcut(sPair, findsubstr(sPair, ":", 0) + 1, strlen(sPair) - 1)); }

string Est_MatText(int iCls, bool bLeft)
{
	string sM = Est_ShipMat(iCls);
	int i, n, iG, iQ;
	string sP, sA, sT;
	sT = "";
	n = Est_ListCount(sM);
	for (i = 0; i < n; i++)
	{
		sP = Est_ListItem(sM, i);
		iG = Est_MatGood(sP);
		iQ = Est_MatQty(sP);
		if (bLeft)
		{
			sA = "m" + iG;
			iQ = iQ - sti(pchar.Estates.Ship.Got.(sA));
			if (iQ <= 0) continue;
		}
		if (sT != "") sT = sT + ", ";
		sT = sT + GetGoodsNameAlt(iG) + " — " + iQ;
	}
	return sT;
}

void Est_NShipCls()
{
	Dialog.Text = "Корабль на заказ? С удовольствием! Мои мастера построят его на четверть лучше любого серийного: крепче, быстрее, вместительнее. Какой класс вас интересует?";
	int i;
	string sL;
	for (i = 6; i >= 1; i--)
	{
		sL = "l" + (7 - i);
		Est_L(sL, "Корабль " + i + "-го класса.", "ModEst_sycls#" + i);
	}
	Est_L("l9", "Пожалуй, позже.", "ModEst_own");
}

void Est_NShipList(string sArg)
{
	int iCls = sti(sArg);
	int i, n;
	ref rB;
	string sL;
	n = 0;
	Dialog.Text = "Что именно будем строить?";
	for (i = 0; i < SHIP_SOLEYRU; i++)
	{
		rB = GetShipByType(i);
		if (!CheckAttribute(rB, "Class")) continue;
		if (sti(rB.Class) != iCls) continue;
		n++;
		sL = "l" + n;
		Est_L(sL, XI_ConvertString(rB.Name), "ModEst_syt#" + i);
	}
	if (n == 0) Dialog.Text = "Корабли такого класса мы не строим.";
	Est_L("l20", "Другой класс.", "ModEst_sy");
}

int Est_ShipPrice(string sC, int iType)
{
	ref rB = GetShipByType(iType);
	return makeint(makefloat(sti(rB.Price)) * 1.6 * Est_PriceMul(sC) / 100.0) * 100;
}

void Est_NShipType(string sC, string sArg)
{
	int iT = sti(sArg);
	ref rB = GetShipByType(iT);
	int iCls = sti(rB.Class);
	int iPrice = Est_ShipPrice(sC, iT);
	EstDlg.price = iPrice;
	string sT = "«" + XI_ConvertString(rB.Name) + "» нашей постройки будет таким:\n";
	sT = sT + "корпус " + makeint(stf(rB.HP) * 1.25) + ", скорость " + Est_F2(stf(rB.SpeedRate) * 1.25) + ", манёвренность " + Est_F2(stf(rB.TurnRate) * 1.25) + ", трюм " + makeint(stf(rB.Capacity) * 1.25) + ", экипаж до " + makeint(stf(rB.MaxCrew) * 1.25) + ", орудий " + sti(rB.CannonsQuantity) + ".\n";
	sT = sT + "Цена работы — " + FindRussianMoneyString(iPrice) + ", платится сразу. Материалы доставите сами: " + Est_MatText(iCls, false) + ". Строить будем около " + FindRussianDaysString(Est_ShipDays(iCls)) + " после доставки материалов.";
	Dialog.Text = sT;
	if (sti(pchar.money) >= iPrice) Est_L("l1", "Заказываю.", "ModEst_syok#" + iT);
	Est_L("l2", "Посмотрю другие.", "ModEst_sycls#" + iCls);
}

void Est_NShipOk(string sC, string sArg)
{
	int iT = sti(sArg);
	int iPrice = Est_ShipPrice(sC, iT);
	if (sti(pchar.money) < iPrice) { Est_Back(); return; }
	AddMoneyToCharacter(pchar, 0 - iPrice);
	ref rB = GetShipByType(iT);
	pchar.Estates.Ship.Type = iT;
	pchar.Estates.Ship.City = sC;
	pchar.Estates.Ship.Cls = sti(rB.Class);
	pchar.Estates.Ship.Stage = 0;		// 0 materials, 1 building, 2 ready
	string sM = Est_ShipMat(sti(rB.Class));
	int i, n;
	string sA;
	n = Est_ListCount(sM);
	for (i = 0; i < n; i++)
	{
		sA = "m" + Est_MatGood(Est_ListItem(sM, i));
		pchar.Estates.Ship.Got.(sA) = 0;
	}
	AddQuestRecord("EstShip", "1");
	AddQuestUserData("EstShip", "sShip", XI_ConvertString(rB.Name));
	AddQuestUserData("EstShip", "sCity", Est_CityName(sC));
	AddQuestUserData("EstShip", "sMat", Est_MatText(sti(rB.Class), false));
	Dialog.Text = "Заказ принят! Привозите материалы — можно частями, я всё запишу.";
	Est_L("l1", "Договорились.", "ModEst_own");
}

void Est_NShipState(string sC)
{
	if (!CheckAttribute(pchar, "Estates.Ship")) { Est_Back(); return; }
	string sYard = pchar.Estates.Ship.City;
	ref rB = GetShipByType(sti(pchar.Estates.Ship.Type));
	if (sYard != sC)
	{
		Dialog.Text = "Ваш заказ строится не у нас, а на вашей верфи в городе " + Est_CityName(sYard) + ".";
		Est_L("l1", "Да, точно.", "ModEst_own");
		return;
	}
	int iSt = sti(pchar.Estates.Ship.Stage);
	if (iSt == 0)
	{
		Dialog.Text = "Для «" + XI_ConvertString(rB.Name) + "» ещё нужно: " + Est_MatText(sti(pchar.Estates.Ship.Cls), true) + ".";
		Est_L("l1", "Выгружайте, что есть у меня в трюмах.", "ModEst_symat");
		Est_L("l2", "Привезу позже.", "ModEst_own");
		return;
	}
	int iLeft = sti(pchar.Estates.Ship.Days) - GetQuestPastDayParam("Estates.Ship.D");
	if (iLeft > 0)
	{
		Dialog.Text = "Строим! «" + XI_ConvertString(rB.Name) + "» будет готов примерно через " + FindRussianDaysString(iLeft) + ". Занимайтесь своими делами, капитан.";
		Est_L("l1", "Хорошо.", "ModEst_own");
		return;
	}
	Dialog.Text = "Ваш корабль готов и ждёт у причала! Красавец, каких свет не видывал.";
	Est_L("l1", "Я забираю его.", "ModEst_sytake");
	Est_L("l2", "Пусть пока постоит.", "ModEst_own");
}

void Est_NShipMat(string sC)
{
	int iCls = sti(pchar.Estates.Ship.Cls);
	string sM = Est_ShipMat(iCls);
	int i, n, iG, iNeed, iHave, iGot;
	string sA;
	bool bAll = true;
	iGot = 0;
	n = Est_ListCount(sM);
	for (i = 0; i < n; i++)
	{
		iG = Est_MatGood(Est_ListItem(sM, i));
		sA = "m" + iG;
		iNeed = Est_MatQty(Est_ListItem(sM, i)) - sti(pchar.Estates.Ship.Got.(sA));
		if (iNeed <= 0) continue;
		iHave = GetSquadronGoods(pchar, iG);
		if (iHave > iNeed) iHave = iNeed;
		if (iHave > 0)
		{
			RemoveCharacterGoods(pchar, iG, iHave);
			pchar.Estates.Ship.Got.(sA) = sti(pchar.Estates.Ship.Got.(sA)) + iHave;
			iGot = iGot + iHave;
		}
		if (iHave < iNeed) bAll = false;
	}
	if (bAll)
	{
		pchar.Estates.Ship.Stage = 1;
		pchar.Estates.Ship.Days = Est_ShipDays(iCls);
		SaveCurrentQuestDateParam("Estates.Ship.D");
		AddQuestRecord("EstShip", "2");
		AddQuestUserData("EstShip", "sDays", FindRussianDaysString(Est_ShipDays(iCls)));
		Dialog.Text = "Всё на месте! Закладываем киль. Через " + FindRussianDaysString(Est_ShipDays(iCls)) + " корабль будет готов.";
		Est_L("l1", "Отлично.", "ModEst_own");
		return;
	}
	if (iGot > 0) Dialog.Text = "Принято. Ещё нужно: " + Est_MatText(iCls, true) + ".";
	else Dialog.Text = "У вас в трюмах нет нужных материалов. Ещё нужно: " + Est_MatText(iCls, true) + ".";
	Est_L("l1", "Привезу.", "ModEst_own");
}

void Est_NShipTake(string sC)
{
	if (GetCompanionQuantity(pchar) >= COMPANION_MAX)
	{
		Dialog.Text = "Ваша эскадра и так полна, капитан. Освободите место — и корабль ваш.";
		Est_L("l1", "Хорошо.", "ModEst_own");
		return;
	}
	int iT = sti(pchar.Estates.Ship.Type);
	ref rYard = CharacterRef;
	int iShip = GenerateShipExt(iT, true, rYard);
	if (iShip == SHIP_NOTUSED) { Est_Back(); return; }
	ref rS = GetRealShip(iShip);
	rS.HP = makeint(stf(rS.HP) * 1.25);
	rS.SpeedRate = stf(rS.SpeedRate) * 1.25;
	rS.TurnRate = stf(rS.TurnRate) * 1.25;
	rS.Capacity = makeint(stf(rS.Capacity) * 1.25);
	rS.MaxCrew = makeint(stf(rS.MaxCrew) * 1.25);
	if (CheckAttribute(rS, "OptCrew")) rS.OptCrew = makeint(stf(rS.OptCrew) * 1.25);
	rS.Tuning.HP = true;
	rS.Tuning.SpeedRate = true;
	rS.Tuning.TurnRate = true;
	rS.Tuning.Capacity = true;
	rS.Tuning.MaxCrew = true;
	rS.EstBuilt = true;
	int iN = 1;
	if (CheckAttribute(pchar, "Estates.ShipN")) iN = sti(pchar.Estates.ShipN) + 1;
	pchar.Estates.ShipN = iN;
	int iNat = sti(pchar.nation);
	ref rCap = GetCharacter(NPC_GenerateCharacter("EstShipCap_" + iN, "officer_" + (rand(19) + 1), "man", "man", sti(pchar.rank), iNat, -1, true));
	rCap.Ship.Type = iShip;
	SetRandomNameToShip(rCap);
	SetBaseShipData(rCap);
	SetCrewQuantity(rCap, makeint(GetMaxCrewQuantity(rCap) / 4));
	rCap.location = "";
	rCap.location.group = "";
	rCap.location.locator = "";
	SetCompanionIndex(pchar, -1, sti(rCap.index));
	DeleteAttribute(pchar, "Estates.Ship");
	AddQuestRecord("EstShip", "3");
	CloseQuestHeader("EstShip");
	Dialog.Text = "Он ваш! Капитан и небольшая перегонная команда уже на борту — остальных наберёте в таверне.";
	Est_L("l1", "Превосходно!", "ModEst_own");
}

// ================================================================== the house
// the houses of a town: reloads of <City>_town to shared houses (MustSetReloadBack, id.label "House")
string Est_HousePick(string sC)
{
	int iTown = FindLocation(sC + "_town");
	if (iTown < 0) return "";
	aref arR, arL;
	int i, n, iL, c;
	string sGo, sList;
	makearef(arR, Locations[iTown].reload);
	n = GetAttributesNum(arR);
	sList = "";
	c = 0;
	for (i = 0; i < n; i++)
	{
		arL = GetAttributeN(arR, i);
		if (!CheckAttribute(arL, "go") || !CheckAttribute(arL, "name")) continue;
		sGo = arL.go;
		iL = FindLocation(sGo);
		if (iL < 0) continue;
		if (!CheckAttribute(&Locations[iL], "MustSetReloadBack")) continue;
		if (!CheckAttribute(&Locations[iL], "id.label")) continue;
		if (Locations[iL].id.label != "House") continue;
		if (CheckAttribute(arL, "disable") && sti(arL.disable) == 1) continue;
		if (sList != "") sList = sList + ",";
		sList = sList + GetAttributeName(arL);
		c++;
	}
	if (c == 0) return "";
	return Est_ListItem(sList, rand(c - 1));
}

int Est_HouseBase(string sLoc)
{
	if (findsubstr(sLoc, "Doubleflour", 0) >= 0) return 180000;
	if (findsubstr(sLoc, "StoneHouse", 0) >= 0) return 140000;
	if (findsubstr(sLoc, "PirateHouse", 0) >= 0) return 90000;
	if (findsubstr(sLoc, "CommonRoom", 0) >= 0) return 70000;
	return 110000;
}

string Est_HouseDescr(string sLoc)
{
	if (findsubstr(sLoc, "Doubleflour", 0) >= 0) return "Это добротный двухэтажный дом: внизу гостиная с камином и большим столом, наверху спальня с широкой кроватью. Крепкие сундуки, погреб, ставни от непогоды.";
	if (findsubstr(sLoc, "StoneHouse", 0) >= 0) return "Это каменный дом с толстыми стенами — летом в нём прохладно, а в бурю не страшно. Просторная комната, кровать, шкаф, тяжёлые сундуки под ключом.";
	if (findsubstr(sLoc, "PirateHouse", 0) >= 0) return "Дом, скажем прямо, видал виды: прежний хозяин был из джентльменов удачи. Зато крепкая дверь, сундуки, кровать и никаких лишних вопросов от соседей.";
	if (findsubstr(sLoc, "CommonRoom", 0) >= 0) return "Небольшой уютный дом: комната с кроватью, стол, полки и пара сундуков. Для холостяка — в самый раз.";
	return "Хороший дом: комнаты светлые, мебель крепкая, есть кровать и сундуки для ваших вещей.";
}

bool Est_HouseAllowed(string sC)
{
	int iNat = Est_CityNation(sC);
	if (GetNationRelation2MainCharacter(iNat) == RELATION_ENEMY) return false;
	if (GetNationRelation2MainCharacter(iNat) == RELATION_FRIEND) return true;
	if (sti(pchar.reputation) >= 60) return true;
	if (ChangeCharacterNationReputation(pchar, iNat, 0) >= 10) return true;		// work done for the governor
	return false;
}

void Est_NHouseBuy(string sC)
{
	if (!Est_HouseAllowed(sC))
	{
		Dialog.Text = "Дом? Вам? Простите, капитан, но мы продаём дома лишь людям с безупречным именем — или тем, кто оказал услугу нашей колонии. Послужите городу, и мы вернёмся к этому разговору.";
		Est_L("l1", "Понимаю.", "ModEst_back");
		return;
	}
	string sRld;
	if (!CheckAttribute(pchar, "Estates.Offer." + sC + ".Rld"))
	{
		sRld = Est_HousePick(sC);
		if (sRld == "")
		{
			Dialog.Text = "Увы, свободных домов в городе сейчас нет.";
			Est_L("l1", "Жаль.", "ModEst_back");
			return;
		}
		pchar.Estates.Offer.(sC).Rld = sRld;
	}
	int iTown = FindLocation(sC + "_town");
	string sR = pchar.Estates.Offer.(sC).Rld;
	string sLoc = Locations[iTown].reload.(sR).go;
	int iP = makeint(makefloat(Est_HouseBase(sLoc)) * Est_PriceMul(sC) / 1000.0) * 1000;
	EstDlg.price = iP;
	Dialog.Text = "Что ж, для такого человека найдётся отличный дом. " + Est_HouseDescr(sLoc) + "\nПрежние хозяева уехали в Европу, так что дом продаёт колония. Цена — " + FindRussianMoneyString(iP) + ".";
	if (sti(pchar.money) >= iP) Est_L("l1", "Я беру его.", "ModEst_hbuyok");
	Est_L("l2", "Мне нужно подумать.", "ModEst_back");
}

void Est_NHouseBuyOk(string sC)
{
	int iP = sti(EstDlg.price);
	if (sti(pchar.money) < iP) { Est_Back(); return; }
	AddMoneyToCharacter(pchar, 0 - iP);
	string sR = pchar.Estates.Offer.(sC).Rld;
	int iTown = FindLocation(sC + "_town");
	pchar.Estates.H.(sC).Rld = Locations[iTown].reload.(sR).name;
	pchar.Estates.H.(sC).Lnk = sR;
	pchar.Estates.H.(sC).Loc = Locations[iTown].reload.(sR).go;
	pchar.Estates.H.(sC).Price = iP;
	pchar.Estates.H.(sC).Quest = 1;
	DeleteAttribute(pchar, "Estates.Offer." + sC);
	Est_HouseLabel(sC);
	AddQuestRecord("EstHome", "1");
	AddQuestUserData("EstHome", "sCity", Est_CityName(sC));
	Dialog.Text = "Поздравляю, теперь вы домовладелец! Вот ключи. Дом находится... вооон там! (губернатор неопределённо машет рукой в сторону окна)";
	Est_L("l1", "(делая вид, что понял" + GetSexPhrase("", "а") + ") А, вон тот! Конечно-конечно, вижу.", "ModEst_hbuy2");
}

void Est_NHouseBuy2()
{
	Dialog.Text = "Вот и славно. Добро пожаловать в число почтенных горожан!";
	Est_L("l1", "Спасибо...", "ModEst_back");
}

void Est_HouseLabel(string sC)
{
	if (!CheckAttribute(pchar, "Estates.H." + sC + ".Lnk")) return;
	int iTown = FindLocation(sC + "_town");
	if (iTown < 0) return;
	string sR = pchar.Estates.H.(sC).Lnk;
	if (!CheckAttribute(&Locations[iTown], "reload." + sR)) return;
	Locations[iTown].reload.(sR).label = "Est My House";
	DeleteAttribute(&Locations[iTown], "reload." + sR + ".disable");
}

// the city of the own house the hero stands in, or ""
string Est_HouseHere()
{
	if (!CheckAttribute(pchar, "Estates.InHouse")) return "";
	string sC = pchar.Estates.InHouse;
	if (!CheckAttribute(pchar, "Estates.H." + sC + ".Loc")) return "";
	if (pchar.location != pchar.Estates.H.(sC).Loc) return "";
	return sC;
}

void Est_SaveBoxes()
{
	if (!CheckAttribute(pchar, "Estates.InHouse")) return;
	string sC = pchar.Estates.InHouse;
	if (!CheckAttribute(pchar, "Estates.H." + sC + ".Loc")) return;
	int iL = FindLocation(pchar.Estates.H.(sC).Loc);
	if (iL < 0) return;
	int i;
	string sB;
	aref arS, arD;
	DeleteAttribute(pchar, "Estates.H." + sC + ".Box");
	for (i = 1; i < MAX_HANDLED_BOXES; i++)
	{
		sB = "box" + i;
		if (!CheckAttribute(&Locations[iL], sB)) continue;
		pchar.Estates.H.(sC).Box.(sB) = Locations[iL].(sB);
		makearef(arS, Locations[iL].(sB));
		makearef(arD, pchar.Estates.H.(sC).Box.(sB));
		CopyAttributes(arD, arS);
	}
}

void Est_LoadBoxes(ref rLoc, string sC)
{
	int i;
	string sB;
	aref arS, arD;
	for (i = 1; i < MAX_HANDLED_BOXES; i++)
	{
		sB = "box" + i;
		if (!CheckAttribute(rLoc, sB)) continue;
		DeleteAttribute(rLoc, sB + ".items");
		rLoc.(sB).items = "";
		rLoc.(sB).money = 0;
		if (!CheckAttribute(pchar, "Estates.H." + sC + ".Box." + sB)) continue;
		makearef(arS, pchar.Estates.H.(sC).Box.(sB));
		makearef(arD, rLoc.(sB));
		CopyAttributes(arD, arS);
	}
}

// EventLoadLocation (posted after the location and its people are loaded)
void Est_OnLocation()
{
	if (bNetActive) return;
	if (!CheckAttribute(pchar, "Estates")) return;
	int iLd = FindLoadedLocation();
	if (iLd < 0) return;
	ref rLoc = &Locations[iLd];
	string sHomeC = "";
	if (CheckAttribute(pchar, "Estates.InHouse")) sHomeC = pchar.Estates.InHouse;
	if (sHomeC != "")
	{
		if (!CheckAttribute(pchar, "Estates.H." + sHomeC + ".Loc")) Est_SaveBoxes();
		else
		{
			if (pchar.Estates.H.(sHomeC).Loc != rLoc.id) Est_SaveBoxes();		// left the house (a save loaded inside keeps the snapshot)
		}
	}
	Est_Update();
	if (CheckAttribute(rLoc, "type") && rLoc.type == "town" && CheckAttribute(rLoc, "fastreload"))
	{
		Est_HouseLabel(rLoc.fastreload);
	}
	string sC = Est_HouseEntered(rLoc);
	if (sC == "")
	{
		DeleteAttribute(pchar, "Estates.InHouse");
		Est_IsabellaAway(rLoc);
		return;
	}
	pchar.Estates.InHouse = sC;
	Est_LoadBoxes(rLoc, sC);
	if (CheckAttribute(pchar, "Estates.H." + sC + ".Quest"))
	{
		DeleteAttribute(pchar, "Estates.H." + sC + ".Quest");
		AddQuestRecord("EstHome", "2");
		CloseQuestHeader("EstHome");
		Log_Info("Дом, милый дом!");
	}
	Est_IsabellaHome(rLoc, sC);
	int iGen = 1;
	if (CheckAttribute(pchar, "Estates.BoxGen")) iGen = sti(pchar.Estates.BoxGen) + 1;
	pchar.Estates.BoxGen = iGen;
	PostEvent("Est_HouseTick", 3000, "l", iGen);
}

// the city whose own house (or its inner room) the hero stands in now, or ""
string Est_HouseEntered(ref rLoc)
{
	if (!CheckAttribute(rLoc, "fastreload")) return "";
	string sC = rLoc.fastreload;
	if (!CheckAttribute(pchar, "Estates.H." + sC + ".Loc")) return "";
	if (pchar.Estates.H.(sC).Loc != rLoc.id) return "";
	if (CheckAttribute(pchar, "Estates.Own") && pchar.Estates.Own == sC) return sC;
	return "";
}

// CreateInsideHouseEncounters (login of a location, before its residents are made): in the own house and its rooms
// nobody lives; true = the base residents are not made. Estates.Own = the city while the hero is in his house.
bool Est_HouseEnc(aref loc)
{
	if (bNetActive) return false;
	if (!CheckAttribute(pchar, "Estates.H")) return false;
	if (!CheckAttribute(loc, "MustSetReloadBack") || !CheckAttribute(loc, "fastreload"))
	{
		DeleteAttribute(pchar, "Estates.Own");
		return false;
	}
	string sC = loc.fastreload;
	if (!CheckAttribute(pchar, "Estates.H." + sC + ".Loc"))
	{
		DeleteAttribute(pchar, "Estates.Own");
		return false;
	}
	bool bOwn = false;
	bool bFromTown = false;
	if (reload_cur_location_index >= 0 && reload_cur_location_index < MAX_LOCATIONS)
	{
		if (CheckAttribute(&Locations[reload_cur_location_index], "type"))
		{
			if (Locations[reload_cur_location_index].type == "town") bFromTown = true;
		}
	}
	if (bFromTown)
	{
		if (loc.id == pchar.Estates.H.(sC).Loc && CheckAttribute(reload_locator_ref, "name"))
		{
			if (reload_locator_ref.name == pchar.Estates.H.(sC).Rld) bOwn = true;
		}
	}
	else
	{
		if (CheckAttribute(pchar, "Estates.Own") && pchar.Estates.Own == sC) bOwn = true;
	}
	if (!bOwn)
	{
		DeleteAttribute(pchar, "Estates.Own");
		return false;
	}
	pchar.Estates.Own = sC;
	int iTown = FindLocation(sC + "_town");
	int iL = FindLocation(pchar.Estates.H.(sC).Loc);
	int i = GetCharacterIndex("HouseMan_" + iTown + "_" + iL);
	if (i >= 0) ChangeCharacterAddressGroup(&Characters[i], "none", "", "");
	i = GetCharacterIndex("HouseWoman_" + iTown + "_" + iL);
	if (i >= 0) ChangeCharacterAddressGroup(&Characters[i], "none", "", "");
	aref arR, arD;
	int n;
	makearef(arR, loc.reload);
	n = GetAttributesNum(arR);
	for (i = 0; i < n; i++)
	{
		arD = GetAttributeN(arR, i);
		if (CheckAttribute(arD, "name") && arD.name != "reload1") DeleteAttribute(arD, "disable");
	}
	return true;
}

void Est_HouseTick()
{
	int iGen = GetEventData();
	if (!CheckAttribute(pchar, "Estates.BoxGen")) return;
	if (iGen != sti(pchar.Estates.BoxGen)) return;
	if (Est_HouseHere() == "") return;
	Est_SaveBoxes();
	PostEvent("Est_HouseTick", 3000, "l", iGen);
}

bool Est_IsabellaWife()
{
	if (!CheckAttribute(pchar, "RomanticQuest")) return false;
	if (pchar.RomanticQuest == "NewLifeForHero" || pchar.RomanticQuest == "IsabellaIsMyWife") return true;
	return false;
}

void Est_IsabellaHome(ref rLoc, string sC)
{
	if (!CheckAttribute(pchar, "Estates.IsaCity")) return;
	if (pchar.Estates.IsaCity != sC) return;
	if (!Est_IsabellaWife()) return;
	int i = GetCharacterIndex("Isabella");
	if (i < 0) return;
	if (LAi_IsDead(&Characters[i])) return;
	ChangeCharacterAddressGroup(&Characters[i], rLoc.id, "barmen", "stay");
	LAi_SetCitizenType(&Characters[i]);
	if (pchar.RomanticQuest == "NewLifeForHero") SaveCurrentQuestDateParam("RomanticQuest");		// she sees her husband at home
}

void Est_IsabellaAway(ref rLoc)
{
	if (!CheckAttribute(pchar, "Estates.IsaCity")) return;
	int i = GetCharacterIndex("Isabella");
	if (i < 0) return;
	string sC = pchar.Estates.IsaCity;
	if (!CheckAttribute(pchar, "Estates.H." + sC + ".Loc")) return;
	if (Characters[i].location == pchar.Estates.H.(sC).Loc) ChangeCharacterAddressGroup(&Characters[i], "none", "", "");
}

// ---------------------------------------------------------------- self dialog at home
void Est_NHome()
{
	string sC = Est_HouseHere();
	if (sC == "") { Est_Back(); return; }
	Dialog.Text = "Дом, милый дом... Тишина, мягкая постель, сундуки с моим добром.";
	Est_L("l1", "Лечь спать до утра (дома сон восстанавливает силы полностью).", "ModEst_sleep#day");
	if (makeint(environment.time) >= 7 && makeint(environment.time) < 19) Est_L("l2", "Вздремнуть до вечера.", "ModEst_sleep#night");
	if (Est_IsabellaWife())
	{
		if (!CheckAttribute(pchar, "Estates.IsaCity") || pchar.Estates.IsaCity != sC)
		{
			Est_L("l3", "Перевезти Изабеллу в этот дом.", "ModEst_isa");
		}
	}
	Est_L("l4", "Подвести итоги... Не пора ли оставить море и уйти на покой?", "ModEst_ret1");
	Est_L("l9", "Не сейчас.", "ModEst_back");
}

void Est_NSleep(string sArg)
{
	Est_Exit();
	if (sArg == "night") TavernWaitDate("wait_night");
	else TavernWaitDate("wait_day");
	LAi_SetCurHPMax(pchar);
	Log_Info("Дома спится как нигде: силы полностью восстановлены.");
}

void Est_NIsabella()
{
	string sC = Est_HouseHere();
	pchar.Estates.IsaCity = sC;
	int i = GetCharacterIndex("Isabella");
	if (i >= 0 && !LAi_IsDead(&Characters[i]))
	{
		ChangeCharacterAddressGroup(&Characters[i], pchar.location, "barmen", "stay");
		LAi_SetCitizenType(&Characters[i]);
	}
	Dialog.Text = "Решено: Изабелла переедет сюда. Здесь ей будет спокойнее, а я буду бывать дома чаще... надеюсь.";
	Est_L("l1", "...", "ModEst_home");
}

// ---------------------------------------------------------------- retirement
int Est_Stat(string sA) { return Statistic_AddValue(pchar, sA, 0); }

int Est_StatSum(string sPre, int iFrom, int iTo)
{
	int i, s;
	s = 0;
	for (i = iFrom; i <= iTo; i++) s = s + Est_Stat(sPre + i);
	return s;
}

int Est_StatNations(string sSuf)
{
	return Est_Stat("eng_" + sSuf) + Est_Stat("fra_" + sSuf) + Est_Stat("spa_" + sSuf) + Est_Stat("hol_" + sSuf) + Est_Stat("pir_" + sSuf);
}

int Est_Wealth()
{
	int s = sti(pchar.money);
	aref arB, arE;
	int i, n;
	if (CheckAttribute(pchar, "Estates.B"))
	{
		makearef(arB, pchar.Estates.B);
		n = GetAttributesNum(arB);
		for (i = 0; i < n; i++)
		{
			arE = GetAttributeN(arB, i);
			s = s + sti(arE.Price) + sti(arE.Bank);
		}
	}
	if (CheckAttribute(pchar, "Estates.H"))
	{
		makearef(arB, pchar.Estates.H);
		n = GetAttributesNum(arB);
		for (i = 0; i < n; i++)
		{
			arE = GetAttributeN(arB, i);
			if (CheckAttribute(arE, "Price")) s = s + sti(arE.Price);
		}
	}
	return s;
}

void Est_NRetire1()
{
	int iSunk = Est_StatSum("KillShip_", 1, 7);
	int iBoard = Est_StatSum("AbordShip_", 1, 7);
	int iMen = Est_Stat("Solder_s") + Est_Stat("Solder_g") + Est_Stat("Citizen_s") + Est_Stat("Citizen_g") + Est_Stat("Warrior_s") + Est_Stat("Warrior_g");
	int iMon = Est_Stat("Monster_s") + Est_Stat("Monster_g");
	int iForts = Est_StatNations("KillFort");
	int iTowns = Est_StatNations("TakeTown") + Est_StatNations("GrabbingTown");
	string sT = "Итак, вот чего я достиг" + GetSexPhrase("", "ла") + " за годы в море:\n";
	sT = sT + "Звание: " + sti(pchar.rank) + "-й ранг. Репутация: " + GetReputationName(sti(pchar.reputation)) + ".\n";
	sT = sT + "Потоплено кораблей: " + iSunk + ", взято на абордаж: " + iBoard + ". Подавлено фортов: " + iForts + ", захвачено и разграблено городов: " + iTowns + ".\n";
	sT = sT + "Убито в бою: " + iMen + " человек" + "; нечисти: " + iMon + ". Найдено кладов: " + Est_Stat("Treasure") + ". Погибло матросов под моим началом: " + Est_Stat("Sailors_dead") + ".\n";
	sT = sT + "Заработано за всё время: " + FindRussianMoneyString(Est_Stat("Money_get")) + ". Сейчас моё состояние вместе с предприятиями и домами — " + FindRussianMoneyString(Est_Wealth()) + ". Предприятий: " + Est_Count() + ".";
	Dialog.Text = sT;
	Est_L("l1", "И что же дальше?..", "ModEst_ret2");
	Est_L("l2", "Нет, рано ещё на покой. Море зовёт!", "ModEst_home");
}

// the outcome text; EstDlg.retPic = the final picture
string Est_RetireText()
{
	int iW = Est_Wealth();
	int iRep = sti(pchar.reputation);
	int iBiz = Est_Count();
	bool bLine = false;
	if (CheckAttribute(pchar, "questTemp.State") && pchar.questTemp.State == "EndOfQuestLine") bLine = true;
	bool bIsa = Est_IsabellaWife();
	int iFame = sti(pchar.rank) + Est_StatSum("KillShip_", 1, 7) + Est_StatSum("AbordShip_", 1, 7);
	string sT = "";
	EstDlg.retPic = "loading\EstateN.tga";
	if (bLine && iRep >= 50)
	{
		sT = "Корона не забыла моих заслуг: мне пожаловали титул, земли и место в колониальном совете. Остаток дней я провёл" + GetSexPhrase("", "а") + " в почёте, и говорят, что мой портрет до сих пор висит в губернаторской резиденции.";
	}
	else
	{
		if (iW >= 3000000 && iRep >= 50)
		{
			sT = "Я стал" + GetSexPhrase("", "а") + " одним из богатейших людей Карибского моря. Мои склады, верфи и плантации кормили тысячи людей, а губернаторы почитали за честь отобедать у меня.";
		}
		else
		{
			if (iW >= 1000000)
			{
				sT = "Я купил" + GetSexPhrase("", "а") + " плантацию у моря и жил" + GetSexPhrase("", "а") + " в достатке, разводя сахарный тростник и рассказывая внукам соседей про абордажи и шторма.";
				EstDlg.retPic = "loading\Plantation.tga";
			}
			else
			{
				if (iW >= 150000)
				{
					sT = "Денег хватило на скромный, но спокойный век: дом, сад, трубка по вечерам и кружка рома в таверне по воскресеньям.";
				}
				else
				{
					sT = "Море отняло у меня больше, чем дало. Последние годы я коротал" + GetSexPhrase("", "а") + " в портовой таверне, за кружку рома рассказывая молодым матросам о былой славе.";
					EstDlg.retPic = "loading\tavern_fight.tga";
				}
			}
		}
	}
	if (iRep < 25) sT = sT + " Впрочем, слава моя была дурной: о моих делах до сих пор пугают детей, а не одна нация назначала цену за мою голову.";
	else
	{
		if (iFame >= 80) sT = sT + " Моё имя стало легендой — о нём пели песни во всех тавернах от Тортуги до Картахены.";
	}
	if (iBiz >= 3) sT = sT + " Мои предприятия процветали ещё много лет и перешли наследникам.";
	if (bIsa) sT = sT + " Рядом со мной всегда была Изабелла — и это, пожалуй, было самым большим моим сокровищем.";
	return sT;
}

void Est_NRetire2()
{
	Dialog.Text = Est_RetireText() + "\n\n(Уход на покой завершает игру.)";
	pchar.Estates.RetPic = EstDlg.retPic;
	Est_L("l1", "Да. Пора бросить якорь навсегда.", "ModEst_ret3");
	Est_L("l2", "Нет! Ещё не время.", "ModEst_home");
}

void Est_NRetire3()
{
	Est_Exit();
	PostEvent("Est_RetireGo", 1500);
}

void Est_RetireGo()
{
	string sPic = "loading\EstateN.tga";
	if (CheckAttribute(pchar, "Estates.RetPic")) sPic = pchar.Estates.RetPic;
	PauseAllSounds();
	ResetSound();
	EngineLayersOffOn(false);
	ClearEvents();
	ClearPostEvents();
	DeleteEntities();
	if (sti(InterfaceStates.Launched)) UnloadSegment(Interfaces[CurrentInterface].SectionName);
	if (LoadSegment("GPK\Interface\BaseInterface.c"))
	{
		InitBaseInterfaces();
		UnloadSegment("GPK\Interface\BaseInterface.c");
	}
	InterfaceStates.showGameMenuOnExit = false;
	InterfaceStates.Buttons.Resume.enable = false;
	InterfaceStates.Buttons.Save.enable = false;
	InitSound();
	SetEventHandler(EVENT_END_VIDEO, "LaunchMainMenu_afterVideo", 0);
	StartPictureAsVideo(sPic, 8.0);
}
