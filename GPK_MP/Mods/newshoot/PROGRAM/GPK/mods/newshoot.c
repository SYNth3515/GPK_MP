// Mod "newshoot": Q (the fire key ChrFire) held in the fight mode = the gun drawn and aimed, the left mouse button = the shot,
// Q let go = the gun put away, G = the reload while walking / running.
// Out of the fight mode Q turns on a "pistol only" fight mode (SetFightMode without the animation, the saber put back on the
// belt at once by GunBelt 100: Location.dll p77) and leaves it after the holster.
// Location.dll p73: the player fires by the control ModShootFire (the left button here) instead of ChrFire when it exists;
// p72: the camera answers 30608 (int 1000 * its position 0..2, the point it looks at 3..5). The shot itself is the engine one
// (sound, smoke, the charge, Location_CharacterFire); LAi_CharacterFire (replaced by the mod) takes the target on the line of
// the crosshair instead of the one of the engine. Included by seadogs.c (the patch of the mod).
// The phases: 1 draw (ns_draw: the start of [Shot]), 2 aim (ns_aim_<pitch>, shots ns_shot_<pitch>), 3 holster (ns_holster:
// the end of [Shot]); their times per animation file in NS_TIMES (ms, from the .ani speeds and the fps of the .an).

#define NS_TICK_MS		100
#define NS_STUCK_MS		3000		// s84: ms in one fight state = the hero stuck
#define NS_HOP_STUCK_MS	1500		// s92: ms in a dodge (recoil / side hop, about 0.4 s each) = the hero stuck sliding
#define NS_RANGE		30.0		// m: no hit farther
#define NS_RT_PISTOL	5.0			// s80m: seconds of one loading cycle of the animation at speed 1 (gen_anims RT_PISTOL)
#define NS_RT_MUSKET	5.5			// RT_MUSKET
#define NS_MUSKET_RANGE_K	2.0		// s80k: the musket hits twice as far
#define NS_CROSS_UP_K	0.14		// the crosshair above the middle of the screen: part of the half height (over the head)
#define NS_FOVH			1.285		// the horizontal view angle of the land camera (rad)
#define NS_CAMQ			30608
#define NS_CAMSHIFT_MSG		30609		// s82: Location.dll p83: the side shift of the camera (mm, >0 left of the view)
#define NS_SHIFT_MM		450			// the aim camera: so far left of the view (third person only)
#define NS_ANIS			"|Angellica|angellica|Danielle|danielle|YokoDias|yokodias|Yokodias|armor|Armor|jessika|Jessika|man|Man|man2|Man2|man_kvl2|Man_kvl2|mush_Angellica|mush_angellica|Mush_angellica|mush_Danielle|mush_danielle|Mush_danielle|mush_Jessika|mush_jessika|Mush_jessika|mush_YokoDias|mush_yokodias|Mush_yokodias|mush_man2|Mush_man2|mush_man_kvl2|Mush_man_kvl2|mush_towngirl2|Mush_towngirl2|mush_whore|Mush_whore|mush_woman|Mush_woman|mushketer|Mushketer|mushketer_mp|Mushketer_mp|skeleton|Skeleton|swim|Swim|test|Test|towngirl|Towngirl|towngirl2|Towngirl2|whore|Whore|woman|Woman|"
#define NS_TIMES		"|Angellica:05780578|angellica:05780578|Danielle:07670933|danielle:07670933|YokoDias:08670867|yokodias:08670867|Yokodias:08670867|armor:16671800|Armor:16671800|jessika:08670867|Jessika:08670867|man:09010973|Man:09010973|man2:04000267|Man2:04000267|man_kvl2:08670867|Man_kvl2:08670867|mush_Angellica:07620381|mush_angellica:07620381|Mush_angellica:07620381|mush_Danielle:07620381|mush_danielle:07620381|Mush_danielle:07620381|mush_Jessika:07620381|mush_jessika:07620381|Mush_jessika:07620381|mush_YokoDias:07620381|mush_yokodias:07620381|Mush_yokodias:07620381|mush_man2:07620381|Mush_man2:07620381|mush_man_kvl2:07620381|Mush_man_kvl2:07620381|mush_towngirl2:07620381|Mush_towngirl2:07620381|mush_whore:07620381|Mush_whore:07620381|mush_woman:07620381|Mush_woman:07620381|mushketer:07620381|Mushketer:07620381|mushketer_mp:07620381|Mushketer_mp:07620381|skeleton:09010973|Skeleton:09010973|swim:09010973|Swim:09010973|test:05780578|Test:05780578|towngirl:15331867|Towngirl:15331867|towngirl2:06670533|Towngirl2:06670533|whore:09010973|Whore:09010973|woman:07670933|Woman:07670933|"
#define NS_HOPS			"|Angellica|angellica|Danielle|danielle|YokoDias|yokodias|Yokodias|armor|Armor|jessika|Jessika|man|Man|man2|Man2|man_kvl2|Man_kvl2|mush_Angellica|mush_angellica|Mush_angellica|mush_Danielle|mush_danielle|Mush_danielle|mush_Jessika|mush_jessika|Mush_jessika|mush_YokoDias|mush_yokodias|Mush_yokodias|mush_man2|Mush_man2|mush_man_kvl2|Mush_man_kvl2|mush_towngirl2|Mush_towngirl2|mush_whore|Mush_whore|mush_woman|Mush_woman|mushketer|Mushketer|mushketer_mp|Mushketer_mp|skeleton|Skeleton|swim|Swim|test|Test|whore|Whore|woman|Woman|"		// s84: the animations with the aiming dodges

bool bNSAim = false;		// the aim key is held
int iNSPhase = 0;			// 0 none, 1 draw, 2 aim, 3 holster
int iNSPhaseMs = 0;			// ms left of the draw / holster
int iNSPhaseAll = 0;		// s90: ms of the whole draw / holster
bool bNSPhaseGun = false;	// s90: the pistol moved in this draw / holster already
bool bNSReload = false;		// the reload runs
float fNSReloadK = 0.0;		// the charge per second (LAi_GunReloadSpeed, as the game)
int iNSReloadKi = 5;		// s80m: the speed variant of the reload actions (_k0.._k9)
float fNSReloadT = 0.0;		// s80m: seconds of the current loading cycle
float fNSReloadCycle = 5.0;	// s80m: seconds of one loading cycle = one charge
int iNSRlSlice = 0;			// s89: the part of the reload actions (_s1.._s7 = from 1/8..7/8 of the loop), 0 = the whole
string sNSRlBase = "";		// s89: the reload action the hero plays (without the part)
bool bNSTick = false;
int iNSTickGen = 0;		// s80j: a location load starts a new tick generation (a save keeps the flag, not the event)
bool bNSCross = false;
bool bNSLocked = false;
bool bNSOwnFight = false;
int iNSOffMs = 0;			// s94: the pistol mode off was refused by the engine (a dodge ran): ms of the retry, 0 = none
bool bNSOffLock = false;	// OfficersFollow (G out of the fight) locked: G reloads the musket then	// the fight mode was turned on by the mod (the pistol only)
int iNSEmpty = 0;			// ms after a shot that emptied the gun
string sNSApplied = "";
string sNSPitch = "0";
int iNSHeadIdx = -1;
bool bNSRefresh = false;
int iNSWatchGen = 0;		// s84: the watch of a stuck fight state machine (a shot that never ends froze the hero)
int iNSWatchFS = 0;
int iNSFrzKeys = 0;		// s87: the move keys held (ChrForward / ChrBackward / ChrStrafeLeft / ChrStrafeRight)
float fNSFrzX = 0.0;		// s87: where the hero stood at the last watch tick
float fNSFrzZ = 0.0;
int iNSFrzMs = 0;		// s87: ms a move key was held and the hero did not move
int iNSFrzTry = 0;		// s87: let-go tries in a row (2nd = the fight mode turned over and back)
int iNSFrzLog = 0;		// s87: traces of it (up to 20)
int iNSWatchMs = 0;		// s83: the actions were set while the fight state machine ran something: set again after it
int iNSShiftMm = 0;		// s82: the side shift of the camera sent (mm)		// s82: the character the last shot of the hero hit in the head
float fNSOx = 0.0;
float fNSOy = 0.0;
float fNSOz = 0.0;
float fNSDx = 0.0;
float fNSDy = 0.0;
float fNSDz = 1.0;
float fNSYaw = 0.0;
float fNSKDist = 0.0;
object objNSCross;		// s80m: no more used (kept: old saves have it)

// the net land duel (not coop): the shot of the game (the puppets of the others follow the fire key)
bool NS_Classic()
{
	if (bNetLandActive && !bNCCoop) { return true; }		// s86: the coop players aim like the host (the copies follow the "ns_" animations: net\Land.c NetLand_PupNsHand)
	return false;
}

// every location load: the left button fires (a remapping-off control, not in the options); G created once (remappable)
void NS_ApplyKeys()
{
	string sFire = "KEY_Q";
	if (CheckAttribute(&objControlsState, "keygroups.FightModeControls.ChrFire")) { sFire = objControlsState.keygroups.FightModeControls.ChrFire; }
	DeleteAttribute(&objControlsState, "map.controls.ModShootFire");	// s80j: an old save brings the codes of its own run
	DeleteAttribute(&objControlsState, "map.controls.ModGunAim");
	DeleteAttribute(&objControlsState, "map.controls.ModGunReload");
	if (NS_Classic()) { CI_CreateAndSetControls("FightModeControls", "ModShootFire", CI_GetKeyCode(sFire), 0, false); }
	else { CI_CreateAndSetControls("FightModeControls", "ModShootFire", CI_GetKeyCode("VK_LBUTTON"), 0, false); }
	// the aim key out of the fight mode too (the key of ChrFire, not remappable itself)
	CI_CreateAndSetControls("PrimaryLand", "ModGunAim", CI_GetKeyCode(sFire), 0, false);
	MapControlToGroup("ModGunAim", "FightModeControls");
	string sRl = "KEY_G";
	if (CheckAttribute(&objControlsState, "keygroups.FightModeControls.ModGunReload"))
	{
		sRl = objControlsState.keygroups.FightModeControls.ModGunReload;
		if (sRl == "") { sRl = "KEY_G"; }
	}
	int iRl = CI_GetKeyCode(sRl);
	if (iRl < 0) { iRl = CI_GetKeyCode("KEY_G"); }
	CI_CreateAndSetControls("FightModeControls", "ModGunReload", iRl, 0, true);
	MapControlToGroup("ModGunReload", "PrimaryLand");
}

bool NS_HasAnims(ref mc)
{
	if (!CheckAttribute(mc, "model.animation")) { return false; }
	string sA = "|" + mc.model.animation + "|";
	if (findsubstr(NS_ANIS, sA, 0) >= 0) { return true; }
	return false;
}

// the time of the draw (iWhich 0) or of the holster (1) of the animation file of the hero, ms
int NS_TimeOf(ref mc, int iWhich)
{
	int iDef = 600;
	if (!CheckAttribute(mc, "model.animation")) { return iDef; }
	string sKey = "|" + mc.model.animation + ":";
	int iPos = findsubstr(NS_TIMES, sKey, 0);
	if (iPos < 0) { return iDef; }
	iPos = iPos + strlen(sKey) + iWhich * 4;
	return sti(strcut(NS_TIMES, iPos, iPos + 3));
}

bool NS_IsMusket(ref mc)
{
	if (!CheckAttribute(mc, "model.animation")) { return false; }
	if (mc.model.animation == "mushketer") { return true; }
	return false;
}

bool NS_HasGun(ref mc)
{
	if (NS_IsMusket(mc)) { return true; }
	if (!CheckAttribute(mc, "equip.gun")) { return false; }
	if (mc.equip.gun == "") { return false; }
	return true;
}

bool NS_CanAim(ref mc)
{
	if (!NS_CanAimNF(mc)) { return false; }
	if (!LAi_IsFightMode(mc)) { return false; }
	return true;
}

// all but the fight mode
bool NS_CanAimNF(ref mc)
{
	if (NS_Classic()) { return false; }
	if (!IsEntity(loadedLocation)) { return false; }
	if (LAi_IsDead(mc)) { return false; }
	if (!NS_HasGun(mc)) { return false; }
	if (CheckAttribute(mc, "chr_ai.tmpl"))
	{
		if (mc.chr_ai.tmpl != "player") { return false; }
	}
	return true;
}

float NS_Charge(ref mc)
{
	if (!CheckAttribute(mc, "chr_ai.charge")) { return 0.0; }
	return stf(mc.chr_ai.charge);
}

// the attacks off while the gun is out (the left button is the shot then)
void NS_LockAttacks(bool bLock)
{
	bNSLocked = bLock;
	LockControl("ChrAttackBase", bLock);
	LockControl("ChrAltAttackBase", bLock);
	LockControl("ChrAttackBreakBase", bLock);
	LockControl("ChrAttackChoseBase", bLock);
	LockControl("ChrAttackFast2", bLock);
	LockControl("ChrAttackForce2", bLock);
	LockControl("ChrAttackBreak", bLock);
	LockControl("ChrAttackRound", bLock);
	LockControl("ChrAttackFient", bLock);
}

// the pistol in the hand (0) or on the belt (1); the musket is held by the musketeer animation itself
void NS_GunHand(ref mc, bool bHand)
{
	if (NS_IsMusket(mc)) { return; }
	int iBelt = 1;
	if (bHand) { iBelt = 0; }
	SendMessage(mc, "lsl", MSG_CHARACTER_EX_MSG, "GunBelt", iBelt);
}

// ---- the pistol only fight mode (out of the fight mode): on without the animation, the saber back to the belt at once
bool NS_PistolMode(ref mc, bool bOn)
{
	if (bOn)
	{
		if (LAi_IsFightMode(mc)) { return true; }
		// s84: the check of the player template (the mod "freeblade" allows every location; else "CantFight" as the game)
		if (!LAi_tmpl_player_IsFight(mc)) { return false; }
		SendMessage(mc, "lsl", MSG_CHARACTER_EX_MSG, "SetFightMode", 1);
		if (!LAi_IsFightMode(mc)) { Trace("NSHOOT: pistol mode refused"); return false; }
		if (!NS_IsMusket(mc)) { SendMessage(mc, "lsl", MSG_CHARACTER_EX_MSG, "GunBelt", 100); }		// p77: the saber to the belt
		bNSOwnFight = true;
		Trace("NSHOOT: pistol mode on");
		return true;
	}
	if (!bNSOwnFight) { iNSOffMs = 0; return true; }
	if (NS_FightOn(mc)) { SendMessage(mc, "lsl", MSG_CHARACTER_EX_MSG, "SetFightMode", 0); }
	if (NS_FightOn(mc))
	{
		// s94: the engine refuses SetFightMode while a dodge / hit / blow runs: the hero stayed in the fight stance with the
		// saber on the belt (an empty hand) and slid; the mode stays ours and NS_Watch tries again (NS_OffRetry)
		if (iNSOffMs == 0)
		{
			// s95: Location p109 "ChrUnstick" mode 0 = only the bits (1 action, 2 isJump, 4 lock, 8 w/o weapon, 16 blade, 32 fight)
			int iUb = SendMessage(mc, "lsl", MSG_CHARACTER_EX_MSG, "ChrUnstick", 0);
			Trace("NSHOOT: pistol mode off refused (busy " + iUb + "), retry");
			iNSOffMs = 1;
		}
		return false;
	}
	bNSOwnFight = false;
	iNSOffMs = 0;
	NS_SaberBelt();
	PostEvent("NS_SaberBelt", 150);		// s80i: the instant SetFightMode 0 plays no "Fight to normal", the saber stayed in the hand
	Trace("NSHOOT: pistol mode off");
	return true;
}

// s94: the fight mode flag of the engine itself (LAi_IsFightMode says false without a blade)
bool NS_FightOn(ref mc)
{
	int iFm = SendMessage(mc, "ls", MSG_CHARACTER_EX_MSG, "IsFightMode");
	if (iFm != 0) { return true; }
	return false;
}

// s94: NS_Watch: the pistol mode off again after the dodge; 1.5 s busy = the fight state let go first, 5 s = given up
void NS_OffRetry(ref mc)
{
	if (iNSPhase != 0 || bNSReload || !bNSOwnFight) { iNSOffMs = 0; return; }
	iNSOffMs = iNSOffMs + 250;
	if (NS_Busy(mc))
	{
		if (iNSOffMs < NS_HOP_STUCK_MS) { return; }
		SendMessage(mc, "ls", MSG_CHARACTER_EX_MSG, "BreakFight");
		SendMessage(mc, "lsll", MSG_CHARACTER_EX_MSG, "SetFightState", 0, 0);
	}
	// s95 (video 8:37): the engine flag isJump stayed after a musket hop: the jump speed slid the hero on and the fight
	// mode could not go off for 5 s. No hop state for 0.75 s and isJump still on = stuck: Location p109 clears it
	// (bit 1) and a stuck priority action (bit 2), as the landing does.
	if (iNSOffMs >= 750)
	{
		int iUb = SendMessage(mc, "lsl", MSG_CHARACTER_EX_MSG, "ChrUnstick", 0);
		if (iUb > 0)
		{
			int iUm = 0;
			if ((iUb / 2) % 2 == 1 && !NS_Busy(mc)) { iUm = 1; }
			if (iUb % 2 == 1 && iNSOffMs >= NS_HOP_STUCK_MS) { iUm = iUm + 2; }
			if (iUm > 0)
			{
				SendMessage(mc, "lsl", MSG_CHARACTER_EX_MSG, "ChrUnstick", iUm);
				Trace("NSHOOT: unstick " + iUm + " (bits " + iUb + ") after " + iNSOffMs + " ms");
			}
		}
	}
	int iWas = iNSOffMs;
	if (NS_PistolMode(mc, false)) { Trace("NSHOOT: pistol mode off after " + iWas + " ms"); return; }
	if (iNSOffMs >= 5000) { Trace("NSHOOT: pistol mode off given up"); bNSOwnFight = false; iNSOffMs = 0; }
}

void NS_SaberBelt()
{
	ref mc = GetMainCharacter();
	if (!IsEntity(mc)) { return; }
	if (LAi_IsFightMode(mc)) { return; }
	if (NS_IsMusket(mc)) { return; }
	SendMessage(mc, "lsl", MSG_CHARACTER_EX_MSG, "GunBelt", 100);
	SendMessage(mc, "lsl", MSG_CHARACTER_EX_MSG, "GunBelt", 1);
}

// ---- the crosshair: an own ILogAndActions with one icon (the action "Aim") in the middle, a bit over the head
float NS_TanHalfV()
{
	float fW = 800.0;
	float fH = 600.0;
	if (CheckAttribute(&showWindow, "right")) { fW = stf(showWindow.right) - stf(showWindow.left); }
	if (CheckAttribute(&showWindow, "bottom")) { fH = stf(showWindow.bottom) - stf(showWindow.top); }
	if (fW < 1.0) { fW = 800.0; }
	float fA = NS_FOVH / 2.0;
	return sin(fA) / cos(fA) * fH / fW;
}

// s80m: the crosshair is the active action icon of the game's own ILogAndActions while the shot is ready (its texture
// swapped to ns_cross.tga, the icon in the middle); a second ILogAndActions (s79..s80l) broke the action icons of the game
// (no hand at a chest, Space did not open it) even after it was deleted. The land setup of the game is restored after.
void NS_Cross(bool bShow)
{
	if (bShow == bNSCross) { return; }
	if (bShow)
	{
		if (!IsEntity(&ILogAndActions)) { return; }
		if (ILogAndActions.type != "land") { return; }
		int iW = RecalculateHIcon(40);
		int iH = RecalculateVIcon(40);
		int iL = sti(showWindow.left);
		int iT = sti(showWindow.top);
		int iR = sti(showWindow.right);
		int iB = sti(showWindow.bottom);
		int iUp = makeint(NS_CROSS_UP_K * (iB - iT) / 2.0);
		ILogAndActions.ActiveActions.TextureName = "battle_interface\ns_cross.tga";
		ILogAndActions.ActiveActions.horzQ = 1;
		ILogAndActions.ActiveActions.vertQ = 1;
		ILogAndActions.ActiveActions.width = iW;
		ILogAndActions.ActiveActions.height = iH;
		ILogAndActions.ActiveActions.left = (iL + iR - iW) / 2;
		ILogAndActions.ActiveActions.top = (iT + iB - iH) / 2 - iUp;
		ILogAndActions.ActiveActions.text1.text = "";
		ILogAndActions.ActiveActions.text2.text = "";
		ILogAndActions.ActiveActions.NSAim.IconNum = 0;
		ILogAndActions.ActiveActions.NSAim.Text = "";
		SendMessage(&ILogAndActions, "lll", LOG_AND_ACTIONS_CHANGE, 1, sti(InterfaceStates.BattleShow.LogString));
		SendMessage(&ILogAndActions, "ls", LOG_SET_ACTIVE_ACTION, "NSAim");
		bNSCross = true;
		return;
	}
	bNSCross = false;
	if (!IsEntity(&ILogAndActions)) { return; }
	DeleteAttribute(&ILogAndActions, "ActiveActions.NSAim");
	if (ILogAndActions.type != "land") { return; }
	CreateILogAndActions(LOG_FOR_LAND);		// the land icons, their place, the setting of the options, the action of the game
}

// ---- the line of the crosshair: from the camera, its direction raised by the angle of the crosshair over the middle
bool NS_Ray()
{
	float px = 0.001 * SendMessage(&locCamera, "ll", NS_CAMQ, 0);
	float py = 0.001 * SendMessage(&locCamera, "ll", NS_CAMQ, 1);
	float pz = 0.001 * SendMessage(&locCamera, "ll", NS_CAMQ, 2);
	float fx = 0.001 * SendMessage(&locCamera, "ll", NS_CAMQ, 3) - px;
	float fy = 0.001 * SendMessage(&locCamera, "ll", NS_CAMQ, 4) - py;
	float fz = 0.001 * SendMessage(&locCamera, "ll", NS_CAMQ, 5) - pz;
	float fh = sqrt(fx * fx + fz * fz);
	if (fh < 0.001) { return false; }		// no p72: the camera answered 0
	float fYaw = atan2(fx, fz);
	float fUp = NS_CROSS_UP_K * NS_TanHalfV();
	float fPitch = atan2(fy, fh) + atan2(fUp, 1.0);
	fNSOx = px; fNSOy = py; fNSOz = pz;
	if (iNSShiftMm != 0)
	{
		float fSh = 0.001 * iNSShiftMm / fh;		// s82: the camera shown is moved left of the view (p83)
		fNSOx = px - fz * fSh;
		fNSOz = pz + fx * fSh;
	}
	fNSDx = cos(fPitch) * sin(fYaw);
	fNSDy = sin(fPitch);
	fNSDz = cos(fPitch) * cos(fYaw);
	fNSYaw = fYaw;
	return true;
}

// the pose: the pitch from the chest of the hero to the point of the line 15 m ahead
void NS_PitchOf(ref mc)
{
	float x, y, z;
	if (!GetCharacterPos(mc, &x, &y, &z)) { return; }
	float tx = fNSOx + fNSDx * 15.0 - x;
	float ty = fNSOy + fNSDy * 15.0 - y - 1.35;
	float tz = fNSOz + fNSDz * 15.0 - z;
	float fDeg = atan2(ty, sqrt(tx * tx + tz * tz)) * 57.2958;
	string sP = "0";
	if (fDeg > 10.0) { sP = "u1"; }
	if (fDeg > 30.0) { sP = "u2"; }
	if (fDeg < -10.0) { sP = "d1"; }
	if (fDeg < -30.0) { sP = "d2"; }
	sNSPitch = sP;
}

// ---- the actions: saved once, set by the state, given back when nothing runs
void NS_Save(ref mc)
{
	if (CheckAttribute(mc, "ModNS.save")) { return; }
	aref arSrc, arDst;
	makearef(arSrc, mc.actions.fightidle);
	mc.ModNS.save.fightidle = "";
	makearef(arDst, mc.ModNS.save.fightidle);
	CopyAttributes(arDst, arSrc);
	mc.ModNS.save.shot = "Shot";
	if (CheckAttribute(mc, "actions.shot")) { mc.ModNS.save.shot = mc.actions.shot; }
	mc.ModNS.save.fightwalk = "fight walk";
	if (CheckAttribute(mc, "actions.fightwalk")) { mc.ModNS.save.fightwalk = mc.actions.fightwalk; }
	mc.ModNS.save.fightbackwalk = "fight back walk";
	if (CheckAttribute(mc, "actions.fightbackwalk")) { mc.ModNS.save.fightbackwalk = mc.actions.fightbackwalk; }
	mc.ModNS.save.fightrun = "fight run";
	if (CheckAttribute(mc, "actions.fightrun")) { mc.ModNS.save.fightrun = mc.actions.fightrun; }
	if (mc.ModNS.save.fightrun == "fight sprint") { mc.ModNS.save.fightrun = "fight run"; }		// the mod "sprint" sets it again
	mc.ModNS.save.fightbackrun = "fight back run";
	if (CheckAttribute(mc, "actions.fightbackrun")) { mc.ModNS.save.fightbackrun = mc.actions.fightbackrun; }
	// s84: the dodges (A / S / D in the fight) keep the aim: their legs, the upper body aiming
	mc.ModNS.save.recoil = "recoil";
	if (CheckAttribute(mc, "actions.recoil")) { mc.ModNS.save.recoil = mc.actions.recoil; }
	mc.ModNS.save.strafeleft = "straif_weapon_left";
	if (CheckAttribute(mc, "actions.strafeleft")) { mc.ModNS.save.strafeleft = mc.actions.strafeleft; }
	mc.ModNS.save.straferight = "straif_weapon_right";
	if (CheckAttribute(mc, "actions.straferight")) { mc.ModNS.save.straferight = mc.actions.straferight; }
	mc.ModNS.save.anim = mc.model.animation;
}

void NS_Restore(ref mc)
{
	if (!CheckAttribute(mc, "ModNS.save")) { return; }
	if (mc.ModNS.save.anim == mc.model.animation)
	{
		aref arSrc, arDst;
		DeleteAttribute(mc, "actions.fightidle");
		mc.actions.fightidle = "";
		makearef(arDst, mc.actions.fightidle);
		makearef(arSrc, mc.ModNS.save.fightidle);
		CopyAttributes(arDst, arSrc);
		mc.actions.shot = mc.ModNS.save.shot;
		mc.actions.fightwalk = mc.ModNS.save.fightwalk;
		mc.actions.fightbackwalk = mc.ModNS.save.fightbackwalk;
		mc.actions.fightrun = mc.ModNS.save.fightrun;
		mc.actions.fightbackrun = mc.ModNS.save.fightbackrun;
		if (CheckAttribute(mc, "ModNS.save.recoil")) { mc.actions.recoil = mc.ModNS.save.recoil; }		// s84 (old saves: none)
		if (CheckAttribute(mc, "ModNS.save.strafeleft")) { mc.actions.strafeleft = mc.ModNS.save.strafeleft; }
		if (CheckAttribute(mc, "ModNS.save.straferight")) { mc.actions.straferight = mc.ModNS.save.straferight; }
		mc.actions = "";
	}
	DeleteAttribute(mc, "ModNS.save");
}

void NS_Apply(ref mc)
{
	string sWant = "";
	if (bNSReload) { sWant = "reload" + iNSRlSlice; }
	else
	{
		if (iNSPhase == 1) { sWant = "draw"; }
		if (iNSPhase == 2) { sWant = "aim_" + sNSPitch; }
		if (iNSPhase == 3) { sWant = "holster"; }
	}
	if (!NS_HasAnims(mc)) { sWant = ""; }
	if (sWant == sNSApplied) { return; }
	sNSApplied = sWant;
	if (sWant == "") { NS_Restore(mc); NS_RefreshLater(mc); return; }
	NS_Save(mc);
	DeleteAttribute(mc, "actions.fightidle");
	mc.actions.shot = mc.ModNS.save.shot;
	mc.actions.fightwalk = mc.ModNS.save.fightwalk;
	mc.actions.fightbackwalk = mc.ModNS.save.fightbackwalk;
	mc.actions.fightrun = mc.ModNS.save.fightrun;
	mc.actions.fightbackrun = mc.ModNS.save.fightbackrun;
	if (CheckAttribute(mc, "ModNS.save.recoil")) { mc.actions.recoil = mc.ModNS.save.recoil; }
	if (CheckAttribute(mc, "ModNS.save.strafeleft")) { mc.actions.strafeleft = mc.ModNS.save.strafeleft; }
	if (CheckAttribute(mc, "ModNS.save.straferight")) { mc.actions.straferight = mc.ModNS.save.straferight; }
	if (bNSReload)
	{
		// s80m: _k<variant> = the speed of the hero; out of the fight (the mod turned the fight mode on) the normal legs
		string sK = "_k" + iNSReloadKi;
		if (iNSRlSlice > 0) { sK = sK + "_s" + iNSRlSlice; }
		string sN = "ns_reload_";
		if (bNSOwnFight) { sN = "ns_reload_n"; }
		mc.actions.fightidle.i1 = sN + "stand" + sK;
		mc.actions.fightwalk = sN + "walk" + sK;
		mc.actions.fightbackwalk = sN + "back" + sK;
		// the run (overloaded: "fight walk" = the walk)
		if (mc.ModNS.save.fightrun == "fight walk") { mc.actions.fightrun = sN + "walk" + sK; }
		else { mc.actions.fightrun = sN + "run" + sK; }
		if (mc.ModNS.save.fightbackrun == "fight back walk") { mc.actions.fightbackrun = sN + "back" + sK; }
		else { mc.actions.fightbackrun = sN + "backrun" + sK; }
	}
	else
	{
		if (iNSPhase == 1) { mc.actions.fightidle.i1 = "ns_draw"; }
		if (iNSPhase == 2)
		{
			mc.actions.fightidle.i1 = "ns_aim_" + sNSPitch;
			mc.actions.shot = "ns_shot_" + sNSPitch;
			// s84: the legs walk while aiming (the upper body stays in the aim pose); no run while aiming
			string sAw = "ns_aimwalk_";
			if (bNSOwnFight) { sAw = "ns_aimwalk_n"; }
			mc.actions.fightwalk = sAw + "walk_" + sNSPitch;
			mc.actions.fightbackwalk = sAw + "back_" + sNSPitch;
			mc.actions.fightrun = sAw + "walk_" + sNSPitch;
			mc.actions.fightbackrun = sAw + "back_" + sNSPitch;
			if (findsubstr(NS_HOPS, "|" + mc.model.animation + "|", 0) >= 0)
			{
				mc.actions.recoil = "ns_aimhop_recoil_" + sNSPitch;		// s84: the dodges aiming
				mc.actions.strafeleft = "ns_aimhop_sleft_" + sNSPitch;
				mc.actions.straferight = "ns_aimhop_sright_" + sNSPitch;
			}
		}
		if (iNSPhase == 3) { mc.actions.fightidle.i1 = "ns_holster"; }
	}
	mc.actions = "";
	NS_RefreshLater(mc);
}

// s83: the hero is busy (a hit, a block, the shot): the engine does not read the actions now, so they are set again later
void NS_RefreshLater(ref mc)
{
	if (!NS_Busy(mc)) { return; }
	bNSRefresh = true;
	NS_TickOn();
}

// s83: the mod "weapswitch" changes the weapon: the aim / reload ends at once (the actions of the old animation file stayed)
void NS_OnWeapSwitch()
{
	ref mc = GetMainCharacter();
	bNSAim = false;
	iNSEmpty = 0;
	if (iNSPhase == 0 && !bNSReload) { return; }
	bNSReload = false;
	NS_SetPhase(mc, 0);
	NS_GunHand(mc, false);
	Trace("NSHOOT: weapon switch, the aim ended");
}

// the fight state machine of the hero runs something (the shot, a hit, a block, a dodge): the actions are not read again
// then (that restarted the shot: two shots, and froze the hero hit while aiming). "GetFightState": 0x10000 | state | ...
bool NS_Busy(ref mc)
{
	int iPk = SendMessage(mc, "ls", MSG_CHARACTER_EX_MSG, "GetFightState");
	if (iPk == 0) { return false; }
	if ((iPk % 256) != 0) { return true; }
	return false;
}

// LAi_AllCharactersUpdate (replaced by the mod): may the charge grow by itself? The hero's musket: no (G reloads it), when
// the game does not reload in the fight; else as the game
bool NS_AutoCharge(ref chr)
{
	if (!bRechargePistolOnLine)
	{
		if (!NS_Classic())
		{
			if (sti(chr.index) == GetMainCharacterIndex())
			{
				return false;		// s80n: any gun of the hero: only by G (or a new location)
			}
		}
	}
	if (bRechargePistolOnLine) { return true; }
	if (!LAi_IsFightMode(chr)) { return true; }
	if (chr.model.animation == "mushketer") { return true; }
	return false;
}

// G out of the fight: the gun of the hero (musket or pistol) not full = the reload (OfficersFollow of the game locked meanwhile)
void NS_OffLockCheck(ref mc)
{
	bool bWant = false;
	if (!bRechargePistolOnLine)
	{
		if (!NS_Classic())
		{
			if (CheckAttribute(mc, "equip.gun"))
			{
				if (CheckAttribute(mc, "chr_ai.charge_max"))
				{
					if (NS_Charge(mc) < stf(mc.chr_ai.charge_max)) { bWant = true; }
				}
			}
		}
	}
	if (bWant == bNSOffLock) { return; }
	bNSOffLock = bWant;
	LockControl("OfficersFollow", bWant);
}

void NS_TickOn()
{
	if (bNSTick) { return; }
	bNSTick = true;
	PostEvent("NS_Tick", NS_TICK_MS, "l", iNSTickGen);
}

// ---- the phases
void NS_SetPhase(ref mc, int iPh)
{
	iNSPhase = iPh;
	iNSPhaseMs = 0;
	if (iPh == 1) { iNSPhaseMs = NS_TimeOf(mc, 0); }
	if (iPh == 3) { iNSPhaseMs = NS_TimeOf(mc, 1); }
	iNSPhaseAll = iNSPhaseMs;
	bNSPhaseGun = false;
	if (iPh == 0)
	{
		if (bNSLocked) { NS_LockAttacks(false); }
		if (!bNSReload) { NS_GunHand(mc, false); }
	}
	else
	{
		if (!bNSLocked) { NS_LockAttacks(true); }
	}
	if (iPh == 2) { NS_Cross(true); }
	else { NS_Cross(false); }
	if (iPh == 1 || iPh == 2) { NS_CamShift(mc, true); }
	else { NS_CamShift(mc, false); }
	if (iPh == 2)
	{
		if (NS_Ray()) { NS_PitchOf(mc); }
		NS_GunHand(mc, true);
	}
	NS_Apply(mc);
	if (iPh != 0) { NS_TickOn(); }
	if (iPh == 0)
	{
		if (!bNSReload) { NS_PistolMode(mc, false); }
	}
	Trace("NSHOOT: phase " + iPh + " (" + iNSPhaseMs + " ms), anim " + mc.model.animation + ", charge " + NS_Charge(mc));
}

// Q pressed: the draw (again from the holster too)
void NS_AimStart(ref mc)
{
	if (bNSReload) { Trace("NSHOOT: Q: the reload broken"); NS_ReloadEnd(mc); return; }		// s87j: Q breaks the reload (NS_ReloadEnd aims then)
	if (iNSPhase == 1 || iNSPhase == 2) { return; }
	if (!NS_CanAimNF(mc)) { return; }
	if (!NS_IsMusket(mc))
	{
		if (NS_Charge(mc) < 1.0) { return; }		// an empty pistol is not drawn
	}
	if (!LAi_IsFightMode(mc))
	{
		if (!NS_PistolMode(mc, true)) { return; }
	}
	if (!NS_CanAim(mc)) { return; }
	iNSEmpty = 0;
	NS_SetPhase(mc, 1);
}

// Q let go / no more charge: the holster; not drawn yet = put back at once by the holster too
void NS_AimEnd(ref mc)
{
	if (iNSPhase != 1 && iNSPhase != 2) { return; }
	if (!NS_CanAim(mc)) { NS_SetPhase(mc, 0); return; }
	NS_SetPhase(mc, 3);
}

// ---- reload (only when the game does not reload pistols in the fight: bRechargePistolOnLine off); the charge grows in
// NS_Frame by the frame time as the game does it (LAi_AllCharactersUpdate)
void NS_ReloadStart(ref mc)
{
	if (bNSReload) { Trace("NSHOOT: G again: the reload broken"); NS_ReloadEnd(mc); return; }		// s87j
	if (NS_Classic()) { Trace("NSHOOT: G: classic shooting"); return; }
	if (bRechargePistolOnLine) { Trace("NSHOOT: G: the game reloads in the fight itself"); return; }
	if (!NS_CanAimNF(mc)) { Trace("NSHOOT: G: no gun / not the player template"); return; }
	if (!CheckAttribute(mc, "chr_ai.charge_max")) { Trace("NSHOOT: G: no charge_max"); return; }
	float fMax = stf(mc.chr_ai.charge_max);
	float fCh = NS_Charge(mc);
	if (fCh >= fMax) { Trace("NSHOOT: G: full " + fCh); return; }
	if ((iGetMinPistolChargeNum(mc) - fCh) <= 0)		// no bullets / powder
	{
		Log_Info("Нет пуль или пороха");
		Trace("NSHOOT: G: no bullets / powder, charge " + fCh);
		return;
	}
	if (!LAi_IsFightMode(mc))
	{
		// s80h: the pistol too (by itself it reloads only slowly)
		if (!NS_PistolMode(mc, true))
		{
			Log_Info("Здесь нельзя достать оружие");
			Trace("NSHOOT: G: no fight mode here");
			return;
		}
	}
	if (!NS_CanAim(mc)) { Trace("NSHOOT: G: cannot aim"); return; }
	if (iNSPhase != 0)
	{
		iNSPhase = 0;
		NS_Cross(false);
	}
	if (!bNSLocked) { NS_LockAttacks(true); }
	fNSReloadK = LAi_GunReloadSpeed(mc);
	NS_ReloadPickK(mc);
	iNSRlSlice = 0;
	sNSRlBase = "";
	bNSReload = true;
	NS_GunHand(mc, true);
	NS_Apply(mc);
	NS_TickOn();
	Trace("NSHOOT: reload start, charge " + fCh + " of " + fMax + ", per s " + fNSReloadK + ", variant " + iNSReloadKi + ", " + fNSReloadCycle + " s a charge");
}

void NS_ReloadEnd(ref mc)
{
	if (!bNSReload) { return; }
	bNSReload = false;
	iNSRlSlice = 0;
	sNSRlBase = "";
	Trace("NSHOOT: reload end, charge " + NS_Charge(mc));
	if (!NS_CanAim(mc))
	{
		NS_SetPhase(mc, 0);
		return;
	}
	if (bNSAim)
	{
		NS_Apply(mc);
		NS_AimStart(mc);
		if (iNSPhase == 0) { NS_SetPhase(mc, 3); }		// s87j: no aim (an empty pistol): the holster
		return;
	}
	NS_SetPhase(mc, 3);		// the holster (the gun stays in the hand up to "To belt")
}

// s89: the legs of the reload changed (stand <-> walk / run): the engine began the new action from its first frame, the
// hands began the loading again. The part of the actions that begins where the loading is now is set instead.
void NS_RlSliceCheck(ref mc)
{
	string sA = "";
	int iOk = SendMessage(mc, "lsle", MSG_CHARACTER_EX_MSG, "GetAnim", 0, &sA);
	if (iOk == 0) { return; }
	if (findsubstr(sA, "ns_reload_", 0) != 0) { sNSRlBase = ""; return; }
	string sB = sA;
	int iKp = findsubstr(sA, "_k", 0);
	if (iKp > 0)
	{
		int iSp = findsubstr(sA, "_s", iKp);
		if (iSp > 0) { sB = strcut(sA, 0, iSp - 1); }
	}
	if (sB == sNSRlBase) { return; }
	string sOldB = sNSRlBase;
	sNSRlBase = sB;
	if (sOldB == "") { return; }		// the first reload action: it begins with the loading
	if (fNSReloadCycle <= 0.0) { return; }
	int iJ = makeint(fNSReloadT / fNSReloadCycle * 8.0 + 0.5);
	if (iJ >= 8 || iJ < 0) { iJ = 0; }
	if (iJ == iNSRlSlice) { return; }		// the new action has begun at this part already
	iNSRlSlice = iJ;
	sNSApplied = "";
	NS_Apply(mc);
	Trace("NSHOOT: reload legs " + sOldB + " -> " + sB + ": part " + iJ + " of 8 (" + fNSReloadT + " of " + fNSReloadCycle + " s)");
}

void NS_Frame()
{
	float fDlt = GetEventData();
	ref mc = GetMainCharacter();
	NS_OffLockCheck(mc);
	if (!bNSReload) { return; }
	if (!NS_CanAim(mc)) { NS_ReloadEnd(mc); return; }
	float fMax = stf(mc.chr_ai.charge_max);
	float fCh = NS_Charge(mc);
	if ((iGetMinPistolChargeNum(mc) - fCh) <= 0) { NS_ReloadEnd(mc); return; }
	// s80m: one loading cycle of the animation = one charge
	fNSReloadT = fNSReloadT + fDlt;
	NS_RlSliceCheck(mc);
	if (fNSReloadT < fNSReloadCycle) { return; }
	fNSReloadT = fNSReloadT - fNSReloadCycle;
	if (iNSRlSlice != 0)
	{
		// s89: a new loop: the whole action again
		iNSRlSlice = 0;
		NS_Apply(mc);
	}
	fCh = makefloat(makeint(fCh + 0.001)) + 1.0;
	if (fCh >= fMax)
	{
		mc.chr_ai.charge = fMax;
		mc.chr_ai.chargeprc = "0";
		DeleteAttribute(mc, "chr_ai.charge_pSkill");
		NS_ReloadEnd(mc);
		return;
	}
	mc.chr_ai.charge = fCh;		// s80n: the sounds of the loading are anim events of ns_reload_*
	Trace("NSHOOT: reload, charge " + fCh);
}

float NS_ReloadKOf(int i)
{
	if (i <= 0) { return 0.5; }
	if (i == 1) { return 0.6; }
	if (i == 2) { return 0.7; }
	if (i == 3) { return 0.8; }
	if (i == 4) { return 0.9; }
	if (i == 5) { return 1.0; }
	if (i == 6) { return 1.1; }
	if (i == 7) { return 1.2; }
	if (i == 8) { return 1.35; }
	return 1.5;
}

// the variant nearest to the reload speed of the hero (newshoot_make.py RELOAD_K): a cycle of RT / k seconds
void NS_ReloadPickK(ref mc)
{
	float fRT = NS_RT_PISTOL;
	if (NS_IsMusket(mc)) { fRT = NS_RT_MUSKET; }
	float fWant = fRT * fNSReloadK;
	int iBest = 5;
	float fBest = 100.0;
	float fD;
	for (int i = 0; i < 10; i++)
	{
		fD = NS_ReloadKOf(i) - fWant;
		if (fD < 0.0) { fD = -fD; }
		if (fD < fBest) { fBest = fD; iBest = i; }
	}
	iNSReloadKi = iBest;
	fNSReloadCycle = fRT / NS_ReloadKOf(iBest);
	fNSReloadT = 0.0;
}

// s90: the pistol came to the hand only at the aim (the MP skins: the "To hand" event of the draw did nothing while the
// belt held it), and went to the belt only after the holster. Now the mod moves it at the frame of the event itself.
void NS_PhaseGun(ref mc, float fAt, bool bHand)
{
	if (bNSPhaseGun || iNSPhaseAll <= 0) { return; }
	float fDone = makefloat(iNSPhaseAll - iNSPhaseMs) / makefloat(iNSPhaseAll);
	if (fDone < fAt - 0.07) { return; }
	bNSPhaseGun = true;
	if (bHand) { NS_GunHand(mc, true); }
	else
	{
		if (!bNSReload) { NS_GunHand(mc, false); }
	}
}

void NS_Tick()
{
	int iG = GetEventData();
	if (iG != iNSTickGen) { return; }
	bNSTick = false;
	ref mc = GetMainCharacter();
	if (bNSRefresh)
	{
		if (!NS_Busy(mc)) { bNSRefresh = false; mc.actions = ""; }
	}
	if (iNSPhase != 0)
	{
		if (!NS_CanAim(mc)) { NS_SetPhase(mc, 0); }
	}
	if (iNSPhase == 1)
	{
		iNSPhaseMs = iNSPhaseMs - NS_TICK_MS;
		if (!bNSAim) { NS_SetPhase(mc, 3); }
		else
		{
			if (iNSPhaseMs <= 0) { NS_SetPhase(mc, 2); }
			else { NS_PhaseGun(mc, 0.24, true); }		// [Shot] "To hand": 6 of the 25 frames of ns_draw
		}
	}
	if (iNSPhase == 2)
	{
		if (!bNSAim) { NS_AimEnd(mc); }
	}
	if (iNSPhase == 2)
	{
		// a shot emptied the pistol: put away after the shot
		if (iNSEmpty > 0)
		{
			iNSEmpty = iNSEmpty - NS_TICK_MS;
			if (iNSEmpty <= 0) { iNSEmpty = 0; NS_AimEnd(mc); }
		}
	}
	if (iNSPhase == 1 || iNSPhase == 2) { NS_CamShift(mc, true); }
	if (iNSPhase == 2)
	{
		NS_LockAttacks(true);
		if (!NS_Busy(mc))
		{
			if (NS_Ray())
			{
				CharacterTurnAy(mc, fNSYaw);
				NS_PitchOf(mc);
			}
			NS_GunHand(mc, true);
			NS_Apply(mc);
		}
	}
	if (iNSPhase == 3)
	{
		iNSPhaseMs = iNSPhaseMs - NS_TICK_MS;
		if (iNSPhaseMs <= 0)
		{
			// s93: a dodge (or a hit) still runs: the pistol fight mode off now let the hop move the hero on with the normal
			// animations (he slid); the end waits for it, NS_HOP_STUCK_MS at most
			bool bNSWait = false;
			if (iNSPhaseMs > -NS_HOP_STUCK_MS) { if (NS_Busy(mc)) { bNSWait = true; } }
			if (!bNSWait) { NS_SetPhase(mc, 0); }
		}
		else { NS_PhaseGun(mc, 0.6, false); }		// [Shot] "To belt": 17 of the 27 frames of ns_holster
	}
	if (bNSReload) { NS_GunHand(mc, true); }
	if (iNSPhase != 0 || bNSReload || bNSRefresh) { NS_TickOn(); }
}

bool NS_IsMoveKey(string sCtl)
{
	if (sCtl == "ChrForward" || sCtl == "ChrBackward") { return true; }
	if (sCtl == "ChrStrafeLeft" || sCtl == "ChrStrafeRight") { return true; }
	return false;
}

// s87: the hero froze in the shot pose after a killing musket shot (fight state 0, the script phases done, he stood and
// the move keys did nothing). A move key held 1.5 s with no move (fight state 0, no aim): traced, then let go like the
// s84 watch. s87j: no more fight mode turned over and back on the 2nd try: walking into a wall (or a stale key count while
// standing) drew and put away the weapon by itself; only in the fight mode now.
void NS_FrozenCheck(ref mc, int iPk)
{
	float fx, fy, fz;
	if (!GetCharacterPos(mc, &fx, &fy, &fz)) { iNSFrzMs = 0; return; }
	float ddx = fx - fNSFrzX;
	float ddz = fz - fNSFrzZ;
	fNSFrzX = fx;
	fNSFrzZ = fz;
	bool bHeld = false;
	if (iNSFrzKeys > 0 && iNSPhase == 0 && !bNSAim && !bNSReload && (iPk % 256) == 0 && LAi_IsFightMode(mc)) { bHeld = true; }		// s87: not while reloading (the key count can go stale: the reload was broken standing)
	if (!bHeld) { iNSFrzMs = 0; iNSFrzTry = 0; return; }
	if (ddx * ddx + ddz * ddz > 0.0004) { iNSFrzMs = 0; iNSFrzTry = 0; return; }
	iNSFrzMs = iNSFrzMs + 250;
	if (iNSFrzMs < 1500) { return; }
	iNSFrzMs = 0;
	iNSFrzTry++;
	bool bFm = LAi_IsFightMode(mc);
	int iFm = 0;
	if (bFm) { iFm = 1; }
	if (iNSFrzLog < 20)
	{
		iNSFrzLog++;
		Trace("NSHOOT: the hero does not move with a move key held 1.5 s: fight state " + iPk + ", fight mode " + iFm + ", anim " + mc.model.animation + ", try " + iNSFrzTry);
	}
	SendMessage(mc, "ls", MSG_CHARACTER_EX_MSG, "BreakFight");
	SendMessage(mc, "lsll", MSG_CHARACTER_EX_MSG, "SetFightState", 0, 0);
	mc.actions = "";
	if (iNSFrzTry >= 2) { iNSFrzTry = 0; }
}

void NS_CtrlOn()
{
	string sCtl = GetEventData();
	ref mc;
	if (NS_IsMoveKey(sCtl)) { iNSFrzKeys++; if (iNSFrzKeys > 4) { iNSFrzKeys = 4; } return; }
	if (sCtl == "ChrFire" || sCtl == "ModGunAim")
	{
		if (NS_Classic()) { return; }
		bNSAim = true;
		mc = GetMainCharacter();
		NS_AimStart(mc);
		return;
	}
	if (sCtl == "ModGunReload")
	{
		mc = GetMainCharacter();
		NS_ReloadStart(mc);
	}
}

void NS_CtrlOff()
{
	string sCtl = GetEventData();
	if (NS_IsMoveKey(sCtl)) { iNSFrzKeys--; if (iNSFrzKeys < 0) { iNSFrzKeys = 0; } return; }
	if (sCtl != "ChrFire" && sCtl != "ModGunAim") { return; }
	bNSAim = false;
	ref mc = GetMainCharacter();
	NS_AimEnd(mc);
}

void NS_OnLocation()
{
	ref mc = GetMainCharacter();
	bNSAim = false;
	if (bNSLocked) { NS_LockAttacks(false); }
	iNSPhase = 0;
	bNSReload = false;
	bNSOwnFight = false;
	iNSOffMs = 0;
	iNSTickGen = iNSTickGen + 1;
	iNSWatchGen = iNSWatchGen + 1;
	iNSWatchFS = 0;
	iNSWatchMs = 0;
	PostEvent("NS_Watch", 250, "l", iNSWatchGen);
	bNSTick = false;
	if (bNSOffLock) { bNSOffLock = false; LockControl("OfficersFollow", false); }
	iNSEmpty = 0;
	sNSApplied = "-";
	NS_FillGuns(mc);
	NS_Apply(mc);
	bNSCross = false;		// s80m: the location load builds the land icons of the game anew
	iNSShiftMm = 0;
	bNSRefresh = false;
	SendMessage(&locCamera, "ll", NS_CAMSHIFT_MSG, 0);		// s82
	NS_ApplyKeys();
}

// s80n: a new location = the guns of the hero loaded (the time between the locations), as far as bullets and powder go;
// the charges kept by the mod "weapswitch" for the guns put away too
void NS_FillGuns(ref mc)
{
	if (NS_Classic()) { return; }
	if (bRechargePistolOnLine) { return; }
	int iAmmo = iGetMinPistolChargeNum(mc);
	if (CheckAttribute(mc, "chr_ai.charge_max"))
	{
		float fMax = stf(mc.chr_ai.charge_max);
		if (makefloat(iAmmo) < fMax) { fMax = makefloat(iAmmo); }
		float fCh = 0.0;
		if (CheckAttribute(mc, "chr_ai.charge")) { fCh = stf(mc.chr_ai.charge); }
		if (fCh < fMax)
		{
			mc.chr_ai.charge = fMax;
			mc.chr_ai.chargeprc = "0";
			DeleteAttribute(mc, "chr_ai.charge_pSkill");
		}
	}
	if (!CheckAttribute(mc, "ModWSw.charge")) { return; }
	aref arC;
	makearef(arC, mc.ModWSw.charge);
	aref arG;
	int n = GetAttributesNum(arC);
	for (int i = 0; i < n; i++)
	{
		arG = GetAttributeN(arC, i);
		string sGn = GetAttributeName(arG);
		mc.ModWSw.charge.(sGn) = makefloat(iAmmo);		// weapswitch gives back not more than the gun holds
	}
}

// ---- called by the replaced functions of the game
// LAi_tmpl_player_IsFire: the hero fires only while aiming (the left button fires the engine only then)
bool NS_BlockFire(aref chr)
{
	if (NS_Classic()) { return false; }
	if (sti(chr.index) != GetMainCharacterIndex()) { return false; }
	if (bNSReload) { return true; }
	if (iNSPhase != 2) { return true; }
	return false;
}

// LAi_CharacterFire: -2 = the target of the engine; -1 = a miss; else the index of the character on the line of the crosshair
int NS_FireTarget(aref attack)
{
	if (NS_Classic()) { return -2; }
	if (sti(attack.index) != GetMainCharacterIndex()) { return -2; }
	if (iNSPhase != 2) { return -2; }
	ref mc = GetMainCharacter();
	if (!NS_IsMusket(mc))
	{
		if (NS_Charge(mc) < 2.0) { iNSEmpty = 600; }		// the last charge goes now
	}
	if (!NS_Ray()) { return -2; }
	float hx, hy, hz, x, y, z, vx, vy, vz, t, ex, ey, ez, fD;
	if (!GetCharacterPos(mc, &hx, &hy, &hz)) { return -2; }
	int iBest = -1;
	bool bHead = false;
	float fBest = 10000.0;
	iNSHeadIdx = -1;
	float fRange = NS_RANGE;
	if (NS_IsMusket(mc)) { fRange = NS_RANGE * NS_MUSKET_RANGE_K; }
	int i, idx;
	ref ch;
	for (i = 0; i < LAi_numloginedcharacters; i++)
	{
		idx = LAi_loginedcharacters[i];
		if (idx < 0) { continue; }
		if (idx == sti(mc.index)) { continue; }
		makeref(ch, Characters[idx]);
		if (LAi_IsDead(ch)) { continue; }
		if (!GetCharacterPos(ch, &x, &y, &z)) { continue; }
		vx = x - fNSOx;
		vy = y + 1.0 - fNSOy;
		vz = z - fNSOz;
		t = vx * fNSDx + vy * fNSDy + vz * fNSDz;
		if (t <= 0.0) { continue; }
		ex = fNSOx + fNSDx * t - x;
		ey = fNSOy + fNSDy * t - y - 1.0;
		ez = fNSOz + fNSDz * t - z;
		if ((ex * ex + ez * ez) > 0.25) { continue; }		// 0.5 m around the body axis
		if (ey > 0.9 || ey < -0.95) { continue; }			// feet .. top of the head
		fD = sqrt((x - hx) * (x - hx) + (z - hz) * (z - hz) + (y - hy) * (y - hy));
		if (fD > fRange) { continue; }
		if (t < fBest)
		{
			fBest = t;
			iBest = idx;
			fNSKDist = 1.0 - fD / fRange;
			bHead = false;
			if (ey > 0.52 && (ex * ex + ez * ez) < 0.07) { bHead = true; }		// s82: the head (0.26 m around its axis)
		}
	}
	if (fNSKDist < 0.0) { fNSKDist = 0.0; }
	if (fNSKDist > 1.0) { fNSKDist = 1.0; }
	if (bHead && iBest >= 0) { iNSHeadIdx = iBest; }
	DeleteAttribute(mc, "ns_headidx");
	if (bHead && iBest >= 0) { mc.ns_headidx = iBest; }		// s88: for the coop shot at an NPC copy (net\Land.c: x2 when == enemy.index, then deleted)
	Trace("NSHOOT: fire, target " + iBest + ", kDist " + fNSKDist + ", head " + bHead);
	return iBest;
}

// s82: LAi_ApplyCharacterFireDamage: x2 for the head shot of the hero (once)
float NS_HeadK(aref attack, aref enemy)
{
	if (iNSHeadIdx < 0) { return 1.0; }
	if (sti(attack.index) != GetMainCharacterIndex()) { return 1.0; }
	if (sti(enemy.index) != iNSHeadIdx) { iNSHeadIdx = -1; return 1.0; }
	iNSHeadIdx = -1;
	enemy.ns_headhit = "1";		// s87: for the mod "physhit" (the flinch of the head)
	Log_Info("Попадание в голову!");
	return 2.0;
}

// s82: the aim camera: over the shoulder (left of the view) while aiming in the third person, smoothly (Location.dll p83)
bool NS_FirstPerson(ref mc)
{
	float x, y, z;
	if (!GetCharacterPos(mc, &x, &y, &z)) { return false; }
	float px = 0.001 * SendMessage(&locCamera, "ll", NS_CAMQ, 0) - x;
	float pz = 0.001 * SendMessage(&locCamera, "ll", NS_CAMQ, 2) - z;
	if (px * px + pz * pz < 0.5) { return true; }
	return false;
}

void NS_CamShift(ref mc, bool bOn)
{
	int iMm = 0;
	if (bOn)
	{
		if (!NS_FirstPerson(mc)) { iMm = NS_SHIFT_MM; }
	}
	if (iMm == iNSShiftMm) { return; }
	iNSShiftMm = iMm;
	SendMessage(&locCamera, "ll", NS_CAMSHIFT_MSG, iMm);
}

// s84: the fight state machine of the hero stays in one state (not a block) over NS_STUCK_MS: the hero is let go (a shot
// with no end froze him in the aim pose, nothing moved him); BreakFight + state 0, the actions read again
void NS_Watch()
{
	int iG = GetEventData();
	if (iG != iNSWatchGen) { return; }
	PostEvent("NS_Watch", 250, "l", iNSWatchGen);
	if (NS_Classic()) { return; }
	ref mc = GetMainCharacter();
	if (!IsEntity(mc) || LAi_IsDead(mc)) { iNSWatchMs = 0; return; }
	if (iNSOffMs > 0) { NS_OffRetry(mc); }
	int iPk = SendMessage(mc, "ls", MSG_CHARACTER_EX_MSG, "GetFightState");
	NS_FrozenCheck(mc, iPk);
	int iFS = iPk % 256;
	bool bFree = false;
	if (iPk == 0 || iFS == 0) { bFree = true; }
	if (iFS >= 13 && iFS <= 15) { bFree = true; }		// the block may be held long
	bool bHop = false;
	if (iFS >= 17 && iFS <= 19) { bHop = true; }		// s92: a dodge that does not end slid the hero with the musket away
	if (iFS >= 8) { if (!bHop) { bFree = true; } }		// s88: hits taken / blocks / parries / recoils chain (NPC hits in a row kept 8 = hit_attack over 3 s and the fight stance was reset): only the attacks and the shot (1..7) can stick
	if (bFree) { iNSWatchFS = 0; iNSWatchMs = 0; return; }
	if (iFS != iNSWatchFS) { iNSWatchFS = iFS; iNSWatchMs = 0; return; }
	iNSWatchMs = iNSWatchMs + 250;
	int iLim = NS_STUCK_MS;
	if (bHop) { iLim = NS_HOP_STUCK_MS; }
	if (iNSWatchMs < iLim) { return; }
	string sStA = "";
	SendMessage(mc, "lsle", MSG_CHARACTER_EX_MSG, "GetAnim", 0, &sStA);
	string sStR = "-";
	if (CheckAttribute(mc, "actions.recoil")) { sStR = mc.actions.recoil; }
	Trace("NSHOOT: the fight state " + iFS + " (" + iPk + ") stuck " + iNSWatchMs + " ms: the hero let go, phase " + iNSPhase + ", anim " + sStA + ", recoil " + sStR);
	iNSWatchFS = 0;
	iNSWatchMs = 0;
	SendMessage(mc, "ls", MSG_CHARACTER_EX_MSG, "BreakFight");
	SendMessage(mc, "lsll", MSG_CHARACTER_EX_MSG, "SetFightState", 0, 0);
	mc.actions = "";
}
