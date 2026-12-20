// Mod "strafe": out of the fight A / D alone (no W / S) walk / run the hero to the side (Location.dll p85 moves him at
// ay +- 90 deg); here the walk / run actions of the hero become the side steps [strafe_<l|r>_<walk|run>] meanwhile.
#define STR_ANIS		"|Angellica|angellica|Danielle|danielle|YokoDias|yokodias|Yokodias|armor|Armor|jessika|Jessika|man|Man|man2|Man2|man_kvl2|Man_kvl2|mush_Angellica|mush_angellica|Mush_angellica|mush_Danielle|mush_danielle|Mush_danielle|mush_Jessika|mush_jessika|Mush_jessika|mush_YokoDias|mush_yokodias|Mush_yokodias|mush_man2|Mush_man2|mush_man_kvl2|Mush_man_kvl2|mush_towngirl2|Mush_towngirl2|mush_whore|Mush_whore|mush_woman|Mush_woman|mushketer|Mushketer|mushketer_mp|Mushketer_mp|skeleton|Skeleton|swim|Swim|test|Test|towngirl|Towngirl|towngirl2|Towngirl2|towngirl3|Towngirl3|whore|Whore|woman|Woman|"

bool bStrL = false;
bool bStrR = false;
int iStrDir = 0;			// the side steps set: -1 left, 1 right (s87: by the real move of the hero, not by the keys)
string sStrWalk = "walk";	// the actions before them
string sStrRun = "run";
bool bStrTick = false;		// s87: the watch runs while A or D is held
int iStrGen = 0;
bool bStrPos = false;
float fStrX = 0.0;
float fStrZ = 0.0;

bool Str_Can(ref mc)
{
	if (!IsEntity(loadedLocation)) { return false; }
	if (!IsEntity(mc)) { return false; }
	if (LAi_IsFightMode(mc)) { return false; }
	if (!CheckAttribute(mc, "model.animation")) { return false; }
	if (findsubstr(STR_ANIS, "|" + mc.model.animation + "|", 0) < 0) { return false; }
	return true;
}

void Str_SetDir(int iDir)
{
	ref mc = GetMainCharacter();
	if (iDir == iStrDir) { return; }
	if (iStrDir == 0)
	{
		sStrWalk = "walk";
		if (CheckAttribute(mc, "actions.walk")) { sStrWalk = mc.actions.walk; }
		sStrRun = "run";
		if (CheckAttribute(mc, "actions.run")) { sStrRun = mc.actions.run; }
		if (sStrRun == "sprint") { sStrRun = "run"; }		// the mod "sprint" sets it again
		if (findsubstr(sStrWalk, "strafe_", 0) == 0) { sStrWalk = "walk"; }
		if (findsubstr(sStrRun, "strafe_", 0) == 0) { sStrRun = "run"; }
	}
	iStrDir = iDir;
	if (iDir == 0)
	{
		if (CheckAttribute(mc, "actions.walk"))
		{
			if (findsubstr(mc.actions.walk, "strafe_", 0) == 0) { mc.actions.walk = sStrWalk; }
		}
		if (CheckAttribute(mc, "actions.run"))
		{
			if (findsubstr(mc.actions.run, "strafe_", 0) == 0) { mc.actions.run = sStrRun; }
		}
	}
	else
	{
		string sS = "l";
		if (iDir > 0) { sS = "r"; }
		mc.actions.walk = "strafe_" + sS + "_walk";
		mc.actions.run = "strafe_" + sS + "_run";
	}
	mc.actions = "";
	Trace("STRAFE: dir " + iDir + ", walk " + mc.actions.walk + ", run " + mc.actions.run + ", ay " + Str_RawAy(mc) + ", keys L" + bStrL + " R" + bStrR);
}

// s85: the turn of the body of the strafing hero (GetCharacterAy of characters.c adds it: the net game and the coop send it)
float Str_BodyOff(ref chr)
{
	if (iStrDir == 0) { return 0.0; }
	if (!CheckAttribute(chr, "index")) { return 0.0; }
	if (sti(chr.index) != GetMainCharacterIndex()) { return 0.0; }
	return iStrDir * 1.5707963;
}

// s85: the yaw of the engine (GetCharacterAy adds the side turn of the body while strafing)
float Str_RawAy(ref mc)
{
	float ay = 0.0;
	SendMessage(mc, "le", MSG_CHARACTER_GETAY, &ay);
	return ay;
}

void Str_CtrlOn()
{
	string sCtl = GetEventData();
	Str_Key(sCtl, true);
}

void Str_CtrlOff()
{
	string sCtl = GetEventData();
	Str_Key(sCtl, false);
}

// s87: the keys only start the watch: W / S were tracked here too and went wrong (W held seen as free, then S as held),
// so the side steps played while the hero walked forward and the forward walk while he went to the side (the slide).
// Now the side steps follow the real move of the hero (Location p85 moves him at ay +- 90 deg only for A / D alone).
void Str_Key(string sCtl, bool bOn)
{
	bool bMine = false;
	if (sCtl == "ChrStrafeLeft") { bStrL = bOn; bMine = true; }
	if (sCtl == "ChrStrafeRight") { bStrR = bOn; bMine = true; }
	if (sCtl == "ChrForward") { bMine = true; }
	if (sCtl == "ChrBackward") { bMine = true; }
	if (sCtl == "ChrFightMode") { bMine = true; }
	if (!bMine) { return; }
	if (!bStrL && !bStrR) { Str_SetDir(0); return; }
	if (bStrTick) { return; }
	bStrTick = true;
	bStrPos = false;
	iStrGen++;
	PostEvent("Str_Later", 50, "l", iStrGen);
}

// the watch: every 100 ms the move of the hero; the mod "sprint" sets actions.run on Shift: while strafing the side run
// comes back
void Str_Later()
{
	int iGen = GetEventData();
	if (iGen != iStrGen) { return; }
	if (!bStrL && !bStrR) { bStrTick = false; Str_SetDir(0); return; }
	ref mc = GetMainCharacter();
	float x, y, z;
	bool bOk = Str_Can(mc);
	if (bOk) { bOk = GetCharacterPos(mc, &x, &y, &z); }
	if (!bOk)
	{
		Str_SetDir(0);
		bStrPos = false;
		PostEvent("Str_Later", 100, "l", iStrGen);
		return;
	}
	if (bStrPos)
	{
		float dx = x - fStrX;
		float dz = z - fStrZ;
		float d = sqrt(dx * dx + dz * dz);
		if (d > 0.03)
		{
			float ay = Str_RawAy(mc);
			float fSide = dx * cos(ay) - dz * sin(ay);		// + = to the right of the face (p85: ay + pi / 2 for D)
			int iDir = 0;
			if (fSide > 0.8 * d) { iDir = 1; }
			if (fSide < -0.8 * d) { iDir = -1; }
			Str_SetDir(iDir);
		}
		else
		{
			if (d < 0.005) { Str_SetDir(0); }
		}
	}
	fStrX = x;
	fStrZ = z;
	bStrPos = true;
	if (iStrDir != 0)
	{
		string sS = "l";
		if (iStrDir > 0) { sS = "r"; }
		if (CheckAttribute(mc, "actions.run"))
		{
			if (mc.actions.run != "strafe_" + sS + "_run") { mc.actions.run = "strafe_" + sS + "_run"; mc.actions = ""; }
		}
	}
	PostEvent("Str_Later", 100, "l", iStrGen);
}

void Str_OnLocation()
{
	bStrL = false;
	bStrR = false;
	iStrDir = 0;
	bStrTick = false;
	bStrPos = false;
	iStrGen++;
}
