// Mod "sandro": Sandro Thorn on Bermuda trains the crew and the officers for money.
// Included by seadogs.c (the patch of the mod). The dialog: dialogs\russian\Mod\Sandro.c.

#define SANDRO_ID			"ModSandro"
#define SANDRO_LOC			"Pirates_town"
#define SANDRO_GROUP		"officers"
#define SANDRO_LOCATOR		"reload3_3"		// at the door of the residence (reload3_back)

// the prices (used by the dialog too)
#define SANDRO_SKILL_BASE	300.0			// one point of an officer skill: base * k^skill
#define SANDRO_SKILL_K		1.06
#define SANDRO_CREW_STEP	20.0			// crew experience per lesson (s83: x4)
#define SANDRO_SKILL_STEP	4				// officer skill points per lesson (s83: x4)
#define SANDRO_CREW_BASE	500.0			// a crew lesson: (base + man * crew) * k^exp
#define SANDRO_CREW_MAN		10.0
#define SANDRO_CREW_K		1.04

int Sandro_SkillPrice(int iSkill)
{
	return makeint(SANDRO_SKILL_BASE * pow(SANDRO_SKILL_K, makefloat(iSkill)) + 0.5);
}

int Sandro_CrewPrice(int iCrew, float fExp)
{
	return makeint((SANDRO_CREW_BASE + SANDRO_CREW_MAN * makefloat(iCrew)) * pow(SANDRO_CREW_K, fExp) + 0.5);
}

// created once (a new game), lives forever (no LifeDay); the location logs him in like any town NPC
void Sandro_Create()
{
	if (GetCharacterIndex(SANDRO_ID) >= 0) return;
	int iChar = NPC_GenerateCharacter(SANDRO_ID, "Pirate_9", "man", "man", 15, PIRATE, -1, false);
	if (iChar < 0) return;
	ref sld = GetCharacter(iChar);
	sld.name = "Сандро";
	sld.lastname = "Торн";
	sld.greeting = "Teacher_pirat";
	sld.dialog.filename = "Mod\Sandro.c";
	sld.dialog.currentnode = "First time";
	sld.dialog.TempNode = "First time";
	sld.city = "Pirates";
	SetSPECIAL(sld, 9, 8, 10, 3, 6, 10, 4);
	InitStartParam(sld);
	SetEnergyToCharacter(sld);
	GiveItem2Character(sld, "blade1");
	EquipCharacterByItem(sld, "blade1");
	LAi_SetImmortal(sld, true);
	LAi_SetStayType(sld);
	ChangeCharacterAddressGroup(sld, SANDRO_LOC, SANDRO_GROUP, SANDRO_LOCATOR);
	Trace("SANDRO: created " + iChar);
}

void Sandro_OnLocation()
{
	Sandro_Create();
	// s86 (user, /getmypos): he stands by the wall, not in the middle of the road
	if (!IsEntity(loadedLocation)) return;
	if (loadedLocation.id != SANDRO_LOC) return;
	int iS = GetCharacterIndex(SANDRO_ID);
	if (iS < 0) return;
	ref rS = &Characters[iS];
	if (rS.location != SANDRO_LOC) return;
	TeleportCharacterToPosAy(rS, 6.46, 2.05, 4.02, 0.827);
}
