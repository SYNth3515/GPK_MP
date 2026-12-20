// ================================================================================================
// COOP s75: walking the own ship. The hold (My_Deck) has a ladder up (the locator reload2 of hold_l.gm) to the upper deck of
// the class of the ship (the location Deck_Near_Ship_<DeckType> of a visit by boat, used as it is: the visits use a copy,
// MakeCloneShipDeck drops our doors). The sailors of the crew walk there: their number goes with the crew, they talk about
// the ship (morale, food, medicine, rum), show their skills (the skills of their kind of the crew), play dice / cards, stand or
// follow while we are on the deck, and can be hired as officers. The coop players without a ship of their own walk there too
// (net\coop\CoopHost.c CoopWalk_*: an own location of a player while the host sails).
// ================================================================================================

// the deck of the ship of this character ("" = no ship)
string ShipWalk_DeckOf(ref chr)
{
	if (GetCharacterShipType(chr) == SHIP_NOTUSED) { return ""; }
	return GetShip_deck(chr, false);
}

// our deck (a location of the visits by boat is loaded only here, the visits load the copy Deck_Near_Ship)
bool ShipWalk_IsOwnDeck(string sId)
{
	if (findSubStr(sId, "Deck_Near_Ship_", 0) != 0) { return false; }
	return true;
}

// the doors: hold <-> deck, and the sailors on the deck (Cabin_Start, the coop host for a player)
void ShipWalk_Prepare()
{
	string sDeck = ShipWalk_DeckOf(pchar);
	if (sDeck == "") { return; }
	int iD = FindLocation(sDeck);
	int iH = FindLocation("My_Deck");
	if (iD < 0 || iH < 0) { return; }
	ref rH;
	makeref(rH, Locations[iH]);
	rH.reload.l2.name = "reload2";
	rH.reload.l2.go = sDeck;
	rH.reload.l2.emerge = "reload1";
	rH.reload.l2.autoreload = "0";
	rH.reload.l2.label = "Deck.";
	rH.locators_radius.reload.reload2 = 0.9;
	ref rD;
	makeref(rD, Locations[iD]);
	rD.ShipWalk = 1;
	DeleteAttribute(rD, "reload");
	rD.reload.l1.name = "reload1";
	rD.reload.l1.go = "My_Deck";
	rD.reload.l1.emerge = "reload2";
	rD.reload.l1.autoreload = "0";
	rD.reload.l1.label = "My_Deck.";
	rD.locators_radius.reload.reload1 = 1.2;
	LAi_LocationFightDisable(rD, true);
	if (ShipWalk_SailorsLive(sDeck)) { return; }
	ShipWalk_Sailors(sDeck);
}

void ShipWalk_PrepareEv()
{
	ShipWalk_Prepare();
}

// the sailors are there already (the same deck, the same crew)
bool ShipWalk_SailorsLive(string sDeck)
{
	if (!CheckAttribute(pchar, "ShipWalk.Deck")) { return false; }
	if (pchar.ShipWalk.Deck != sDeck) { return false; }
	if (!CheckAttribute(pchar, "ShipWalk.Crew")) { return false; }
	if (sti(pchar.ShipWalk.Crew) != GetCrewQuantity(pchar)) { return false; }
	int n = sti(pchar.ShipWalk.N);
	for (int i=1; i<=n; i++)
	{
		int iC = GetCharacterIndex("ShipSailor_" + i);
		if (iC < 0) { return false; }
		if (!CheckAttribute(&Characters[iC], "location")) { return false; }
		if (Characters[iC].location != sDeck) { return false; }
	}
	return true;
}

// the sailors leave the deck (back to the sea; a new crew)
void ShipWalk_Clear()
{
	int n = 0;
	if (CheckAttribute(pchar, "ShipWalk.N")) { n = sti(pchar.ShipWalk.N); }
	for (int i=1; i<=8; i++)
	{
		int iC = GetCharacterIndex("ShipSailor_" + i);
		if (iC < 0) { continue; }
		if (!CheckAttribute(&Characters[iC], "ShipSailor")) { continue; }
		ChangeCharacterAddressGroup(&Characters[iC], "none", "", "");
		Characters[iC].LifeDay = 0;
	}
	DeleteAttribute(pchar, "ShipWalk");
}

// the number of the sailors: the crew of the ship of its maximum (4 / 6 / 8 at a full crew of a small / middle / big deck)
void ShipWalk_Sailors(string sDeck)
{
	ShipWalk_Clear();
	int iCrew = GetCrewQuantity(pchar);
	int iMax = GetMaxCrewQuantity(pchar);
	pchar.ShipWalk.Deck = sDeck;
	pchar.ShipWalk.Crew = iCrew;
	pchar.ShipWalk.N = 0;
	if (iCrew < 1 || iMax < 1) { return; }
	int nTop = 6;
	if (sDeck == "Deck_Near_Ship_Low") { nTop = 4; }
	if (sDeck == "Deck_Near_Ship_Big") { nTop = 8; }
	float fN = makefloat(nTop) * makefloat(iCrew) / makefloat(iMax);
	int n = makeint(fN + 0.5);
	if (n < 1) { n = 1; }
	if (n > nTop) { n = nTop; }
	int iRank = sti(pchar.rank);
	if (iRank > 10) { iRank = 10; }
	if (iRank < 1) { iRank = 1; }
	string sAni, sModel;
	int cn;
	ref sld;
	for (int i=1; i<=n; i++)
	{
		sAni = "man";
		sModel = LAi_GetBoardingModel(pchar, &sAni);
		cn = NPC_GenerateCharacter("ShipSailor_" + i, sModel, "man", sAni, iRank, sti(pchar.nation), 0, true);
		if (cn < 0) { continue; }
		sld = &Characters[cn];
		sld.ShipSailor = 1;
		ShipWalk_SailorParam(sld, iRank);
		sld.Dialog.Filename = "ShipSailor_dialog.c";
		sld.Dialog.CurrentNode = "First time";
		sld.greeting = "Gr_Soldier";
		LAi_SetCitizenType(sld);
		LAi_SetLoginTime(sld, 0.0, 24.0);
		ChangeCharacterAddressGroup(sld, sDeck, "goto", "goto" + i);
	}
	pchar.ShipWalk.N = n;
	Trace("COOP s75: " + n + " sailors on " + sDeck + " (crew " + iCrew + " of " + iMax + ")");
}

// the kind of the sailor (0 a sailor, 1 a gunner, 2 a boarder), his skills by the experience of that part of the crew, his perks,
// the loyalty of the crew, his purse for the games
void ShipWalk_SailorParam(ref sld, int iRank)
{
	int iSp = rand(2);
	string sExp = "Sailors";
	if (iSp == 1) { sExp = "Cannoners"; }
	if (iSp == 2) { sExp = "Soldiers"; }
	float fE = GetCrewExp(pchar, sExp);
	int iAdd = makeint(fE * 0.4 / 3.0);		// s76: three times weaker
	ShipWalk_Weaker(sld, "Leadership");
	ShipWalk_Weaker(sld, "FencingLight");
	ShipWalk_Weaker(sld, "Fencing");
	ShipWalk_Weaker(sld, "FencingHeavy");
	ShipWalk_Weaker(sld, "Pistol");
	ShipWalk_Weaker(sld, "Fortune");
	ShipWalk_Weaker(sld, "Sneak");
	ShipWalk_Weaker(sld, "Commerce");
	ShipWalk_Weaker(sld, "Accuracy");
	ShipWalk_Weaker(sld, "Cannons");
	ShipWalk_Weaker(sld, "Sailing");
	ShipWalk_Weaker(sld, "Repair");
	ShipWalk_Weaker(sld, "Grappling");
	ShipWalk_Weaker(sld, "Defence");
	sld.ShipSailor.Spec = iSp;
	switch (iSp)
	{
		case 0:
			ShipWalk_SkAdd(sld, "Sailing", iAdd);
			ShipWalk_SkAdd(sld, "Repair", iAdd);
			ShipWalk_SkAdd(sld, "Defence", iAdd / 2);
			sld.quest.officertype = "navigator";
		break;
		case 1:
			ShipWalk_SkAdd(sld, "Cannons", iAdd);
			ShipWalk_SkAdd(sld, "Accuracy", iAdd);
			sld.quest.officertype = "cannoner";
		break;
		case 2:
			ShipWalk_SkAdd(sld, "FencingLight", iAdd);
			ShipWalk_SkAdd(sld, "Fencing", iAdd);
			ShipWalk_SkAdd(sld, "FencingHeavy", iAdd);
			ShipWalk_SkAdd(sld, "Pistol", iAdd / 2);
			ShipWalk_SkAdd(sld, "Grappling", iAdd);
			sld.quest.officertype = "fighter";
		break;
	}
	sld.quest.officertype_2 = "";
	int nP = iRank / 3 + rand(1);
	if (nP > 4) { nP = 4; }
	for (int k=0; k<nP; k++)
	{
		string sPk = ShipWalk_RandPerk(iSp);
		sld.perks.list.(sPk) = "1";
	}
	int iMor = GetCharacterCrewMorale(pchar);
	int iLoy = makeint(makefloat(MAX_LOYALITY) * makefloat(iMor) / makefloat(MORALE_MAX) + 0.5);
	if (iLoy < 1) { iLoy = 1; }
	if (iLoy > MAX_LOYALITY) { iLoy = MAX_LOYALITY; }
	sld.loyality = iLoy;
	sld.reputation = 25 + rand(50);
	sld.alignment = "bad";
	if (sti(sld.reputation) > 41) { sld.alignment = "good"; }
	sld.Money = 100 + rand(30) * 20;
	int iPrice = (11 + 2 * iRank) * (150 + MOD_SKILL_ENEMY_RATE * 20) / 2 + rand(5) * 10;
	sld.quest.OfficerPrice = iPrice;
	sld.quest.OfficerLowPrice = makeint(iPrice / 1.5 + 0.5);
}

// s76: a skill of the generated sailor / 3
void ShipWalk_Weaker(ref sld, string sSk)
{
	if (!CheckAttribute(sld, "skill." + sSk)) { return; }
	int iV = sti(sld.skill.(sSk)) / 3;
	if (iV < 1) { iV = 1; }
	sld.skill.(sSk) = iV;
}

void ShipWalk_SkAdd(ref sld, string sSk, int iAdd)
{
	int iV = 1;
	if (CheckAttribute(sld, "skill." + sSk)) { iV = sti(sld.skill.(sSk)); }
	iV = iV + iAdd;
	if (iV > 100) { iV = 100; }
	if (iV < 1) { iV = 1; }
	sld.skill.(sSk) = iV;
}

string ShipWalk_RandPerk(int iSp)
{
	if (rand(2) == 0)
	{
		switch (rand(5))
		{
			case 0: return "BasicDefense"; break;
			case 1: return "Tireless"; break;
			case 2: return "HPPlus"; break;
			case 3: return "EnergyPlus"; break;
			case 4: return "Medic"; break;
			case 5: return "IronWill"; break;
		}
		return "BasicDefense";
	}
	if (iSp == 0)
	{
		switch (rand(6))
		{
			case 0: return "ShipSpeedUp"; break;
			case 1: return "ShipTurnRateUp"; break;
			case 2: return "StormProfessional"; break;
			case 3: return "WindCatcher"; break;
			case 4: return "SailsMan"; break;
			case 5: return "LightRepair"; break;
			case 6: return "Carpenter"; break;
		}
		return "ShipSpeedUp";
	}
	if (iSp == 1)
	{
		switch (rand(5))
		{
			case 0: return "HullDamageUp"; break;
			case 1: return "SailsDamageUp"; break;
			case 2: return "CrewDamageUp"; break;
			case 3: return "CriticalShoot"; break;
			case 4: return "LongRangeShoot"; break;
			case 5: return "FastReload"; break;
		}
		return "FastReload";
	}
	switch (rand(6))
	{
		case 0: return "AdvancedDefense"; break;
		case 1: return "CriticalHit"; break;
		case 2: return "SwordplayProfessional"; break;
		case 3: return "Gunman"; break;
		case 4: return "LongRangeGrappling"; break;
		case 5: return "GrapplingProfessional"; break;
		case 6: return "HardHitter"; break;
	}
	return "CriticalHit";
}

// "матрос" / "канонир" / "абордажник"
string ShipWalk_SpecName(ref sld)
{
	int iSp = 0;
	if (CheckAttribute(sld, "ShipSailor.Spec")) { iSp = sti(sld.ShipSailor.Spec); }
	if (iSp == 1) { return "канонир"; }
	if (iSp == 2) { return "абордажник"; }
	return "матрос";
}

// LAi_CharacterPostLogin (Loc_ai\LAi_login.c): the deck is loaded (the sailors are already there by Cabin_Start; again if not)
void CreateShipWalk(aref loc)
{
	if (bNCCoop) { return; }		// the game of a coop player: the sailors of the host come as copies
	if (!CheckAttribute(loc, "id")) { return; }
	if (!ShipWalk_IsOwnDeck(loc.id)) { return; }
	if (!CheckAttribute(loc, "ShipWalk")) { return; }
	if (ShipWalk_SailorsLive(loc.id)) { return; }
	ShipWalk_Sailors(loc.id);
}

// ------------------------------------------------------------------------------------------------ the games
// an officer plays with a purse of a tavern guest (not with the money of his pockets): his money is kept meanwhile
void ShipWalk_OffPurse(ref npchar)
{
	if (CheckAttribute(npchar, "SWMoneyBak")) { return; }
	if (!CheckAttribute(npchar, "SWPurse") || CheckNPCQuestDate(npchar, "SWPurse_date"))
	{
		SetNPCQuestDate(npchar, "SWPurse_date");
		npchar.SWPurse = 300 + rand(30) * 50;
	}
	npchar.SWMoneyBak = 0;
	if (CheckAttribute(npchar, "Money")) { npchar.SWMoneyBak = sti(npchar.Money); }
	npchar.Money = sti(npchar.SWPurse);
	SetEventHandler("ShipWalk_GameEnd", "ShipWalk_OnGameEnd", 0);
}

// interface\boal_cards.c / boal_dice.c Exit: the purse back, the own money of the officer again
void ShipWalk_OnGameEnd()
{
	DelEventHandler("ShipWalk_GameEnd", "ShipWalk_OnGameEnd");
	for (int i=1; i<4; i++)
	{
		int idx = GetOfficersIndex(pchar, i);
		if (idx >= 0) { ShipWalk_OffPurseBack(&Characters[idx]); }
	}
	for (int k=0; k<GetPassengersQuantity(pchar); k++)
	{
		int cn = GetPassenger(pchar, k);
		if (cn >= 0) { ShipWalk_OffPurseBack(&Characters[cn]); }
	}
}

void ShipWalk_OffPurseBack(ref npchar)
{
	if (!CheckAttribute(npchar, "SWMoneyBak")) { return; }
	npchar.SWPurse = sti(npchar.Money);
	npchar.Money = sti(npchar.SWMoneyBak);
	DeleteAttribute(npchar, "SWMoneyBak");
}

// the officers play in the cabin, the wardroom, on the deck and in a tavern
bool ShipWalk_GamePlace()
{
	if (!CheckAttribute(pchar, "location")) { return false; }
	string sL = pchar.location;
	if (sL == Get_My_Cabin()) { return true; }
	if (sL == "My_Campus") { return true; }
	if (ShipWalk_IsOwnDeck(sL)) { return true; }
	if (IsEntity(loadedLocation))
	{
		if (CheckAttribute(loadedLocation, "type")) { if (loadedLocation.type == "tavern") { return true; } }
	}
	return false;
}

// ------------------------------------------------------------------------------------------------ the hire
void ShipWalk_HireDone()
{
	if (!CheckAttribute(pchar, "questTemp.SWHireIdx")) { return; }
	int iC = sti(pchar.questTemp.SWHireIdx);
	DeleteAttribute(pchar, "questTemp.SWHireIdx");
	if (iC < 0 || iC >= TOTAL_CHARACTERS) { return; }
	ref sld;
	makeref(sld, Characters[iC]);
	sld.id = "SWOff_" + iC + "_" + rand(9999);
	DeleteAttribute(sld, "ShipSailor");
	sld.Dialog.Filename = "Enc_Officer_dialog.c";
	sld.greeting = "Gr_Officer";
	ChangeCharacterAddressGroup(sld, "none", "", "");
	Pchar.questTemp.HiringOfficerIDX = iC;
	LandEnc_OfficerHired();
	int iCrew = GetCrewQuantity(pchar);
	if (iCrew > 0) { pchar.Ship.Crew.Quantity = iCrew - 1; }
	if (CheckAttribute(pchar, "ShipWalk.Crew")) { pchar.ShipWalk.Crew = GetCrewQuantity(pchar); }
	Log_Info(GetFullName(sld) + " теперь ваш офицер");
	Trace("COOP s75: the sailor " + iC + " is an officer now");
}
