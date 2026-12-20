// Mod "jump": X = the engine jump (control ChrJump) on land.
// The engine (Location.dll p69, p70) checks the arc itself: up 3.3 m/s, forward 3.3 m/s, a hit of the collision models =
// no jump, the landing = the first point of the walking patch on the arc. Included by seadogs.c (the patch of the mod).

#define JUMP_KEY		88		// KEY_X
#define JUMP_ANIS		"|Angellica|angellica|Danielle|danielle|YokoDias|yokodias|Yokodias|armor|Armor|jessika|Jessika|man|Man|man2|Man2|man_kvl2|Man_kvl2|mush_Angellica|mush_angellica|Mush_angellica|mush_Danielle|mush_danielle|Mush_danielle|mush_Jessika|mush_jessika|Mush_jessika|mush_YokoDias|mush_yokodias|Mush_yokodias|mush_man2|Mush_man2|mush_man_kvl2|Mush_man_kvl2|mush_towngirl2|Mush_towngirl2|mush_whore|Mush_whore|mush_woman|Mush_woman|mushketer|Mushketer|mushketer_mp|Mushketer_mp|skeleton|Skeleton|swim|Swim|test|Test|towngirl|Towngirl|towngirl2|Towngirl2|towngirl3|Towngirl3|whore|Whore|woman|Woman|"

#define JUMP_COST		6.0		// s80i: energy per jump (the sprint costs 10 per second)
#define JUMP_PAUSE		0.9		// s after a jump: the key held / pressed again in the air costs nothing

#define FALL_SAFE		4.0		// s80k: m of a fall with no damage (the second floor)
#define FALL_DEAD		14.0	// m: the whole hp (five floors)
#define FALL_VMIN		7.0		// m/s down at least: a fall, not stairs or a slope
#define FALL_TP			2.0		// m in one frame: a teleport, not a fall

bool bFallHave = false;
bool bFalling = false;
float fFallY = 0.0;
float fFallPeak = 0.0;
float fFallVMax = 0.0;

bool bJumpLocked = false;		// all locks of ChrJump together (no jump animation, too tired)
bool bJumpNoAni = false;
float fJumpPause = 0.0;
bool bJumpPend = false;		// s83: the key was pressed: the energy is paid only when the hero really leaves the ground
float fJumpPendT = 0.0;
float fJumpY0 = 0.0;
bool bJumpSnd = false;		// s89: the takeoff sound of the X jump waits for the hero to leave the ground
object oJumpPup;			// s89: the jumps of the copies of other players (net): p<id>.c/y/t/v/air/fell/ani

// the key: every location load (the controls of the options are set up by then); remapping off = not saved to options.
// Also in the fight mode (FightModeControls, X is free there): Location.dll p70 reads ChrJump in the fight branch
// (no jump while a blow / recoil / draw runs).
void Jump_ApplyKeys()
{
	DeleteAttribute(&objControlsState, "map.controls.ChrJump");	// s80j: an old save brings the control code of its own run
	CI_CreateAndSetControls("PrimaryLand", "ChrJump", JUMP_KEY, 0, false);
	MapControlToGroup("ChrJump", "FightModeControls");
	bJumpLocked = false;		// the engine lock is not saved, the flag is
	LockControl("ChrJump", false);
}

// no [jump] / [fall] in the animation of the hero (musketeers, animals): the control is locked
void Jump_Check()
{
	ref mc = GetMainCharacter();
	bool bCan = false;
	if (CheckAttribute(mc, "model.animation"))
	{
		string sAni = "|" + mc.model.animation + "|";
		if (findsubstr(JUMP_ANIS, sAni, 0) >= 0) { bCan = true; }
	}
	bJumpNoAni = !bCan;
	Jump_Lock();
}

bool Jump_Tired()
{
	ref mc = GetMainCharacter();
	if (!CheckAttribute(mc, "chr_ai.energy")) { return false; }
	if (stf(mc.chr_ai.energy) < JUMP_COST) { return true; }
	return false;
}

void Jump_Lock()
{
	bool bLock = bJumpNoAni;
	if (Jump_Tired()) { bLock = true; }
	if (bLock == bJumpLocked) { return; }
	bJumpLocked = bLock;
	LockControl("ChrJump", bJumpLocked);
}

// every frame: the lock follows the energy
void Jump_Frame()
{
	float fDlt = GetEventData();
	if (fJumpPause > 0.0) { fJumpPause = fJumpPause - fDlt; }
	if (bJumpPend) { Jump_PendFrame(fDlt); }
	Jump_Lock();
	Fall_Frame(fDlt);
	Jump_PupFrame(fDlt);
}

// s89: the sounds of a jump at the character, 3D (the engine plays the same names at its jump from a ledge:
// "recoil" + "clothes" at the takeoff, "jump" / "jump_water" at the landing; its X jump has no takeoff sound)
void Jump_Snd(ref chr, int iKind)
{
	float x, y, z;
	if (!GetCharacterPos(chr, &x, &y, &z)) { return; }
	if (iKind == 0)
	{
		Play3DSound("recoil", x, y + 1.0, z);
		Play3DSound("clothes", x, y + 1.0, z);
		return;
	}
	string sSnd = "jump";
	if (CheckAttribute(loadedLocation, "environment.sea"))
	{
		if (loadedLocation.environment.sea == "true" && y < 0.6) { sSnd = "jump_water"; }
	}
	Play3DSound(sSnd, x, y + 1.0, z);
}

// s89: the copies of other players (net game / coop) do not jump in the engine (they are put where their player is):
// the takeoff = the animation "jump" (or "fall") has come; the landing = the height stops falling. The height of a copy
// comes by packets (a step at each), so the speed is taken between two changes of it, not per frame.
// s89b: the coop host sees the players as their officers (NSClients[w].Coop.Char, the animation in CoopAnimCur)
void Jump_PupFrame(float fDlt)
{
	if (fDlt <= 0.0) { return; }
	if (!IsEntity(loadedLocation)) { return; }
	int w;
	int iP;
	for (w = 0; w < NET_MAXPLAYERS; w++)
	{
		if (bNetLandActive)
		{
			iP = -1;
			if (CheckAttribute(&NCClients[w], "LandChr")) { iP = sti(NCClients[w].LandChr); }
			Jump_PupOne("p" + w, iP, w, fDlt);
		}
		iP = -1;
		if (CheckAttribute(&NSClients[w], "Use") && CheckAttribute(&NSClients[w], "Coop.Char"))
		{
			if (sti(NSClients[w].Use)) { iP = sti(NSClients[w].Coop.Char); }
		}
		Jump_PupOne("h" + w, iP, -1, fDlt);
	}
}

// s91: the ms since the last name "jump" of a copy (-1: none within 5 s)
int Jump_TkAgo(aref ar, int iNow)
{
	if (!CheckAttribute(ar, "tk")) { return -1; }
	int iAgo = iNow - sti(ar.tk);
	if (iAgo < 0 || iAgo > 5000) { return -1; }
	return iAgo;
}

// w >= 0: the puppet of the net player w (NetLandID, NetLandAnimCur); w < 0: the officer of a coop player (CoopAnimCur)
void Jump_PupOne(string sP, int iP, int w, float fDlt)
{
	if (iP < 0 || iP >= TOTAL_CHARACTERS) { DeleteAttribute(&oJumpPup, sP); return; }
	if (iP == GetMainCharacterIndex()) { DeleteAttribute(&oJumpPup, sP); return; }
	ref ch = &Characters[iP];
	bool bOk = false;
	if (w >= 0)
	{
		if (CheckAttribute(ch, "NetLandID")) { if (sti(ch.NetLandID) == w) { bOk = true; } }
	}
	else
	{
		if (CheckAttribute(ch, "CoopAnimCur")) { bOk = true; }
	}
	if (bOk) { if (!IsEntity(ch)) { bOk = false; } }
	if (bOk) { if (CheckAttribute(ch, "NetLandDead")) { if (sti(ch.NetLandDead)) { bOk = false; } } }
	if (bOk) { if (LAi_IsDead(ch)) { bOk = false; } }
	float x, y, z;
	if (bOk) { if (!GetCharacterPos(ch, &x, &y, &z)) { bOk = false; } }
	if (!bOk) { DeleteAttribute(&oJumpPup, sP); return; }
	string sAni = "";
	if (w >= 0)
	{
		if (CheckAttribute(ch, "NetLandAnimCur")) { sAni = ch.NetLandAnimCur; }
	}
	else
	{
		sAni = ch.CoopAnimCur;
	}
	bool bNew = true;
	if (CheckAttribute(&oJumpPup, sP + ".c")) { if (sti(oJumpPup.(sP).c) == iP) { bNew = false; } }
	if (bNew)
	{
		DeleteAttribute(&oJumpPup, sP);
		oJumpPup.(sP).c = iP;
		oJumpPup.(sP).y = y;
		oJumpPup.(sP).t = 0.0;
		oJumpPup.(sP).v = 0.0;
		oJumpPup.(sP).vmin = 0.0;
		oJumpPup.(sP).air = 0;
		oJumpPup.(sP).fell = 0;
		oJumpPup.(sP).ani = sAni;
		oJumpPup.(sP).wy = y;
		oJumpPup.(sP).wt = 0.0;
		oJumpPup.(sP).g = y;
		oJumpPup.(sP).cool = 1.0;
		oJumpPup.(sP).pi = 0.1;
		oJumpPup.(sP).jg = -1000.0;
		return;
	}
	aref ar;
	makearef(ar, oJumpPup.(sP));
	string sOld = ar.ani;
	ar.ani = sAni;
	// s91: a trace of the animations of a copy around its jumps (who plays the landing twice): the name of its player and
	// what the game plays on it, with the ms since the last name "jump"
	int iNowJ = Net_GetTickCount();
	if (sAni != sOld)
	{
		if (sAni == "jump") { ar.tk = iNowJ; }
		if (findSubStr(sAni, "jump", 0) >= 0 || findSubStr(sAni, "fall", 0) >= 0 || findSubStr(sOld, "fall", 0) >= 0)
		{
			Trace("JUMPA: " + ch.id + " name " + sOld + " -> " + sAni + " at " + Jump_TkAgo(ar, iNowJ));
		}
	}
	string sEng = NetLand_GetAnim(ch, 0);
	string sEngOld = "";
	if (CheckAttribute(ar, "ea")) { sEngOld = ar.ea; }
	if (sEng != sEngOld)
	{
		ar.ea = sEng;
		// s91b: on a coop officer the game ends [jump] (~0.8 s, no pause in the air on a copy) with idle, not [fall_land]:
		// the name "fall_land" then came on the ground and was not played (no landing on the screen of the host). The end of
		// [jump] = the landing of its player (his jump lasts as long): the landing plays here, once (the names / JumpLandAt that
		// come then see [fall_land] playing and do not start it again)
		if (sEngOld == "jump" && findSubStr(sEng, "fall", 0) < 0)
		{
			if (sAni == "jump" || sAni == "fall_land")
			{
				CharacterPlayAction(ch, "fall_land");
				ar.ea = "fall_land";
				Trace("JUMPA: " + ch.id + " the game ended the jump with " + sEng + ": fall_land played at " + Jump_TkAgo(ar, iNowJ));
			}
		}
		if (findSubStr(sEng, "jump", 0) >= 0 || findSubStr(sEng, "fall", 0) >= 0 || findSubStr(sEngOld, "fall", 0) >= 0 || findSubStr(sEngOld, "jump", 0) >= 0)
		{
			Trace("JUMPA: " + ch.id + " game " + sEngOld + " -> " + sEng + " at " + Jump_TkAgo(ar, iNowJ));
		}
	}
	int iAir = sti(ar.air);
	int iFell = sti(ar.fell);
	float fT = stf(ar.t) + fDlt;		// s since the last change of the height
	float fDy = y - stf(ar.y);
	bool bMoved = false;
	if (fDy > 0.005 || fDy < -0.005) { bMoved = true; }
	if (fDy > FALL_TP || fDy < -FALL_TP)
	{
		// a teleport: no jump
		ar.y = y; ar.t = 0.0; ar.v = 0.0; ar.vmin = 0.0; ar.air = 0; ar.fell = 0;
		ar.wy = y; ar.wt = 0.0; ar.g = y;
		return;
	}
	// s90: the speed between two packets jumped from -47 to 0 m/s (packets come unevenly): false falls and landings,
	// so the landing animation played twice and more. Now the speed is taken over a window of 0.12 s at least.
	if (!CheckAttribute(ar, "wy")) { ar.wy = y; ar.wt = 0.0; ar.g = y; ar.cool = 1.0; ar.pi = 0.1; ar.jg = -1000.0; }
	float fPI = stf(ar.pi);		// the mean time between two heights (packets)
	float fCool = stf(ar.cool) + fDlt;
	ar.cool = fCool;
	float fWT = stf(ar.wt) + fDlt;
	float fV = stf(ar.v);
	bool bSample = false;
	if (bMoved)
	{
		if (iAir == 1)
		{
			// s89b: the longest pause between two heights in the air: the next packet may come that late
			if (!CheckAttribute(ar, "gap")) { ar.gap = 0.0; }
			if (fT > stf(ar.gap)) { ar.gap = fT; }
		}
		float fTP = fT;
		if (fTP > 0.5) { fTP = 0.5; }
		fPI = fPI * 0.8 + fTP * 0.2;
		ar.pi = fPI;
		ar.y = y;
		fT = 0.0;
		if (fWT >= 0.12)
		{
			fV = (y - stf(ar.wy)) / fWT;
			ar.wy = y;
			fWT = 0.0;
			bSample = true;
		}
	}
	else
	{
		if (fT > 0.3) { ar.wy = y; fWT = 0.0; fV = 0.0; }	// standing: the window starts again
	}
	ar.wt = fWT;
	ar.t = fT;
	ar.v = fV;
	bool bTake = false;
	if (sAni != sOld)
	{
		if (sAni == "jump")
		{
			// s90d: the name "jump" is sent again every 250 ms: one sent before the landing comes after it
			if (fCool > 0.4) { bTake = true; }		// s91b: 0.7 s lost the jumps in a row
		}
	}
	if (iAir == 0)
	{
		// the ground: the height where the copy walks (it goes up and down slopes and stairs with it)
		float fG = stf(ar.g);
		if (y > fG) { fG = y; }
		if (!bMoved && fT > 0.3) { fG = y; }
		if (bSample)
		{
			if (fV > -2.0) { fG = y; }
		}
		ar.g = fG;
		if (bTake) { Jump_Snd(ch, 0); }
		bool bGo = bTake;
		if (bSample && fCool > 0.6)
		{
			// a fall from a ledge: fast down and already 0.8 m below the ground
			if (fV < -3.0)
			{
				if (fG - y > 0.8) { bGo = true; }
			}
		}
		if (bGo)
		{
			iAir = 1;
			iFell = 0;
			ar.vmin = 0.0;
			ar.tair = 0.0;
			ar.gap = 0.0;
			ar.jg = -1000.0;
			if (bTake) { ar.jg = fG; }		// a jump: it lands at the height it left (or lower)
		}
		ar.air = iAir;
		ar.fell = iFell;
		return;
	}
	float fAirT = stf(ar.tair) + fDlt;
	ar.tair = fAirT;
	float fVMin = stf(ar.vmin);
	if (bSample && fV < fVMin) { fVMin = fV; ar.vmin = fVMin; }
	if (fVMin < -2.0) { iFell = 1; }
	bool bLand = false;
	// s90: the wait for a still height = 2 mean packet times (was 1.5 x the longest gap, up to 0.4 s: the landing was late)
	float fWait = fPI * 2.0;
	if (fWait < 0.12) { fWait = 0.12; }
	if (fWait > 0.3) { fWait = 0.3; }
	float fJG = stf(ar.jg);
	if (iFell == 1 && fAirT > 0.3)
	{
		// the fall has slowed (on the ground: stairs and slopes still go down) or the height stands still
		if (bSample)
		{
			if (fV > fVMin * 0.55) { bLand = true; }
		}
		if (!bMoved && fT > fWait) { bLand = true; }
		// a jump: back at the height it left = on the ground at once
		if (bMoved && fJG > -999.0)
		{
			if (y <= fJG + 0.1) { bLand = true; }
		}
	}
	if (fJG > -999.0 && fAirT > 0.5 && !bMoved)
	{
		// a jump onto something higher: no real fall, the height stands still
		float fWait2 = fWait;
		if (fWait2 < 0.25) { fWait2 = 0.25; }
		if (fT > fWait2) { bLand = true; }
	}
	if (bLand)
	{
		Jump_Snd(ch, 1);
		ch.JumpLandAt = Net_GetTickCount();
		Trace("JUMP: copy " + ch.id + " at " + Jump_TkAgo(ar, Net_GetTickCount()) + " ms landed after " + fAirT + " s, fall " + fVMin + " m/s, now " + fV + ", still " + fT + " s");
		iAir = 0;
		iFell = 0;
		ar.cool = 0.0;
		ar.jg = -1000.0;
		ar.g = y;
		ar.wy = y;
		ar.wt = 0.0;
	}
	if (fAirT > 4.0) { iAir = 0; iFell = 0; }
	ar.air = iAir;
	ar.fell = iFell;
}

// s80k: the fall damage. The height from the last point the hero stood on or rose to, down to the point the fall stops.
// Single player and the coop host only; no damage into the sea.
void Fall_Frame(float fDlt)
{
	if (fDlt <= 0.0) { return; }
	ref mc = GetMainCharacter();
	if (!IsEntity(loadedLocation) || bNetLandActive || bNetClientConnected || LAi_IsDead(mc)) { bFallHave = false; return; }
	float x, y, z;
	if (!GetCharacterPos(mc, &x, &y, &z)) { bFallHave = false; return; }
	if (!bFallHave)
	{
		bFallHave = true;
		bFalling = false;
		fFallY = y;
		fFallPeak = y;
		fFallVMax = 0.0;
		return;
	}
	float fDy = y - fFallY;
	fFallY = y;
	if (fDy > FALL_TP || fDy < -FALL_TP)
	{
		bFalling = false;
		fFallPeak = y;
		fFallVMax = 0.0;
		return;
	}
	float fV = fDy / fDlt;
	if (fV < -1.5)
	{
		bFalling = true;
		if (-fV > fFallVMax) { fFallVMax = -fV; }
		return;
	}
	if (bFalling)
	{
		bFalling = false;
		Fall_Land(mc, fFallPeak - y, fFallVMax, y);
	}
	fFallVMax = 0.0;
	fFallPeak = y;
}

void Fall_Land(ref mc, float fH, float fV, float fY)
{
	if (fH < 2.0) { return; }
	Trace("FALL: " + fH + " m, " + fV + " m/s down, at y " + fY);
	if (fV < FALL_VMIN) { return; }
	if (fH <= FALL_SAFE) { return; }
	if (CheckAttribute(loadedLocation, "environment.sea"))
	{
		if (loadedLocation.environment.sea == "true" && fY < 0.6) { Trace("FALL: into the sea"); return; }
	}
	if (!CheckAttribute(mc, "chr_ai.hp_max")) { return; }
	float fMax = stf(mc.chr_ai.hp_max);
	float fDmg = fMax * (fH - FALL_SAFE) / (FALL_DEAD - FALL_SAFE);
	if (fH >= FALL_DEAD) { fDmg = fMax * 2.0; }
	LAi_ApplyCharacterDamage(mc, makeint(fDmg + 0.5));
	LAi_CheckKillCharacter(mc);
	Trace("FALL: damage " + fDmg + " of " + fMax);
}

// s80i: a jump costs energy (the key is locked below JUMP_COST)
void Jump_Pay()
{
	if (fJumpPause > 0.0) { return; }
	if (bJumpLocked) { return; }
	ref mc = GetMainCharacter();
	if (!CheckAttribute(mc, "chr_ai.energy")) { return; }
	if (LAi_IsDead(mc)) { return; }
	if (LAi_IsFightMode(mc))
	{
		int iPk = SendMessage(mc, "ls", MSG_CHARACTER_EX_MSG, "GetFightState");
		if ((iPk % 256) != 0) { return; }		// a blow / recoil runs: p70 refuses the jump
	}
	float x, y, z;
	if (!GetCharacterPos(mc, &x, &y, &z)) { return; }
	bJumpPend = true;
	bJumpSnd = true;
	fJumpPendT = 0.0;
	fJumpY0 = y;
	fJumpPause = JUMP_PAUSE;
}

// s83: the engine may refuse the jump (a wall on the arc, a blow runs): the energy goes only when the hero rose 0.25 m
// within half a second of the press (the jump goes up at 3.3 m/s)
void Jump_PendFrame(float fDlt)
{
	ref mc = GetMainCharacter();
	float x, y, z;
	fJumpPendT = fJumpPendT + fDlt;
	if (!GetCharacterPos(mc, &x, &y, &z)) { bJumpPend = false; bJumpSnd = false; return; }
	if (bJumpSnd) { if (y - fJumpY0 > 0.04) { bJumpSnd = false; Jump_Snd(mc, 0); } }
	if (y - fJumpY0 > 0.25)
	{
		bJumpPend = false;
		if (!CheckAttribute(mc, "chr_ai.energy")) { return; }
		float fE = stf(mc.chr_ai.energy) - JUMP_COST;
		if (fE < 0.0) { fE = 0.0; }
		mc.chr_ai.energy = fE;
		Trace("JUMP: jump, energy " + fE);
		return;
	}
	if (fJumpPendT > 0.5)
	{
		bJumpPend = false;
		bJumpSnd = false;
		fJumpPause = 0.0;
		Trace("JUMP: no jump, no energy paid");
	}
}

void Jump_OnLocation()
{
	bFallHave = false;
	bJumpPend = false;
	bJumpSnd = false;
	DeleteAttribute(&oJumpPup, "");
	Jump_ApplyKeys();
	Jump_Check();
}

// the model can change in a location (a musket taken): checked again when the hero starts to walk
void Jump_CtrlOn()
{
	string sCtl = GetEventData();
	if (sCtl == "ChrForward") { Jump_Check(); }
	if (sCtl == "ChrJump") { Jump_Pay(); }
}
