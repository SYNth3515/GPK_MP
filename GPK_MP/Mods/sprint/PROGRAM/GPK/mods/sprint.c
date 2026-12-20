// Mod "sprint": Shift = sprint on land (the action "sprint" of the .ani files, costs energy), Alt = walk (ChrRun).
// Included by seadogs.c (the patch of the mod); the keys are set again after every setup of the controls.

#define SPRINT_KEY_WALK		18		// VK_MENU (Alt): ChrRun
#define SPRINT_KEY_RUN		16		// VK_SHIFT: ModSprint
#define SPRINT_TICK_MS			100		// ms
#define SPRINT_COST			5.0	// s80m: energy per second (was 10; x0.5) (the energy comes back by itself ~1.7 per second)
#define SPRINT_RELOCK_MS	40		// the moving keys are locked so long when the speed changes
#define SPRINT_MIN_START	5.0		// energy needed to start

bool bSprintHeld = false;
bool bSprintFwd = false;
bool bSprintFwd2 = false;
bool bSprintTicking = false;
int iSprintGen = 0;		// s80j: every press starts a new tick generation (a save keeps the flag, not the event)
bool bSprintTired = false;
bool bSprintRelock = false;
bool bSprintMeasureOk = false;

// one walk action of the hero swapped for a run while the sprint is on (the old name kept in ModSprint.<act>)
void Sprint_Wade(ref chr, string sAct, string sRun, bool bOn)
{
	if (bOn)
	{
		if (!CheckAttribute(chr, "actions." + sAct)) { return; }
		string sOld = chr.actions.(sAct);
		if (sOld == sRun) { return; }
		if (sOld != "walk" && sOld != "fight walk") { return; }
		chr.ModSprint.(sAct) = sOld;
		chr.actions.(sAct) = sRun;
		return;
	}
	if (!CheckAttribute(chr, "ModSprint." + sAct)) { return; }
	if (CheckAttribute(chr, "actions." + sAct))
	{
		if (chr.actions.(sAct) == sRun) { chr.actions.(sAct) = chr.ModSprint.(sAct); }
	}
	DeleteAttribute(chr, "ModSprint." + sAct);
}
string sSprintLastWhy = "";

// the keys go past keygroups (group ""), so the options file keeps Shift for ChrRun: the game without the mod is as before
void Sprint_ApplyKeys()
{
	int iFlags = USE_AXIS_AS_BUTTON;
	if (CheckAttribute(&InterfaceStates, "alwaysrun"))
	{
		if (sti(InterfaceStates.alwaysrun) == false) { iFlags = USE_AXIS_AS_BUTTON + INVERSE_CONTROL; }
	}
	CI_CreateAndSetControls("", "ChrRun", SPRINT_KEY_WALK, iFlags, false);
	// a plain button of the land group (remapping off: not written to the options); a groupless axis control never fired
	CI_CreateAndSetControls("PrimaryLand", "ModSprint", SPRINT_KEY_RUN, 0, false);
	MapControlToGroup("ModSprint", "FightModeControls");	// the sprint in the fight mode too (Shift there is also the attack modifier: both work)
	Trace("SPRINT: keys set (ChrRun = Alt, ModSprint = Shift), run flags " + iFlags);
}

void Sprint_CtrlOn()
{
	string sCtl = GetEventData();
	if (bSprintRelock) { return; }		// our own short lock of the moving keys
	Sprint_TraceCtl("on", sCtl);
	if (sCtl == "ChrForward") { bSprintFwd = true; }
	if (sCtl == "ChrForward2") { bSprintFwd2 = true; }
	if (sCtl != "ModSprint") { return; }
	bSprintHeld = true;
	iSprintGen = iSprintGen + 1;
	bSprintTicking = true;
	PostEvent("Sprint_Tick", SPRINT_TICK_MS, "l", iSprintGen);
}

void Sprint_CtrlOff()
{
	string sCtl = GetEventData();
	if (bSprintRelock)
	{
		if (sCtl != "ModSprint") { return; }
	}
	if (sCtl == "ModSprint")
	{
		if (bSprintHeld) { Sprint_TraceCtl("off", sCtl); }
	}
	else { Sprint_TraceCtl("off", sCtl); }
	if (sCtl == "ChrForward") { bSprintFwd = false; }
	if (sCtl == "ChrForward2") { bSprintFwd2 = false; }
	if (sCtl == "ModSprint") { bSprintHeld = false; }
}

// debug: the keys of the mod and of the moving go to compile.log
void Sprint_TraceCtl(string sWhat, string sCtl)
{
	bool bLog = false;
	if (sCtl == "ModSprint") { bLog = true; }
	if (sCtl == "ChrRun") { bLog = true; }
	if (sCtl == "ChrForward") { bLog = true; }
	if (sCtl == "ChrStrafeLeft") { bLog = true; }
	if (sCtl == "ChrStrafeRight") { bLog = true; }
	if (bLog) { Trace("SPRINT: " + sCtl + " " + sWhat); }
}

string Sprint_Why(ref chr)
{
	if (IsEntity(loadedLocation) == false) { return "no location"; }
	if (!CheckAttribute(chr, "chr_ai.energy")) { return "no energy attr"; }
	if (!CheckAttribute(chr, "actions.run")) { return "no actions.run"; }
	if (!bSprintFwd)
	{
		if (!bSprintFwd2) { return "not forward"; }
	}
	return "run action " + chr.actions.run;
}

bool Sprint_IsOn(ref chr)
{
	if (!CheckAttribute(chr, "actions.run")) { return false; }
	if (chr.actions.run == "sprint") { return true; }
	return false;
}

bool Sprint_Can(ref chr)
{
	if (IsEntity(loadedLocation) == false) { return false; }
	if (!CheckAttribute(chr, "chr_ai.energy")) { return false; }
	if (!CheckAttribute(chr, "actions.run")) { return false; }
	// overload: "walk"
	bool bRunAct = false;
	if (chr.actions.run == "run") { bRunAct = true; }
	if (chr.actions.run == "sprint") { bRunAct = true; }
	if (!bRunAct) { return false; }
	// in the fight mode the run is actions.fightrun ("fight walk" when overloaded)
	if (LAi_IsFightMode(chr))
	{
		if (!CheckAttribute(chr, "actions.fightrun")) { return false; }
		bRunAct = false;
		if (chr.actions.fightrun == "fight run") { bRunAct = true; }
		if (chr.actions.fightrun == "fight sprint") { bRunAct = true; }
		if (!bRunAct) { return false; }
	}
	if (LAi_IsDead(chr)) { return false; }
	if (!bSprintFwd)
	{
		if (!bSprintFwd2) { return false; }
	}
	return true;
}

void Sprint_Set(ref chr, bool bOn)
{
	if (Sprint_IsOn(chr) == bOn) { return; }
	Trace("SPRINT: set " + bOn + ", energy " + chr.chr_ai.energy + ", run " + chr.actions.run);
	if (bOn) { chr.actions.run = "sprint"; }
	else { chr.actions.run = "run"; }
	// the fight mode run too ([fight sprint] of the .ani files); left alone when overloaded ("fight walk")
	if (CheckAttribute(chr, "actions.fightrun"))
	{
		if (bOn)
		{
			if (chr.actions.fightrun == "fight run") { chr.actions.fightrun = "fight sprint"; }
		}
		else
		{
			if (chr.actions.fightrun == "fight sprint") { chr.actions.fightrun = "fight run"; }
		}
	}
	// in the water: [swim sprint]
	if (CheckAttribute(chr, "actions.swim"))
	{
		if (bOn)
		{
			if (chr.actions.swim == "swim") { chr.actions.swim = "swim sprint"; }
		}
		else
		{
			if (chr.actions.swim == "swim sprint") { chr.actions.swim = "swim"; }
		}
	}
	// s80i: wading (water over the knees, not swimming) the engine always walks (Location.dll IsRun = run && !inWater
	// [chr+0x107]): the walk becomes the run while the sprint is on
	Sprint_Wade(chr, "walk", "run", bOn);
	Sprint_Wade(chr, "fightwalk", "fight run", bOn);
	chr.actions = "";		// the engine reads the actions again (as EndChangeCharacterActions)
	// Location.dll sets the speed of a move only when the move starts: the same run going on keeps the old speed.
	// So the moving keys are locked for a moment: the hero "stops" for one frame and starts the run again with the new speed.
	if (bSprintFwd || bSprintFwd2) { Sprint_Relock(true); }
}

void Sprint_Relock(bool bLock)
{
	bSprintRelock = bLock;
	LockControl("ChrForward", bLock);
	LockControl("ChrForward1", bLock);
	LockControl("ChrForward2", bLock);
	if (bLock) { PostEvent("Sprint_Unlock", SPRINT_RELOCK_MS); }
}

void Sprint_Unlock()
{
	if (bSprintRelock) { Sprint_Relock(false); }
}

// debug: the real speed of the hero (m/s over 1 s) goes to compile.log while moving
float fSprintX = 0.0;
float fSprintZ = 0.0;
int iSprintMeasure = 0;
void Sprint_Measure(ref chr)
{
	float fX = 0.0;
	float fY = 0.0;
	float fZ = 0.0;
	if (!GetCharacterPos(chr, &fX, &fY, &fZ)) { return; }
	if (!bSprintMeasureOk)
	{
		// the first point after a pause: only remembered
		bSprintMeasureOk = true;
		fSprintX = fX;
		fSprintZ = fZ;
		iSprintMeasure = 0;
		return;
	}
	iSprintMeasure = iSprintMeasure + 1;
	if (iSprintMeasure < 10) { return; }
	iSprintMeasure = 0;
	float fD = sqrt((fX - fSprintX) * (fX - fSprintX) + (fZ - fSprintZ) * (fZ - fSprintZ));
	fSprintX = fX;
	fSprintZ = fZ;
	float fS = fD * 1000.0 / (10.0 * SPRINT_TICK_MS);
	if (fS > 0.5)
	{
		if (fS < 50.0) { Trace("SPRINT: speed " + fS + " m/s, action " + chr.actions.run); }
	}
}

void Sprint_Tick()
{
	int iG = GetEventData();
	if (iG != iSprintGen) { return; }
	ref mc = GetMainCharacter();
	bool bWant = false;
	if (bSprintHeld)
	{
		bWant = Sprint_Can(mc);
		if (!bWant)
		{
			string sWhy = Sprint_Why(mc);
			if (sWhy != sSprintLastWhy) { Trace("SPRINT: no sprint: " + sWhy); }
			sSprintLastWhy = sWhy;
		}
		else { sSprintLastWhy = ""; }
	}
	if (bWant)
	{
		float fE = stf(mc.chr_ai.energy);
		// a new sprint (not going on now) only from SPRINT_MIN_START
		if (!Sprint_IsOn(mc))
		{
			if (fE < SPRINT_MIN_START) { bSprintTired = true; }
		}
		if (bSprintTired)
		{
			// after the energy ran out: a new sprint only from SPRINT_MIN_START
			if (fE < SPRINT_MIN_START) { bWant = false; }
			else { bSprintTired = false; }
		}
		if (bWant)
		{
			fE = fE - SPRINT_COST * SPRINT_TICK_MS / 1000.0;
			if (fE <= 0.0) { fE = 0.0; bWant = false; bSprintTired = true; }
			mc.chr_ai.energy = fE;
		}
	}
	if (IsEntity(loadedLocation))
	{
		Sprint_Set(mc, bWant);
		Sprint_Measure(mc);
	}
	if (bSprintHeld || Sprint_IsOn(mc))
	{
		PostEvent("Sprint_Tick", SPRINT_TICK_MS, "l", iSprintGen);
	}
	else
	{
		bSprintTicking = false;
		bSprintMeasureOk = false;
	}
}
