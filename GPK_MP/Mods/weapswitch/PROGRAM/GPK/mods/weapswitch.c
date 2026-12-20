// Mod "weapswitch": key 2 = sabre and pistol, key 3 = musket; the musket on the back.
// Single player / coop host: SetMainCharacterToMushketer (replaced by the mod: a hero without a "_mush" twin model keeps
// his model, gets the animation of the musketeer of his skeleton (model.animfile = mush_<anim>, as the net game) and the
// musket in the right hand ("GunBelt" 2 with the angles of net\Land.c, sent again every WSW_HAND_MS).
// Coop client: the officer in the save of the host wears the musket / the pistol (NSC_COOP_ITEMACT 1, as the F2 window).
// Included by seadogs.c (the patch of the mod).

#define WSW_LOCATOR		"Mush_Back"
#define WSW_REFIGHT_MS	400
#define WSW_HAND_MS		150		// s90: was 500 (the fight mode put the saber into the hand with the musket that long)
#define WSW_STAGE_MS	420		// each half of the change (the hand to the back / the musket to the hands)
#define WSW_TIE			65536	// s80i: tied with 0x10000 + item index: blade.dll p79 keeps them on an action change
#define WSW_BACK_MS		1000	// the back is checked so often (tied again when the model / the gun / the musket changed)
#define WSW_REACH		"|Angellica|angellica|Danielle|danielle|YokoDias|yokodias|Yokodias|armor|Armor|jessika|Jessika|man|Man|man2|Man2|man_kvl2|Man_kvl2|skeleton|Skeleton|swim|Swim|test|Test|towngirl|Towngirl|towngirl2|Towngirl2|towngirl3|Towngirl3|whore|Whore|woman|Woman|"
#define WSW_TAKE		"|mush_Angellica|mush_angellica|Mush_angellica|mush_Danielle|mush_danielle|Mush_danielle|mush_Jessika|mush_jessika|Mush_jessika|mush_YokoDias|mush_yokodias|Mush_yokodias|mush_man2|Mush_man2|mush_man_kvl2|Mush_man_kvl2|mush_towngirl2|Mush_towngirl2|mush_whore|Mush_whore|mush_woman|Mush_woman|mushketer|Mushketer|mushketer_mp|Mushketer_mp|"

bool bWSwRefight = false;
bool bWSwHandTick = false;
bool bWSwBackTick = false;
int iWSwBackGen = 0;		// s80j: the ticks carry their generation; a location load starts a new one (a save keeps no events)
int iWSwHandGen = 0;
string sWSwBackSig = "";
int iWSwStage = 0;			// 0 none, 1 the first half runs, 2 the second, 3 coop: the model of the host is awaited
string sWSwCoopA = "";		// s88: the second half to play when the model of the host has come
string sWSwCoopL = "";
int iWSwCoopWait = 0;
bool bWSwToMusket = false;
bool bWSwWasFight = false;
bool bWSwMoveLocked = false;
int iWSwTiedGun = -1;
int iWSwBeltGen = 0;
string sWSwTiedModel = "";	// s83: the model the pistol was tied on		// the pistol tied on the belt (item index)

// the keys: created once with the defaults; the options (RestoreKeysFromOptions) keep a key the player chose
// s80j: made again at every location load: an old save brings objControlsState with the control codes of its own run
void WSw_ApplyKeys()
{
	WSw_KeyOne("ModWeapBlade", "KEY_2");
	WSw_KeyOne("ModWeapMusket", "KEY_3");
}

void WSw_KeyOne(string sCtl, string sDef)
{
	string sKey = sDef;
	if (CheckAttribute(&objControlsState, "keygroups.PrimaryLand." + sCtl))
	{
		sKey = objControlsState.keygroups.PrimaryLand.(sCtl);
		if (sKey == "") { sKey = sDef; }
	}
	int iKey = CI_GetKeyCode(sKey);
	if (iKey < 0) { sKey = sDef; iKey = CI_GetKeyCode(sDef); }
	DeleteAttribute(&objControlsState, "map.controls." + sCtl);
	CI_CreateAndSetControls("PrimaryLand", sCtl, iKey, 0, true);
	MapControlToGroup(sCtl, "FightModeControls");
	Trace("WSW: key " + sCtl + " = " + sKey);
}

// equal strings, the case not looked at (findSubStr ignores it)
bool WSw_Is(string sA, string sB)
{
	if (strlen(sA) != strlen(sB)) { return false; }
	if (findSubStr(sA, sB, 0) == 0) { return true; }
	return false;
}

// the animation file of the musket for an animation of a skin: "" = mushketer.ani itself (the man skeleton), "-" = none
string WSw_MushFile(string sA)
{
	if (WSw_Is(sA, "man") || WSw_Is(sA, "armor") || WSw_Is(sA, "swim") || WSw_Is(sA, "skeleton")) { return ""; }
	if (WSw_Is(sA, "mushketer") || WSw_Is(sA, "mushketer_mp")) { return ""; }
	if (WSw_Is(sA, "woman") || WSw_Is(sA, "towngirl")) { return "mush_woman"; }
	if (WSw_Is(sA, "towngirl2")) { return "mush_towngirl2"; }
	if (WSw_Is(sA, "jessika")) { return "mush_Jessika"; }
	if (WSw_Is(sA, "YokoDias")) { return "mush_YokoDias"; }
	if (WSw_Is(sA, "Angellica")) { return "mush_Angellica"; }
	if (WSw_Is(sA, "Danielle")) { return "mush_Danielle"; }
	if (WSw_Is(sA, "man2")) { return "mush_man2"; }
	if (WSw_Is(sA, "man_kvl2")) { return "mush_man_kvl2"; }
	if (WSw_Is(sA, "whore")) { return "mush_whore"; }
	return "-";
}

bool WSw_IsMushItem(string sId)
{
	if (sId == "mushket") { return true; }
	if (sId == "mushket2x2") { return true; }
	return false;
}

bool WSw_Holds()
{
	if (!CheckAttribute(pchar, "model.animation")) { return false; }
	if (pchar.model.animation == "mushketer") { return true; }
	return false;
}

// the musket the hero would take (single player): the remembered one, else any he carries
string WSw_MusketId()
{
	if (CheckAttribute(pchar, "ModWSw.Mushket"))
	{
		if (GetCharacterItem(pchar, pchar.ModWSw.Mushket) > 0) { return pchar.ModWSw.Mushket; }
	}
	if (GetCharacterItem(pchar, "mushket2x2") > 0) { return "mushket2x2"; }
	if (GetCharacterItem(pchar, "mushket") > 0) { return "mushket"; }
	return "";
}

// coop client: a musket (bMusket) or a pistol among the things of the officer (NCCoopIt, filled before)
string WSw_CoopFind(bool bMusket)
{
	if (bMusket)
	{
		if (CheckAttribute(pchar, "ModWSw.Mushket"))
		{
			if (CheckAttribute(&NCCoopIt, "items." + pchar.ModWSw.Mushket)) { return pchar.ModWSw.Mushket; }
		}
		if (CheckAttribute(&NCCoopIt, "items.mushket2x2")) { return "mushket2x2"; }
		if (CheckAttribute(&NCCoopIt, "items.mushket")) { return "mushket"; }
		return "";
	}
	if (CheckAttribute(&NCCoopIt, "equip.gunbelt")) { return NCCoopIt.equip.gunbelt; }		// s87: the pistol of the belt the host keeps
	if (CheckAttribute(pchar, "ModWSw.CoopGun"))
	{
		if (CheckAttribute(&NCCoopIt, "items." + pchar.ModWSw.CoopGun)) { return pchar.ModWSw.CoopGun; }
	}
	aref arI;
	makearef(arI, NCCoopIt.items);
	int n = GetAttributesNum(arI);
	for (int i = 0; i < n; i++)
	{
		string sId = GetAttributeName(GetAttributeN(arI, i));
		if (WSw_IsMushItem(sId)) { continue; }
		int k = GetItemIndex(sId);
		if (k < 0) { continue; }
		if (!CheckAttribute(&Items[k], "groupID")) { continue; }
		if (Items[k].groupID == GUN_ITEM_TYPE) { return sId; }
	}
	return "";
}

// the musket the back shows: "" = none
string WSw_BackMusket()
{
	if (WSw_Holds()) { return ""; }
	if (bNetClientConnected)
	{
		if (!bNCCoop) { return ""; }
		if (CheckAttribute(&NCCoopIt, "items.mushket2x2")) { return "mushket2x2"; }
		if (CheckAttribute(&NCCoopIt, "items.mushket")) { return "mushket"; }
		return "";
	}
	return WSw_MusketId();
}

// the musket on the back: shown while the hero carries it and does not hold it
void WSw_Back()
{
	if (!IsEntity(pchar)) { return; }
	int iM = GetItemIndex("mushket");
	int iM2 = GetItemIndex("mushket2x2");
	if (iM >= 0) { SendMessage(pchar, "lsl", MSG_CHARACTER_EX_MSG, "UntieItem", WSW_TIE + iM); }
	if (iM2 >= 0) { SendMessage(pchar, "lsl", MSG_CHARACTER_EX_MSG, "UntieItem", WSW_TIE + iM2); }
	// s83: the same pistol on the same model stays tied (untie + tie at once lost its texture: a bare metal pistol)
	bool bKeepGun = false;
	string sKeepG = WSw_StowedGun();
	if (iWSwTiedGun >= 0 && sKeepG != "")
	{
		if (GetItemIndex(sKeepG) == iWSwTiedGun && sWSwTiedModel == pchar.model) { bKeepGun = true; }
	}
	if (!bKeepGun)
	{
		if (iWSwTiedGun >= 0) { SendMessage(pchar, "lsl", MSG_CHARACTER_EX_MSG, "UntieItem", WSW_TIE + iWSwTiedGun); }
		iWSwTiedGun = -1;
		WSw_BeltGun();
	}
	string sM = WSw_BackMusket();
	if (sM == "") { return; }
	int iI = GetItemIndex(sM);
	if (iI < 0) { return; }
	string sModel = "mushket";		// the engine looks in RESOURCE\MODELS\Ammo itself (s80h: "Ammo\" here gave Ammo\Ammo\...)
	if (CheckAttribute(&Items[iI], "model")) { sModel = Items[iI].model; }
	SendMessage(pchar, "lslss", MSG_CHARACTER_EX_MSG, "TieItem", WSW_TIE + iI, sModel, WSW_LOCATOR);
}

// the pistol the hero put away for the musket: "" = none
string WSw_StowedGun()
{
	if (!WSw_Holds()) { return ""; }
	string sG = "";
	if (bNetClientConnected)
	{
		if (!bNCCoop) { return ""; }
		sG = WSw_CoopFind(false);
		return sG;
	}
	if (!CheckAttribute(pchar, "IsMushketer.LastGunID")) { return ""; }
	sG = pchar.IsMushketer.LastGunID;
	if (sG == "") { return ""; }
	if (GetCharacterItem(pchar, sG) <= 0) { return ""; }
	return sG;
}

// s80i: the musket in the hands, the pistol stays on the belt (the blade entity shows only the gun worn)
void WSw_BeltGun()
{
	string sG = WSw_StowedGun();
	if (sG == "") { return; }
	int iG = GetItemIndex(sG);
	if (iG < 0) { return; }
	if (!CheckAttribute(&Items[iG], "model")) { return; }
	iWSwTiedGun = iG;
	sWSwTiedModel = pchar.model;
	// s80k: own locator (the Gun_Belt of a "_mush" twin model is the right hand)
	SendMessage(pchar, "lslss", MSG_CHARACTER_EX_MSG, "TieItem", WSW_TIE + iG, Items[iG].model, "WSw_GunBelt");
	// s84: tied while the same pistol model was still in the hand it shares that model, and the hand's model takes the
	// textures away with it (a bare metal pistol): untied and tied once more when the hand has let it go
	iWSwBeltGen = iWSwBeltGen + 1;
	PostEvent("WSw_BeltRe", 1000, "ll", iWSwBeltGen, 0);
}

void WSw_BeltRe()
{
	int iGen = GetEventData();
	int iSt = GetEventData();
	if (iGen != iWSwBeltGen || iWSwTiedGun < 0 || !IsEntity(pchar)) { return; }
	if (!CheckAttribute(&Items[iWSwTiedGun], "model")) { return; }
	if (iSt == 0)
	{
		SendMessage(pchar, "lsl", MSG_CHARACTER_EX_MSG, "UntieItem", WSW_TIE + iWSwTiedGun);
		PostEvent("WSw_BeltRe", 50, "ll", iGen, 1);
		return;
	}
	SendMessage(pchar, "lslss", MSG_CHARACTER_EX_MSG, "TieItem", WSW_TIE + iWSwTiedGun, Items[iWSwTiedGun].model, "WSw_GunBelt");
	Trace("WSW: belt pistol tied again: " + Items[iWSwTiedGun].id);
}

// s80i: the game unloads every gun it equips on the hero (EquipCharacterByItem -> LAi_GunSetUnload): the charge of the gun
// put away is kept and given back when it is taken again (not more than it holds)
void WSw_SaveCharge()
{
	if (!CheckAttribute(pchar, "equip.gun")) { return; }
	string sG = pchar.equip.gun;
	if (sG == "") { return; }
	float fCh = 0.0;
	if (CheckAttribute(pchar, "chr_ai.charge")) { fCh = stf(pchar.chr_ai.charge); }
	pchar.ModWSw.charge.(sG) = fCh;
}

void WSw_LoadCharge(string sG)
{
	if (sG == "") { return; }
	if (!CheckAttribute(pchar, "ModWSw.charge." + sG)) { return; }
	if (!CheckAttribute(pchar, "equip.gun")) { return; }
	if (pchar.equip.gun != sG) { return; }
	float fCh = stf(pchar.ModWSw.charge.(sG));
	float fMax = 0.0;
	if (CheckAttribute(pchar, "chr_ai.charge_max")) { fMax = stf(pchar.chr_ai.charge_max); }
	if (fCh > fMax) { fCh = fMax; }
	if (fCh < 0.0) { fCh = 0.0; }
	pchar.chr_ai.charge = fCh;
	if (fCh >= fMax) { pchar.chr_ai.chargeprc = "0"; }
	else { pchar.chr_ai.chargeprc = "1"; }
	Trace("WSW: charge of " + sG + " back: " + fCh);
}

// a hero without a twin model: the musket into the right hand (net\Land.c NetLand_MushHand, the angles of its skeleton)
void WSw_Hand()
{
	if (!IsEntity(pchar)) { return; }
	if (!CheckAttribute(pchar, "IsMushketer.NoTwin")) { return; }
	if (!WSw_Holds()) { return; }
	// s90: the fight mode and the shot put the saber into the right hand with the musket (Saber_hand holds the musket):
	// the saber back to the belt first (GunBelt 100: Location.dll p77), then the musket into the hand
	SendMessage(pchar, "lsl", MSG_CHARACTER_EX_MSG, "GunBelt", 100);
	SendMessage(pchar, "lsl", MSG_CHARACTER_EX_MSG, "GunBelt", NetLand_MushCodeKey(NetLand_MushKey(pchar)));
}

void WSw_HandStart()
{
	WSw_Hand();
	if (bWSwHandTick) { return; }
	if (!CheckAttribute(pchar, "IsMushketer.NoTwin")) { return; }
	bWSwHandTick = true;
	PostEvent("WSw_HandTick", WSW_HAND_MS, "l", iWSwHandGen);
}

void WSw_HandTick()
{
	int iG = GetEventData();
	if (iG != iWSwHandGen) { return; }
	bWSwHandTick = false;
	if (!CheckAttribute(pchar, "IsMushketer.NoTwin")) { return; }
	if (IsEntity(loadedLocation)) { WSw_Hand(); }
	bWSwHandTick = true;
	PostEvent("WSw_HandTick", WSW_HAND_MS, "l", iWSwHandGen);
}

bool WSw_CanAct()
{
	if (IsEntity(loadedLocation) == false) { return false; }
	if (dialogRun) { return false; }
	if (LAi_IsDead(pchar)) { return false; }
	return true;
}

void WSw_CtrlOn()
{
	string sCtl = GetEventData();
	if (sCtl == "ModWeapBlade") { WSw_Switch(false); }
	if (sCtl == "ModWeapMusket") { WSw_Switch(true); }
}

// s88: coop client: is there a change to do (the stages play before the host is asked)
bool WSw_CoopNeed(bool bMusket)
{
	NetClient_CoopItemsFill();
	string sWorn = "";
	if (CheckAttribute(&NCCoopIt, "equip.gun")) { sWorn = NCCoopIt.equip.gun; }
	if (bMusket)
	{
		if (WSw_IsMushItem(sWorn)) { return false; }
		if (WSw_CoopFind(true) == "") { Log_Info("Нет мушкета"); return false; }
		return true;
	}
	if (!WSw_IsMushItem(sWorn)) { return false; }
	return true;
}

// coop client: the host puts it on the officer (the rules of single player), the net equipment follows
void WSw_CoopSwitch(bool bMusket)
{
	NetClient_CoopItemsFill();
	string sWorn = "";
	if (CheckAttribute(&NCCoopIt, "equip.gun")) { sWorn = NCCoopIt.equip.gun; }
	if (bMusket)
	{
		if (WSw_IsMushItem(sWorn)) { return; }
		string sM = WSw_CoopFind(true);
		if (sM == "") { Log_Info("Нет мушкета"); return; }
		if (sWorn != "") { pchar.ModWSw.CoopGun = sWorn; }
		pchar.ModWSw.Mushket = sM;
		NetClient_CoopItemAct(1, sM, 1);
		Trace("WSW: coop musket " + sM);
		return;
	}
	if (!WSw_IsMushItem(sWorn)) { return; }
	pchar.ModWSw.Mushket = sWorn;
	string sG = WSw_CoopFind(false);
	if (sG == "") { NetClient_CoopItemAct(2, sWorn, 1); }
	else { NetClient_CoopItemAct(1, sG, 1); }
	Trace("WSW: coop pistol " + sG);
}

void WSw_Switch(bool bMusket)
{
	if (!WSw_CanAct()) { return; }
	if (bNetClientConnected)
	{
		if (bNCCoop) { WSw_CoopStart(bMusket); }		// s88: with the animations of the change
		else { Log_Info("В сетевом бою оружие берётся из набора в лобби"); }
		return;
	}
	bool bIsM = CheckAttribute(pchar, "IsMushketer");
	if (bIsM == bMusket) { return; }
	string sM = "";
	if (bMusket)
	{
		sM = WSw_MusketId();
		if (sM == "") { Log_Info("Нет мушкета"); return; }
		if (!CanEquipMushketOnLocation(pchar.location)) { Log_Info("Здесь мушкет не взять"); return; }
	}
	if (iWSwStage != 0) { return; }
	Event("ModWeapSwitch");		// s83: the mod "newshoot" ends its aim / reload (no handler: nothing)
	bool bFight = LAi_IsFightMode(pchar);
	if (bFight) { SendMessage(pchar, "lsl", MSG_CHARACTER_EX_MSG, "SetFightMode", 0); }	// at once: the change shows the hands
	if (bMusket) { pchar.ModWSw.Mushket = sM; }
	bWSwToMusket = bMusket;
	bWSwWasFight = bFight;
	WSw_MoveLock(true);
	iWSwStage = 1;
	string sA = "wsw_reach";
	string sL = WSW_REACH;
	if (!bMusket) { sA = "wsw_put"; sL = WSW_TAKE; }
	if (WSw_AnimIn(sL)) { WSw_PlayIdle(sA); PostEvent("WSw_Stage", WSW_STAGE_MS); }
	else { WSw_Stage(); }
	Trace("WSW: change to musket " + bMusket + " (" + sM + "), fight " + bFight);
}

// s88: coop client: the change plays as in single player (the hand to the back, the musket to the hands); the host is asked
// at the middle (WSw_Stage), the second half waits for the model he gives (stage 3)
void WSw_CoopStart(bool bMusket)
{
	if (!WSw_CoopNeed(bMusket)) { return; }
	if (iWSwStage != 0) { return; }
	Event("ModWeapSwitch");
	bool bFight = LAi_IsFightMode(pchar);
	if (bFight) { SendMessage(pchar, "lsl", MSG_CHARACTER_EX_MSG, "SetFightMode", 0); }
	bWSwToMusket = bMusket;
	bWSwWasFight = bFight;
	WSw_MoveLock(true);
	iWSwStage = 1;
	string sA = "wsw_reach";
	string sL = WSW_REACH;
	if (!bMusket) { sA = "wsw_put"; sL = WSW_TAKE; }
	if (WSw_AnimIn(sL)) { WSw_PlayIdle(sA); PostEvent("WSw_Stage", WSW_STAGE_MS); }
	else { WSw_Stage(); }
	Trace("WSW: coop change to musket " + bMusket + ", fight " + bFight);
}

// the animation file the engine uses now is in the list
bool WSw_AnimIn(string sList)
{
	string sA = Character_AnimFile(pchar);
	if (findSubStr(sList, "|" + sA + "|", 0) >= 0) { return true; }
	return false;
}

// one action as the idle (loop false: it stays on its last frame); the idles of the hero kept in ModWSw.idle
void WSw_PlayIdle(string sAct)
{
	aref arSrc, arDst;
	if (!CheckAttribute(pchar, "ModWSw.idle"))
	{
		pchar.ModWSw.idle = "";
		makearef(arDst, pchar.ModWSw.idle);
		makearef(arSrc, pchar.actions.idle);
		CopyAttributes(arDst, arSrc);
	}
	DeleteAttribute(pchar, "actions.idle");
	pchar.actions.idle.i1 = sAct;
	pchar.actions = "";
}

void WSw_IdleBack()
{
	if (!CheckAttribute(pchar, "ModWSw.idle")) { return; }
	aref arSrc, arDst;
	DeleteAttribute(pchar, "actions.idle");
	pchar.actions.idle = "";
	makearef(arDst, pchar.actions.idle);
	makearef(arSrc, pchar.ModWSw.idle);
	CopyAttributes(arDst, arSrc);
	DeleteAttribute(pchar, "ModWSw.idle");
	pchar.actions = "";
}

// the hero stands while the weapon changes (a model changed during a move was not drawn until the move ended)
void WSw_MoveLock(bool bLock)
{
	if (bWSwMoveLocked == bLock) { return; }
	bWSwMoveLocked = bLock;
	LockControl("ChrForward", bLock);
	LockControl("ChrForward1", bLock);
	LockControl("ChrForward2", bLock);
	LockControl("ChrBackward", bLock);
	LockControl("ChrBackward1", bLock);
	LockControl("ChrBackward2", bLock);
	LockControl("ChrStrafeLeft", bLock);
	LockControl("ChrStrafeRight", bLock);
	LockControl("ChrJump", bLock);
}

// stage 1 ended: the model changes, the second half plays; stage 2 ended: all back
void WSw_Stage()
{
	if (iWSwStage == 3)		// s88: coop: the model of the host
	{
		if (!WSw_CanAct()) { WSw_StageEnd(); return; }
		if (WSw_AnimIn(sWSwCoopL))
		{
			iWSwStage = 2;
			WSw_PlayIdle(sWSwCoopA);
			PostEvent("WSw_Stage", WSW_STAGE_MS);
			return;
		}
		iWSwCoopWait++;
		if (iWSwCoopWait < 10) { PostEvent("WSw_Stage", 100); return; }
		WSw_StageEnd();
		return;
	}
	if (iWSwStage == 1)
	{
		iWSwStage = 2;
		if (!WSw_CanAct()) { WSw_StageEnd(); return; }
		if (bNetClientConnected)
		{
			WSw_CoopSwitch(bWSwToMusket);		// s88: the host changes the model
			sWSwBackSig = "";
			iWSwStage = 3;
			iWSwCoopWait = 0;
			sWSwCoopA = "wsw_take";
			sWSwCoopL = WSW_TAKE;
			if (!bWSwToMusket) { sWSwCoopA = "wsw_release"; sWSwCoopL = WSW_REACH; }
			PostEvent("WSw_Stage", 100);
			return;
		}
		if (bWSwToMusket)
		{
			SetMainCharacterToMushketer(pchar.ModWSw.Mushket, true);
		}
		else
		{
			if (CheckAttribute(pchar, "IsMushketer.MushketID")) { pchar.ModWSw.Mushket = pchar.IsMushketer.MushketID; }
			SetMainCharacterToMushketer("", false);
		}
		sWSwBackSig = "";
		string sA = "wsw_take";
		string sL = WSW_TAKE;
		if (!bWSwToMusket) { sA = "wsw_release"; sL = WSW_REACH; }
		if (WSw_AnimIn(sL))
		{
			WSw_PlayIdle(sA);
			PostEvent("WSw_Stage", WSW_STAGE_MS);
			return;
		}
		pchar.actions = "";
		PostEvent("WSw_Stage", 150);
		return;
	}
	WSw_StageEnd();
}

void WSw_StageEnd()
{
	iWSwStage = 0;
	WSw_IdleBack();
	WSw_MoveLock(false);
	WSw_Back();
	PostEvent("WSw_BackLater", 300);
	if (!bWSwToMusket && !bWSwWasFight)
	{
		WSw_SaberBelt();
		PostEvent("WSw_SaberBelt", 150);
		PostEvent("WSw_SaberBelt", 600);
	}
	if (bWSwWasFight)
	{
		bWSwWasFight = false;
		bWSwRefight = true;
		PostEvent("WSw_Refight", 50);
	}
}

// s80k: the musket put on the back out of the fight: the new model showed the saber in the hand (Location.dll p77:
// GunBelt 100 = the saber to the belt, GunBelt 1 = the pistol to the belt)
void WSw_SaberBelt()
{
	if (!IsEntity(pchar)) { return; }
	if (iWSwStage != 0) { return; }
	if (LAi_IsFightMode(pchar)) { return; }
	if (WSw_Holds()) { return; }
	SendMessage(pchar, "lsl", MSG_CHARACTER_EX_MSG, "GunBelt", 100);
	SendMessage(pchar, "lsl", MSG_CHARACTER_EX_MSG, "GunBelt", 1);
}

void WSw_Refight()
{
	if (!bWSwRefight) { return; }
	bWSwRefight = false;
	if (!WSw_CanAct()) { return; }
	LAi_SetFightMode(pchar, true);
}

// the back is tied again when what it shows may have changed (the model, the gun worn, the musket carried)
void WSw_BackTick()
{
	int iG = GetEventData();
	if (iG != iWSwBackGen) { return; }
	bWSwBackTick = false;
	if (IsEntity(loadedLocation))
	{
		if (iWSwStage == 0)
		{
			string sSig = pchar.model + "|" + Character_AnimFile(pchar) + "|" + WSw_BackMusket();
			if (CheckAttribute(pchar, "equip.gun")) { sSig = sSig + "|" + pchar.equip.gun; }
			sSig = sSig + "|" + WSw_StowedGun();
			if (sSig != sWSwBackSig)
			{
				sWSwBackSig = sSig;
				WSw_Back();
			}
		}
	}
	bWSwBackTick = true;
	PostEvent("WSw_BackTick", WSW_BACK_MS, "l", iWSwBackGen);
}

// s80i: a hero with a "_mush" twin model got no mushketer_mp before (a second else in SetMainCharacterToMushketer):
// mushketer.ani has no parry_1..4, so no dodge with the musket. A save made so is mended here.
void WSw_FixDodgeFile()
{
	if (bNetClientConnected) { return; }
	if (!WSw_Holds()) { return; }
	if (!CheckAttribute(pchar, "IsMushketer")) { return; }
	if (CheckAttribute(pchar, "IsMushketer.NoTwin")) { return; }
	if (CheckAttribute(pchar, "model.animfile")) { return; }
	pchar.IsMushketer.OldAnimFile = "";
	pchar.IsMushketer.TwinFile = true;
	pchar.model.animfile = "mushketer_mp";
	Characters_RefreshModel(pchar);
	Trace("WSW: musket dodge file set (old save)");
}

void WSw_OnLocation()
{
	InterfaceStates.ModWSw = 1;		// s87: the coop ties the musket on the back of the copies (net/Land.c NetLand_BackTie)
	WSw_ApplyKeys();
	if (iWSwStage != 0) { iWSwStage = 0; WSw_IdleBack(); }
	bWSwMoveLocked = true;		// s80j: the engine locks are not saved: unlocked always
	WSw_MoveLock(false);
	sWSwBackSig = "";
	sWSwTiedModel = "";		// s83: a new location = a new body: the pistol is tied again
	iWSwBackGen = iWSwBackGen + 1;
	bWSwBackTick = true;
	PostEvent("WSw_BackTick", WSW_BACK_MS, "l", iWSwBackGen);
	iWSwHandGen = iWSwHandGen + 1;
	bWSwHandTick = false;
	if (CheckAttribute(pchar, "IsMushketer.MushketID")) { pchar.ModWSw.Mushket = pchar.IsMushketer.MushketID; }
	WSw_FixDodgeFile();
	if (bNetClientConnected && bNCCoop) { NetClient_CoopItemsFill(); }
	PostEvent("WSw_BackLater", 300);
	PostEvent("WSw_BackLater", 1500);
	WSw_HandStart();
}

void WSw_BackLater()
{
	WSw_Back();
	WSw_Hand();
}

// coop client: the host sent the things of the officer again (after a wear): the back follows (the net model comes later)
void WSw_CoopRefresh()
{
	if (!bNetClientConnected || !bNCCoop) { return; }
	NetClient_CoopItemsFill();
	PostEvent("WSw_BackLater", 300);
	PostEvent("WSw_BackLater", 1500);
}
