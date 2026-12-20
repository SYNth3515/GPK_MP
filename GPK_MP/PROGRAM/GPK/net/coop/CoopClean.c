// COOP s49v: "Кооп: Офицеры". Loaded by interface\BaseInterface.c (CoopBoot_Clean) after the load of a save of a coop game with
// no coop server (a single player game), unloaded at once. The officers of the players (the passengers "CoopOff_<nick>") leave
// every location and take the things of the save back, the hero wears his own skin again (pchar.CoopMPSkin stays: the next coop
// game puts the net skin on again), the immortality of the admin menu goes. The location of the save is loaded after this (no
// bodies now): the attributes alone. No #include, no default: (a segment, see net\coop\CoopHost.c)

void CoopClean_Event()
{
	int i, iC;
	int iOffN = 0;
	// a save of s49l keeps the officer of a player in a slot of the boarders
	for (i=1; i<4; i++)
	{
		iC = GetOfficersIndex(pchar, i);
		if (iC < 0) { continue; }
		if (!CheckAttribute(&Characters[iC], "CoopNick")) { continue; }
		SetOfficersIndex(pchar, i, -1);
	}
	int iQ = GetPassengersQuantity(pchar);
	for (i=0; i<iQ; i++)
	{
		iC = GetPassenger(pchar, i);
		if (iC < 0) { continue; }
		if (!CheckAttribute(&Characters[iC], "CoopNick")) { continue; }
		CoopClean_Officer(&Characters[iC]);
		iOffN++;
	}
	// s61: the helm of a player on a ship (ship.dll p65): the ship is the AI one again
	for (i=0; i<COMPANION_MAX; i++)
	{
		iC = GetCompanionIndex(pchar, i);
		if (iC < 0) { continue; }
		DeleteAttribute(&Characters[iC], "CoopHelm");
		DeleteAttribute(&Characters[iC], "CoopSail");
	}
	int iSkin = 0;
	if (CheckAttribute(pchar, "CoopOrig.model"))
	{
		pchar.model = pchar.CoopOrig.model;
		pchar.model.animation = pchar.CoopOrig.animation;
		if (CheckAttribute(pchar, "CoopOrig.height")) { pchar.model.height = pchar.CoopOrig.height; }
		DeleteAttribute(pchar, "CoopOrig");
		iSkin = 1;
	}
	if (CheckAttribute(pchar, "CoopGod"))
	{
		bool bWas = false;
		if (CheckAttribute(pchar, "CoopGodWas")) { if (sti(pchar.CoopGodWas) == 1) { bWas = true; } }
		LAi_SetImmortal(pchar, bWas);
		DeleteAttribute(pchar, "CoopGod");
		DeleteAttribute(pchar, "CoopGodWas");
	}
	Trace("COOP s49v: a save of a coop game without the server: " + iOffN + " officers of the players leave, own skin " + iSkin + " (" + pchar.model + ")");
}

// as CoopLand_StaleRelease + CoopLand_OffUndress of net\coop\CoopHostLand.c, without a body
void CoopClean_Officer(ref ch)
{
	if (CheckAttribute(ch, "CoopDrv"))
	{
		float fMax = LAi_GetCharacterMaxHP(ch);
		float fHP = LAi_GetCharacterHP(ch);
		if (CheckAttribute(ch, "CoopHPMaxHad")) { fMax = stf(ch.CoopHPMaxHad); }
		if (CheckAttribute(ch, "CoopHPHad")) { fHP = stf(ch.CoopHPHad); }
		if (CheckAttribute(ch, "CoopCliHPMax"))
		{
			fMax = stf(ch.CoopCliHPMax);
			fHP = fMax;
			if (CheckAttribute(ch, "CoopCliHP")) { fHP = stf(ch.CoopCliHP); }
		}
		if (fMax < 1.0) { fMax = 1.0; }
		if (fMax > 3000.0) { fMax = 100.0; }
		if (fHP < 1.0) { fHP = 1.0; }
		if (fHP > fMax) { fHP = fMax; }
		LAi_SetHP(ch, fHP, fMax);
	}
	DeleteAttribute(ch, "CoopDrv");
	DeleteAttribute(ch, "NetLandBotPup");
	DeleteAttribute(ch, "CoopHPSet");
	DeleteAttribute(ch, "CoopRearmAt");
	DeleteAttribute(ch, "CoopT");
	DeleteAttribute(ch, "CoopNcX");		// s66: ship.dll p66
	DeleteAttribute(ch, "CoopNcY");
	DeleteAttribute(ch, "CoopNcZ");
	DeleteAttribute(ch, "CoopNcAy");
	DeleteAttribute(ch, "CoopTpGen");
	DeleteAttribute(ch, "CoopNcVY");		// s67
	DeleteAttribute(ch, "CoopNcSentAt");
	DeleteAttribute(ch, "CoopPNc");
	DeleteAttribute(ch, "CoopBrArmed");
	DeleteAttribute(ch, "CoopBrBoom");
	if (CheckAttribute(ch, "CoopChgFix")) { DeleteAttribute(ch, "CoopChgFix"); DeleteAttribute(ch, "ShipCannonChargeType"); }
	if (CheckAttribute(ch, "CoopImm")) { DeleteAttribute(ch, "CoopImm"); LAi_SetImmortal(ch, false); }
	if (CheckAttribute(ch, "CoopGodImm")) { DeleteAttribute(ch, "CoopGodImm"); LAi_SetImmortal(ch, false); }		// s64
	DeleteAttribute(ch, "CoopNpcBlkD");
	DeleteAttribute(ch, "CoopNpcBlkDB");
	DeleteAttribute(ch, "CoopNpcShotD");
	DeleteAttribute(ch, "CoopBlkOn");
	DeleteAttribute(ch, "CoopBodyKey");
	DeleteAttribute(ch, "CoopAnimSeq");
	DeleteAttribute(ch, "CoopAnimCur");
	DeleteAttribute(ch, "CoopClearAt");
	DeleteAttribute(ch, "CoopFightTry");
	ch.location = "none";
	ch.location.group = "";
	ch.location.locator = "";
	CoopClean_Undress(ch);
	Trace("COOP s49v: the officer " + ch.id + " leaves the location of the save, " + ch.model + ", hp " + LAi_GetCharacterHP(ch) + " / " + LAi_GetCharacterMaxHP(ch));
}

void CoopClean_Undress(ref ch)
{
	if (!CheckAttribute(ch, "CoopDress.model")) { return; }
	int i;
	RemoveCharacterEquip(ch, BLADE_ITEM_TYPE);
	RemoveCharacterEquip(ch, GUN_ITEM_TYPE);
	if (CheckAttribute(ch, "CoopGave"))
	{
		aref arG;
		makearef(arG, ch.CoopGave);
		int iNum = GetAttributesNum(arG);
		string sGave = "";
		for (i=0; i<iNum; i++)
		{
			if (sGave != "") { sGave = sGave + ","; }
			sGave = sGave + GetAttributeName(GetAttributeN(arG, i));
		}
		DeleteAttribute(ch, "CoopGave");
		int iLen = strlen(sGave);
		int iFrom = 0;
		bool bEnd = false;
		string sIt = "";
		for (i=0; i<=iLen; i++)
		{
			bEnd = false;
			if (i == iLen) { bEnd = true; }
			else { if (strcut(sGave, i, i) == ",") { bEnd = true; } }
			if (!bEnd) { continue; }
			if (i > iFrom)
			{
				sIt = strcut(sGave, iFrom, i - 1);
				if (CheckCharacterItem(ch, sIt)) { TakeItemFromCharacter(ch, sIt); }
			}
			iFrom = i + 1;
		}
	}
	ch.model = ch.CoopDress.model;
	ch.model.animation = ch.CoopDress.ani;
	DeleteAttribute(ch, "model.animfile");
	if (CheckAttribute(ch, "CoopDress.mush"))
	{
		DeleteAttribute(ch, "isMusketer");
		DeleteAttribute(ch, "MusketerDistance");
	}
	string sOldB = "";
	string sOldG = "";
	if (CheckAttribute(ch, "CoopDress.blade")) { sOldB = ch.CoopDress.blade; }
	if (CheckAttribute(ch, "CoopDress.gun")) { sOldG = ch.CoopDress.gun; }
	if (sOldB != "") { if (CheckCharacterItem(ch, sOldB)) { EquipCharacterByItem(ch, sOldB); } }
	if (sOldG != "") { if (CheckCharacterItem(ch, sOldG)) { EquipCharacterByItem(ch, sOldG); } }
	DeleteAttribute(ch, "NetLandMushTied");
	DeleteAttribute(ch, "NetLandMushTie");
	DeleteAttribute(ch, "CoopDress");
}
