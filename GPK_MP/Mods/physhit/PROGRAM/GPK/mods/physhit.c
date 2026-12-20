// Mod "physhit": hit flinches. Location.dll p89 "Flinch" (kind, region, dx, dz, amp in mrad) -> Animation.dll p88: the
// bone of the region nearest to the point hit and two of its parents turn about the axis up x push by a damped spring
// over the animation. kind 0 = a hit (0.55 s), 1 = the killing hit (1.2 s, slower). (dx, dz): the push in world space
// (Location.dll p98 turns it into the model space). The ragdoll settings: Mods\physhit\ragdoll.ini (Animation.dll p97).
#define PHY_HEAD	0
#define PHY_CHEST	1
#define PHY_BELLY	2
#define PHY_SHL_PX	3
#define PHY_SHL_NX	4

int iPhyAns = -1;		// the first answer of the dll: traced once
int iPhyRag = -1;		// the same for the ragdoll (p90 / p91)
int iPhyBad = 0;		// refusals traced (each refusal up to 30, then silent); codes: Versions/_tools/patch/p92_physhit_diag.py
int iPhyLX = 0;			// Phy_Dir: the push in WORLD space (mm of a unit vector; Location.dll p98 turns it into the model space)
int iPhyLZ = 0;
int iPhyPreIdx = -1;	// Phy_Pre: the push taken before the damage (a dead body answers no position)
int iPhyPreLX = 0;
int iPhyPreLZ = 0;
#define PHY_DEATH_PART	0.0		// (a define: globals are kept in the saves) the switch: the part of the death animation played before the ragdoll: 0.0 = off (no death animation: the ragdoll at once), 0.5 = half, 1.0 = all of it (Animation.dll p95b)
#define PHY_PUSH		1.0		// the push of the body at the ragdoll start: x the speed of the hit (blade 2-3, pistol 3, musket ~6, x0.7 m/s at the head); 0.0 = none, 1.0 = the full old push
int iPhyDelay = 100;	// the killing hit: ms before the ragdoll is armed (p95: Animation.dll starts it itself when the death animation ends)

// the push from the attacker to the one hit in WORLD space (x, z); false and (0, 0) when a position is not answered
// (p98: Location.dll turns it into the model space by the model matrix; the turn by ay here went wrong ways)
bool Phy_Dir(ref enemy, ref attack)
{
	iPhyLX = 0;
	iPhyLZ = 0;
	float ex, ey, ez, ax, ah, az;
	if (!GetCharacterPos(enemy, &ex, &ey, &ez)) { return false; }
	if (!GetCharacterPos(attack, &ax, &ah, &az)) { return false; }
	float dx = ex - ax;
	float dz = ez - az;
	float fL = sqrt(dx * dx + dz * dz);
	if (fL < 0.01) { return false; }
	iPhyLX = MakeInt(dx / fL * 1000.0);
	iPhyLZ = MakeInt(dz / fL * 1000.0);
	return true;
}

// the side of the push for the shoulder choice: > 0 = to the right of the one hit (by his ay)
float Phy_SideX(ref enemy)
{
	float fAy = 0.0;
	SendMessage(enemy, "le", MSG_CHARACTER_GETAY, &fAy);
	return makefloat(iPhyLX) * cos(fAy) - makefloat(iPhyLZ) * sin(fAy);
}

// LAi_CalcDamageForBlade / LAi_GunCalcDamage (before the damage, the one hit still lives): the push of this hit
void Phy_Pre(aref attack, aref enemy)
{
	if (!CheckAttribute(enemy, "index")) { return; }
	if (!Phy_Dir(enemy, attack)) { return; }
	iPhyPreIdx = sti(enemy.index);
	iPhyPreLX = iPhyLX;
	iPhyPreLZ = iPhyLZ;
}

// the killing hit: the ragdoll is armed after iPhyDelay ms (Animation.dll p90 / p95, Location.dll p91): it starts with
// no push when the death animation holds its last frame; without them the strong flinch of kind 1 over the death animation
void Phy_Death(ref enemy, ref attack, int iRegion, float fSpeed, float fAmp, bool bMelee)
{
	if (!IsEntity(enemy)) { return; }
	if (!CheckAttribute(enemy, "index")) { return; }
	int iIdx = sti(enemy.index);
	enemy.PhyArmed = 1;		// s88c: Phy_AnyDeath skips this death (armed here with the push of the hit)
	Phy_Dir(enemy, attack);
	if (iPhyPreIdx == iIdx)
	{
		// the body is dead already: its position is not answered, the push was taken before the damage
		iPhyLX = iPhyPreLX;
		iPhyLZ = iPhyPreLZ;
	}
	iPhyPreIdx = -1;
	// part of the fall is the animation already: a softer push
	int iPart = 0;
	int iPush = MakeInt(fSpeed * 70.0 * PHY_PUSH);		// cm/s
	if (iPush < 0) { iPush = 0; }
	if (PHY_DEATH_PART < 0.999 || bMelee)
	{
		int iPm = MakeInt(PHY_DEATH_PART * 1000.0);
		if (iPm < 1) { iPm = 1; }
		if (iPm > 999) { iPm = 999; }
		int iMel = 0;
		if (bMelee) { iMel = 5000; }		// s87j: Animation.dll p102: + 5000 cm/s = a blade kill (push_melee, death_part_melee)
		iPart = 0 - ((iPush + iMel) * 1000 + iPm);		// p95c: -(push cm/s * 1000 + the part in 1/1000)
	}
	else { iPart = iPush * 10; }		// all of the death animation: a plain speed in mm/s		// p95b: a negative speed = the part
	PostEvent("Phy_RagEv", iPhyDelay, "llllll", iIdx, iPhyLX, iPhyLZ, iPart, iRegion, MakeInt(fAmp * 1000.0));
}

// s88: the coop (net\LandNpc.c NetLand_NpcRagdoll) sends "Ragdoll" to the dead NPC copies only with this flag
void Phy_OnLocation()
{
	InterfaceStates.ModPhy = 1;
}

// s88c: any other death (the coop blows of the players on the host, poison, quests, fire of the musket of NPC by the engine
// path without the hooks): the ragdoll without a push. LAi_CheckKillCharacter posts EVENT_CHARACTER_DEAD (1 ms) after the
// hook of the hit (Phy_Death) has run in the same frame, so a death of a blade or a bullet is armed once
void Phy_AnyDeath()
{
	aref chr = GetEventData();
	if (!CheckAttribute(chr, "index")) { return; }
	if (CheckAttribute(chr, "PhyArmed")) { DeleteAttribute(chr, "PhyArmed"); return; }
	if (CheckAttribute(chr, "NetLandNpcDead")) { return; }		// a coop copy: net\LandNpc.c NetLand_NpcRagdoll
	int iIdx = sti(chr.index);
	if (iIdx == GetMainCharacterIndex()) { return; }		// the hero: the death screen / the coop revive
	if (!IsEntity(chr)) { return; }
	int iPm = MakeInt(PHY_DEATH_PART * 1000.0);
	if (iPm < 1) { iPm = 1; }
	if (iPm > 999) { iPm = 999; }
	int lx = 0;
	int lz = 0;
	int iPush = 0;
	if (iPhyPreIdx == iIdx)
	{
		// a hit with the hook before the damage (Phy_Pre) and no hook after it: its direction with a small push (blade 2 m/s)
		lx = iPhyPreLX;
		lz = iPhyPreLZ;
		iPush = 140;
		iPhyPreIdx = -1;
	}
	if (CheckAttribute(chr, "PhyPush.t"))
	{
		// s88d: the blow of a coop player on the host (net\coop\CoopHostLand.c CoopLand_PhyPush): unit x1000 in world space
		int iAgo = Net_GetTickCount() - sti(chr.PhyPush.t);
		if (iAgo >= 0 && iAgo < 1500)
		{
			lx = sti(chr.PhyPush.lx);
			lz = sti(chr.PhyPush.lz);
			if (sti(chr.PhyPush.kind) == 1) { iPush = 210; }		// a shot (3 m/s x 70)
			else { iPush = 175 + 5000; }		// a blade (2.5 m/s x 70) + the blade kill mark (push_melee, death_part_melee)
		}
		DeleteAttribute(chr, "PhyPush");
	}
	PostEvent("Phy_RagEv", iPhyDelay, "llllll", iIdx, lx, lz, 0 - (iPush * 1000 + iPm), -1, 750);		// s94: -1 = no region (p108: no hand to a wound)
}

void Phy_RagEv()
{
	int iIdx = GetEventData();
	int lx = GetEventData();
	int lz = GetEventData();
	int iSpd = GetEventData();
	int iRegion = GetEventData();
	int iAmp = GetEventData();
	if (iIdx < 0 || iIdx >= TOTAL_CHARACTERS) { return; }
	ref enemy = &Characters[iIdx];
	DeleteAttribute(enemy, "PhyArmed");
	if (!IsEntity(enemy)) { return; }
	if (!LAi_IsDead(enemy)) { return; }
	// s95 p108: the region rides in the speed: |spd| = (region + 1) * 100000000 + |spd| (the hand to the wound, no arms forward
	// for the head). s94 put it in dx, but Location p98 turns dx / dz into the model space: the bodies flew off the map
	int iSpr = iSpd;
	if (iRegion >= 0 && iRegion <= 5)
	{
		int iAs = iSpd;
		if (iAs < 0) { iAs = 0 - iAs; }
		if (iAs < 100000000)
		{
			iAs = (iRegion + 1) * 100000000 + iAs;
			if (iSpd < 0) { iSpr = 0 - iAs; } else { iSpr = iAs; }
		}
	}
	int iR = SendMessage(enemy, "lslll", MSG_CHARACTER_EX_MSG, "Ragdoll", lx, lz, iSpr);
	bool bRLog = false;
	if (iPhyRag != iR) { bRLog = true; }
	if (iR <= 0) { if (iPhyBad < 30) { bRLog = true; iPhyBad++; } }
	if (bRLog)
	{
		iPhyRag = iR;
		Trace("PHYHIT: ragdoll " + enemy.id + " push " + lx + "," + lz + " speed " + iSpd + " mm/s -> " + iR + " (1 = ok, 0 or less = refused, see p92)");
	}
	if (iR <= 0)
	{
		// no ragdoll: the strong flinch over the rest of the death animation
		int iFr = iRegion;
		if (iFr < 0) { iFr = PHY_CHEST; }
		int iFl = SendMessage(enemy, "lslllll", MSG_CHARACTER_EX_MSG, "Flinch", 1, iFr, lx, lz, iAmp);
		if (iFl <= 0) { if (iPhyBad < 30) { iPhyBad++; Trace("PHYHIT: death flinch " + enemy.id + " -> " + iFl); } }
	}
}

int Phy_Send(ref enemy, ref attack, int iKind, int iRegion, float fAmp)
{
	if (!IsEntity(enemy)) { return 0; }
	Phy_Dir(enemy, attack);
	int lx = iPhyLX;
	int lz = iPhyLZ;
	if (iRegion == PHY_SHL_PX || iRegion == PHY_SHL_NX)
	{
		// the push to +x hits the shoulder on the -x side
		float fSide = Phy_SideX(enemy);
		if (fSide > 250.0) { iRegion = PHY_SHL_NX; }
		if (fSide < -250.0) { iRegion = PHY_SHL_PX; }
	}
	int iR = SendMessage(enemy, "lslllll", MSG_CHARACTER_EX_MSG, "Flinch", iKind, iRegion, lx, lz, MakeInt(fAmp * 1400.0));		// p95: x1.4
	bool bLog = false;
	if (iPhyAns < 0) { bLog = true; }
	if (iR <= 0) { if (iPhyBad < 30) { bLog = true; iPhyBad++; } }
	if (bLog)
	{
		iPhyAns = iR;
		Trace("PHYHIT: flinch " + enemy.id + " kind " + iKind + " region " + iRegion + " push " + lx + "," + lz + " amp " + fAmp + " -> " + iR + " (bone + 1 = ok, 0 or less = refused, see p92)");
	}
	return iR;
}

int Phy_RandShoulder()
{
	if (rand(1) == 0) { return PHY_SHL_PX; }
	return PHY_SHL_NX;
}

// LAi_CalcExperienceForBlade: a blade hit that went through (after the damage)
void Phy_Blade(aref attack, aref enemy, string attackType, bool isBlocked)
{
	if (isBlocked)
	{
		Phy_Send(enemy, attack, 0, PHY_CHEST, 0.08);
		return;
	}
	if (LAi_IsDead(enemy))
	{
		float fSp = 2.0;
		if (attackType == "force" || attackType == "break") { fSp = 3.0; }
		Phy_Death(enemy, attack, PHY_CHEST, fSp, 0.75, true);
		return;
	}
	int r = rand(99);
	int iReg = PHY_CHEST;
	float fAmp = 0.3;
	if (attackType == "fast")
	{
		if (r < 30) { iReg = PHY_HEAD; }
		else { if (r >= 70) { iReg = Phy_RandShoulder(); } }
		fAmp = 0.28;
	}
	if (attackType == "force")
	{
		if (r < 20) { iReg = PHY_HEAD; }
		else { if (r >= 80) { iReg = Phy_RandShoulder(); } }
		fAmp = 0.4;
	}
	if (attackType == "round")
	{
		iReg = Phy_RandShoulder();
		if (r < 30) { iReg = PHY_CHEST; }
		fAmp = 0.33;
	}
	if (attackType == "break")
	{
		if (r < 50) { iReg = PHY_HEAD; }
		fAmp = 0.5;
	}
	Phy_Send(enemy, attack, 0, iReg, fAmp);
}

// LAi_GunCalcExperience: a bullet that hit (after the damage); the mod "newshoot" marks the head shots
void Phy_Gun(aref attack, aref enemy)
{
	bool bHead = false;
	if (CheckAttribute(enemy, "ns_headhit"))
	{
		bHead = true;
		DeleteAttribute(enemy, "ns_headhit");
	}
	float fK = 1.0;
	if (CheckAttribute(attack, "equip.gun"))
	{
		if (findsubstr(attack.equip.gun, "mush", 0) >= 0) { fK = 1.4; }
	}
	if (LAi_IsDead(enemy))
	{
		int iRd = PHY_CHEST;
		if (bHead) { iRd = PHY_HEAD; }
		Phy_Death(enemy, attack, iRd, 3.0 * fK * fK, 0.9 * fK, false);
		return;
	}
	int iReg = PHY_CHEST;
	float fAmp = 0.45;
	if (bHead)
	{
		iReg = PHY_HEAD;
		fAmp = 0.6;
	}
	else
	{
		int r = rand(99);
		if (r < 20) { iReg = PHY_BELLY; }
		else { if (r >= 65) { iReg = Phy_RandShoulder(); } }
	}
	Phy_Send(enemy, attack, 0, iReg, fAmp * fK);
}
