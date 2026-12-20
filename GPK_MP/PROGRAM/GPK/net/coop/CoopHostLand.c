// ================================================================================================
// COOP s49f: "Кооп: Офицеры" stage 3 - the host on land. Included by net\coop\CoopHost.c (a LoadSegment segment: no
// #include of the net headers, own CH_* names; RULE: no "default:" label, the labels are global).
// The client plays the land duel of net\Land.c in the location of the host: its hero (the skin of its profile), the puppets of
// the host (clientID CH_HOST_ID) and of the other officers, the copies of the NPC of the host (net\LandNpc.c, the client part).
// The host is no client of his own server: this file sends what the client of a land duel would get from the server:
//   CH_NSC_COOP_LAND (the location, the clock, the skin of the host) when the host stands in a location; CH_NSC_COOP_LANDEND
//   when he leaves it for the sea / the map; the state and the animation of the host (STATE_R / ANIM_R of CH_HOST_ID); the
//   states of the officers to the others (relay); the NPC list and the places (NPCLIST_R / NPCSTATE_R).
// The character of an officer on the host (CoopOff_<nick>) goes where its player goes (an actor moved by the packets). An NPC
// that hits it does the damage of the single player, the loss of its health goes to its player (NPCHIT_R) and the health is
// given back: the officer of the host never dies, the death is the one of the player (NSC_LAND_DEAD: he waits for the next
// location). A blow of an officer on an NPC (NPCDMG) hurts that NPC only when it is an enemy of the host already.
// ================================================================================================
#define CH_NC_LAND				22
#define CH_LAND_STATE			0
#define CH_LAND_ACT				1
#define CH_LAND_HIT				2
#define CH_LAND_DEAD			3
#define CH_LAND_LOADOUT			4
#define CH_LAND_HITRES			5
#define CH_LAND_HITRES_R		17		// s50l: NSC_LAND_HITRES_R: clientID victim, byte result (to the attacker only)
#define CH_RES_BLOCK			1		// s50l: NET_LANDRES_* of net\Net_Defines.h
#define CH_RES_PARRY			2
#define CH_RES_MISS				3
#define CH_RES_HIT				4
#define CH_RES_FEINT			5
#define CH_T_HIT				520		// s50l: NET_LAND_T_HIT: a reaction played by its name (the game did not take the state)
#define CH_T_BLOCKHIT			420		// NET_LAND_T_BLOCKHIT
#define CH_T_STAGGER			700		// NET_LAND_T_STAGGER
#define CH_DEF_MS				250		// s50l: a block / a dodge of the host this long ago still counts for a blow of a player
#define CH_RACE_MS				520		// s50m: a blow of a player this soon after a clean hit of the host on him went through his hit reaction
#define CH_LAT_DEF				40		// s50m: half a ping to a player before it is measured (CoopLand_HostLat)
#define CH_LAND_ANIM			6
#define CH_LAND_STATE_R			11
#define CH_LAND_HIT_R			13
#define CH_LAND_ACT_R			12
#define CH_LAND_DEAD_R			14
#define CH_LAND_LOADOUT_R		16
#define CH_LAND_ANIM_R			18
#define CH_LAND_ADMIN_R			19
#define CH_LAND_ADM_TPTO		3
#define CH_LAND_NPCLIST_R		29
#define CH_LAND_NPCSTATE_R		31
#define CH_LAND_NPCDMG			34
#define CH_LAND_NPCHIT_R		35
#define CH_LAND_NPCLIST			28		// s73: the leader of an own location of the players sends his NPC (net\LandNpc.c NetLand_NpcSendList)
#define CH_LAND_NPCSTATE		30
#define CH_LAND_NPCDMG_R		36		// s73: NSC_LAND_NPCDMG_R
#define CH_LAND_NPCHITP			37		// s73: NSC_LAND_NPCHITP
#define CH_LAND_PERKS			13		// NET_LAND_PERKS of net\Land.c (the format of the loadout of this version)
#define CH_HOST_ID				31		// COOP_HOST_ID: the clientID of the puppet of the host on the clients
#define CH_ADM_HOST				99		// s49m: the row of the host in the admin menu
#define CH_LANDADM_WEATHER		9		// s49n: NET_LANDADM_WEATHER: the number of the weather of the host
#define CH_LANDADM_BOAT			10		// s50f: NET_LANDADM_BOAT: 1 + the nation of the host when his ship lies at this location
#define CH_LANDADM_SPEED			8		// s49m: NET_LANDADM_SPEED (net\Net_Defines.h): the speed of the game * 4
#define CH_NSC_COOP_LAND		13
#define CH_NSC_COOP_LANDEND		14
#define CH_NPC_MAX				40
#define CH_NPC_CHUNK			4		// a message of the server may be longer than the 128 bytes of a client
#define CH_STATE_MS				50		// s49g: as often as the client of a duel (the run of the puppet of the host was coarse)
#define CH_RUN_SPEED			2.6		// NET_LAND_RUN_SPEED
#define CH_FACE_OFF				0.785	// the turn of the model of the host on W / S with A / D (fNetLandFaceOff of net\Land.c)
#define CH_ANIM_MS				250
#define CH_NPC_LIST_MS			3000
#define CH_NPC_STATE_MS			75
#define CH_OFF_HPBUF			10000.0	// the health of an officer on the host while his player drives him

object CoopLandH;		// Gen, Loc, On; Npc.num, Npc.k<N> = character, Npc.c<chr> = k, Npc.s<k>.* = the state sent last
int iCoopLandStateAt = 0;
int iCoopLandAnimAt = 0;
int iCoopNpcListAt = 0;
int iCoopNpcStateAt = 0;
string sCoopAnim0 = "";
string sCoopAnim1 = "";
string sCoopAnim2 = "";
int iCoopAnimFS = -1;
// s50d: the revive (CoopLand_Rev*)
#define CH_LAND_BOTEVT			27		// NSC_LAND_BOTEVT
#define CH_BOTEVT_REVIVE		3		// NET_LANDBOTEVT_REVIVE
#define CH_REV_DIST				4.0		// m: the body of a friend that the menu offers to get up (s50j: the place where he fell; the 4-7 m of s50i were the distance to the point 0 of the location)
#define CH_LANDADM_BACK			12		// s87: NET_LANDADM_BACK: the musket on the back of a hero
int iCoopBackSendAt = 0;
#define CH_LANDADM_ALARM			13		// s87: NET_LANDADM_ALARM
#define CH_LANDADM_STAYDEAD		11		// s50i: NET_LANDADM_STAYDEAD: a dead player is still dead in the new location
string sCoopRevLoc = "CoopRevive";
bool bCoopHostDeadSent = false;		// s50g: the players know that the host is dead		// the "locator" of the door command lent to the revive
bool bCoopRevLoad = false;
int iCoopRevAt = 0;
int iCoopRevTarget = -1;
int iCoopRevUiAt = 0;
bool bCoopRevOD = false;
float fCoopRevX = 0.0;
float fCoopRevY = 0.0;
float fCoopRevZ = 0.0;
float fCoopRevAy = 0.0;
float fCoopHostAX = 0.0;		// s50j: the place of the host while he lives (a dead body tells nothing of its place)
float fCoopHostAY = 0.0;
float fCoopHostAZ = 0.0;
float fCoopHostAAy = 0.0;
bool bCoopHostAOk = false;
int iCoopRevHintAt = 0;		// s50j: "a healing potion is needed" now and then
float fCoopHostLX = 0.0;
float fCoopHostLZ = 0.0;
int iCoopHostLAt = 0;
// s49g: the keys of the host (the puppet of a client plays the walk by them and turns as the model of the host does)
bool bCoopLandKeysOn = false;
bool bCoopEndActOk = false;		// s49i: the game tells the end of the one-shot animations of the officers
int iCoopFightLog = 0;
int iCoopAnimTrc = 0;		// s90e: the traces "OFFA" of the names played on the officers
int iCoopLandReAt = 0;		// s49j: the location of the host again (CoopLand_Frame)
int iCoopHudAt = 0;		// s49m: the icons of the players on the HUD of the host
int iCoopLandEndReAt = 0;
int iCoopNpcQuickAt = 0;		// s49k: a new NPC goes to the clients at once
int iCoopNpcAdded = 0;
bool bCoopNpcFullLog = false;
int iCoopNpcSwapLog = 0;		// s49u
int iCoopHostBlowV = 0;		// s49l: the blows of the host (the byte of the variant of CH_LAND_ANIM_R)
int iCoopHostBlowSent = 0;
int iCoopHostBlowAt = 0;
int iCoopHostFSAt = 0;
string sCoopHostBlowName = "";
int iCoopBlowLog = 0;
bool bCoopKFwd = false;
bool bCoopKBack = false;
bool bCoopKLeft = false;
bool bCoopKRight = false;
float fCoopHostSpEMA = 0.0;
string sCoopHostBlowAnim = "";		// s49g: the blow of the host that has been dealt to the officers already
int iCoopHDdgAt = 0;		// s50l: the last frame of the dodge of the host (CoopLand_HostDefTick)
int iCoopHBlkAt = 0;		// s50l: the last frame of the block of the host
int iCoopHReactId = 0;		// s50l: the reaction of the host asked last (CoopLand_HostFightReact)
int iCoopHReactLog = 0;
bool bCoopHDuel = false;		// s50m: the dll plays every hit reaction of the host (NetDuel)
int iCoopHDuelAt = 0;
int iCoopHStunUntil = 0;		// s50m: the fight controls of the host wait until then (a reaction asked / played by its name)
int iCoopHStunLvl = 0;
int iCoopHLockLvl = 0;		// s50m: what of them is locked now (CoopLand_HostLock)
int iCoopHRaceLog = 0;
int iCoopHRun0 = 0;		// s50n: the start of the first swing of the same blow of the host (CoopLand_HRepeat)
int iCoopHRunRep = 0;		// s50n: its swings counted after the first one
int iCoopHRunTch = 0;		// s50n: its swings that the game has applied (ChrFgtActApply)
int iCoopHTchAt = 0;		// s50n: a swing of the host applied and not counted yet
int iCoopHTchSmp = 0;
int iCoopHApplyStart = 0;		// s50n: the game applies a swing at its start / at its touch (learned)
int iCoopHApplyTouch = 0;

bool CoopLand_IsOn()
{
	if (!CheckAttribute(&CoopLandH, "On")) { return false; }
	return sti(CoopLandH.On);
}

int CoopLand_Gen()
{
	if (!CheckAttribute(&CoopLandH, "Gen")) { return 0; }
	return sti(CoopLandH.Gen);
}

// the host stands in a loaded location (no sea, no map, no boarding, no fade of a move)
bool CoopLand_HostReady()
{
	if (IsEntity(&worldMap)) { return false; }
	// s49o: the cabin, the hold, the deck are loaded from the sea (bSeaActive stays, bAbordageStarted is set): land for the players
	if (bSeaActive || bAbordageStarted)
	{
		if (!bCabinStarted && !bDeckBoatStarted)
		{
			if (!bAbordageStarted) { return false; }		// s50t: the boarding is land for the players (its location below)
		}
	}
	int iL = FindLoadedLocation();
	if (iL < 0) { return false; }
	if (!CheckAttribute(pchar, "location")) { return false; }
	if (Locations[iL].id != pchar.location) { return false; }
	aref arFader;
	if (FindClass(&arFader, "fader")) { return false; }
	return true;
}

// a client of this game (joined, his officer made)
bool CoopLand_IsMember(int i)
{
	if (i < 0 || i >= COOP_MAXCLIENTS) { return false; }
	if (!sti(NSClients[i].Use)) { return false; }
	if (!CheckAttribute(&NSClients[i], "Coop.Char")) { return false; }
	if (sti(NSClients[i].Coop.Char) < 0) { return false; }
	return true;
}

// a member who has been told the location of now
bool CoopLand_InGen(int i)
{
	if (!CoopLand_IsMember(i)) { return false; }
	if (CheckAttribute(&NSClients[i], "Coop.Solo")) { return false; }		// s70: in a location of his own
	if (!CoopLand_IsOn()) { return false; }
	if (!CheckAttribute(&NSClients[i], "Coop.LandGen")) { return false; }
	return sti(NSClients[i].Coop.LandGen) == CoopLand_Gen();
}

void CoopLand_SendOthers(int wExcept, int iSMsg, bool bGar)
{
	if (CoopSolo_Is(wExcept)) { CoopSolo_SendPeers(wExcept, iSMsg, bGar); return; }		// s71: the players of his own location
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (i == wExcept) { continue; }
		if (!CoopLand_InGen(i)) { continue; }
		NetServer_SendMessage(i, iSMsg, bGar);
	}
}

// the id of an item that every machine knows (a generated blade "blade2_241" is the blade "blade2" of the game)
string CoopLand_BaseItem(string sId)
{
	if (sId == "") { return ""; }
	int iItm = FindItem(sId);
	if (iItm < 0) { return ""; }
	if (CheckAttribute(&Items[iItm], "DefItemID")) { return Items[iItm].DefItemID; }
	return sId;
}

// ------------------------------------------------------------------------------------------------
// every frame (CoopHost_Frame)
// ------------------------------------------------------------------------------------------------
void CoopLand_Frame()
{
	int i;
	int iNow = Net_GetTickCount();
	if (!bCoopLandKeysOn)
	{
		bCoopLandKeysOn = true;
		SetEventHandler("Control Activation", "CoopLand_CtrlOn", 0);
		SetEventHandler("Control Deactivation", "CoopLand_CtrlOff", 0);
		SetEventHandler("CoopLand_ReEquip", "CoopLand_ReEquip", 0);
		SetEventHandler("CoopLand_HostBlow", "CoopLand_HostBlow", 0);
		SetEventHandler("Location_Character_EndAction", "CoopLand_EndAction", 0);		// s49i
		SetEventHandler("Location_CharacterAttack", "CoopLand_OnAttack", 0);		// s49j: the blows of the host on an officer
		SetEventHandler("Location_CharacterFire", "CoopLand_OnFire", 0);
		SetEventHandler("evntBLI_Update", "CoopLand_HudEvent", 0);		// s49m: after the update of the icons by the game
		SetEventHandler("BI_LaunchCommand", "CoopLand_RevLaunch", 0);		// s50d
		SetEventHandler("BI_FastCommand", "CoopLand_FastCmd", 0);		// s50k: the quick action of the icon of the potion
		SetEventHandler("CoopLand_HostReactChk", "CoopLand_HostReactChk", 0);		// s50l
		SetEventHandler("CoopLand_HostReactEnd", "CoopLand_HostReactEnd", 0);		// s50l
		SetEventHandler("ChrFgtActApply", "CoopLand_HostFgtAct", 0);		// s50n: the swings of the host that the game applies
	}
	if (!CoopLand_HostReady())
	{
		if (CoopLand_RevWait(iNow)) { return; }		// s50d: the host gets up (his location is loaded again): no end for the players
		if (CoopLand_IsOn()) { CoopLand_End(); }
		CoopLand_EndResend(iNow);		// s49j
		return;
	}
	string sLoc = pchar.location;
	bool bNew = false;
	if (!CoopLand_IsOn()) { bNew = true; }
	if (!bNew) { if (CoopLandH.Loc != sLoc) { bNew = true; } }
	if (bNew) { CoopLand_Begin(sLoc); }
	CoopLand_HostAliveTick();		// s50j
	CoopLand_HostDefTick(iNow);		// s50l: the block / the dodge of the host of the last moments (CoopLand_HostDefence)
	CoopLand_HostDuelTick(iNow);		// s50m: every hit reaction of the host with the friendly fire (NetDuel)
	CoopLand_HostLockTick(iNow);		// s50m: his fight controls wait while his reaction lasts
	if (bCoopRevLoad) { CoopLand_RevLoaded(); }		// s50d
	CoopLand_RevUiTick(iNow);		// s50d: "Воскресить" in the command menu near the body of a player
	CoopLand_HostDeadTick();		// s50g

	for (i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopLand_IsMember(i)) { continue; }
		if (CoopLand_InGen(i)) { continue; }
		if (CheckAttribute(&NSClients[i], "Coop.Solo")) { continue; }		// s70
		CoopLand_SendStart(i);
	}

	// s49j: the location of the host again every 2 s (not guaranteed): the guaranteed one was lost once (the client stayed in
	// the town with the NPC of the jungle). The client takes a location that it has already as nothing new
	if (iNow - iCoopLandReAt >= 2000 || iNow < iCoopLandReAt)
	{
		iCoopLandReAt = iNow;
		for (i=0; i<COOP_MAXCLIENTS; i++)
		{
			if (!CoopLand_InGen(i)) { continue; }
			CoopLand_LandMsgTo(i, false);
		}
	}

	// s49g: the host has put on another skin (Esc menu) or taken another blade / gun: the puppets of the clients get it
	if (CoopLandH.Model != pchar.model)
	{
		CoopLandH.Model = pchar.model;
		for (i=0; i<COOP_MAXCLIENTS; i++)
		{
			if (!CoopLand_InGen(i)) { continue; }
			CoopLand_SendLandMsg(i);
		}
		Trace("COOP s49g: the host wears " + pchar.model + ": the clients make his puppet anew");
	}
	// s87: the alarm of the host (the battle music) goes to the players at once
	int iAlNow = CoopLand_AlarmNow();
	int iAlWas = -1;
	if (CheckAttribute(&CoopLandH, "Alarm")) { iAlWas = sti(CoopLandH.Alarm); }
	if (iAlNow != iAlWas)
	{
		CoopLandH.Alarm = iAlNow;
		for (i=0; i<COOP_MAXCLIENTS; i++)
		{
			if (!CoopLand_InGen(i)) { continue; }
			CoopLand_SendAdmV(i, CH_LANDADM_ALARM, iAlNow, true);
		}
	}
	string sLoKey = CoopLand_HostLoKey();
	if (CoopLandH.LoKey != sLoKey)
	{
		CoopLandH.LoKey = sLoKey;
		CoopLand_SendHostLoadout(DST_ALL);
	}

	CoopLand_OfficersTick(iNow);
	// s49m: the players in the free icons of the HUD (the slots of the boarders are the boarders of the host)
	if (iNow - iCoopHudAt >= 250 || iNow < iCoopHudAt) { iCoopHudAt = iNow; CoopLand_HudFill(true); }
	else { CoopLand_HudFill(false); }
	if (iNow - iCoopLandStateAt >= CH_STATE_MS || iNow < iCoopLandStateAt) { CoopLand_SendHostState(iNow); }
	CoopLand_SendHostAnim(iNow);
	CoopLand_HostBlowCheck();		// s49g: "Урон от своих"
	// s49k: a new NPC (a quest one walks up to the host) goes to the clients at once, not with the next list (3 s)
	if (iNow - iCoopNpcQuickAt >= 500 || iNow < iCoopNpcQuickAt)
	{
		iCoopNpcQuickAt = iNow;
		iCoopNpcAdded = 0;
		CoopLand_NpcScan();
		if (iCoopNpcAdded > 0)
		{
			iCoopNpcListAt = iNow;
			CoopLand_NpcSendList();
			CoopLand_NpcSendStates(true);
			iCoopNpcStateAt = iNow;
		}
	}
	if (iNow - iCoopNpcListAt >= CH_NPC_LIST_MS || iNow < iCoopNpcListAt)
	{
		iCoopNpcListAt = iNow;
		CoopLand_NpcSendList();
		CoopLand_NpcSendStates(true);
		iCoopNpcStateAt = iNow;
	}
	if (iNow - iCoopNpcStateAt >= CH_NPC_STATE_MS || iNow < iCoopNpcStateAt)
	{
		iCoopNpcStateAt = iNow;
		CoopLand_NpcSendStates(false);
	}
}

// a new location of the host: a new set (the clients load it)
void CoopLand_Begin(string sLoc)
{
	int iGen = CoopLand_Gen() + 1;
	if (iGen > 60000) { iGen = 1; }
	CoopLandH.Gen = iGen;
	CoopLandH.Loc = sLoc;
	CoopLandH.On = true;
	CoopLandH.Model = pchar.model;
	CoopLandH.LoKey = CoopLand_HostLoKey();
	sCoopHostBlowAnim = "";
	CoopLand_HostFightOff();		// s50m: a new location, nothing locked
	DeleteAttribute(&CoopLandH, "Npc");
	CoopLandH.Npc.num = 0;
	iCoopLandStateAt = 0;
	iCoopLandAnimAt = 0;
	iCoopNpcListAt = 0;
	iCoopNpcStateAt = 0;
	iCoopAnimFS = -1;
	sCoopAnim0 = "";
	iCoopHostLAt = 0;
	bCoopNpcFullLog = false;		// s49k
	CoopLand_TimeReset();		// s49m: x1 in every new location
	CoopAdm_AllOff();		// s49n: the noclip / freecam of the host
	// the officers walk with the host again until their players have loaded the location (the game puts them there)
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopLand_IsMember(i)) { continue; }
		CoopLand_OffRelease(i, false);
		NSClients[i].Coop.Loaded = -1;
		NSClients[i].Coop.Dead = -1;
		DeleteAttribute(&NSClients[i], "Coop.TpAt");
		DeleteAttribute(&NSClients[i], "Coop.NoTp");		// s70
	}
	CoopLand_StayGo(sLoc);		// s90: the players who stayed in the last location of the host (the checkbox)
	CoopSolo_HostIn(sLoc);		// s70: the host comes into the own location of a player
	Trace("COOP s49f: land " + sLoc + ", set " + iGen);
}

// the host has left the location for the sea / the map
void CoopLand_End()
{
	CoopLandH.On = false;
	CoopLand_RevIcon(false);		// s50k
	CoopLand_HostFightOff();		// s50m: the controls free, NetDuel off
	CoopLand_TimeReset();		// s49m
	CoopAdm_AllOff();		// s49n
	int i;
	for (i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopLand_IsMember(i)) { continue; }
		CoopLand_OffRelease(i, false);
		if (!CheckAttribute(&NSClients[i], "Coop.LandGen")) { continue; }
		if (sti(NSClients[i].Coop.LandGen) <= 0) { continue; }
		bool bStayMark = CoopLand_StayMark(i);		// s90: before the LandGen goes (he stood in the location of the host)
		NSClients[i].Coop.LandGen = 0;
		if (bStayMark) { continue; }
		int iSMsg = NMCreate();
		NMAddByte(iSMsg, CH_NC_COOP);
		NMAddByte(iSMsg, CH_NSC_COOP_LANDEND);
		NetServer_SendMessage(i, iSMsg, true);
		NMDelete(iSMsg);
	}
	Trace("COOP s49f: land end (sea / map)");
}

// a player leaves the game: his officer goes out of the location, his things of the net loadout go
void CoopLand_Leave(int wID)
{
	CoopLand_OffRelease(wID, true);
	if (wID >= 0 && wID < COOP_MAXCLIENTS)
	{
		if (CheckAttribute(&NSClients[wID], "Coop.Char"))
		{
			int iChar = sti(NSClients[wID].Coop.Char);
			if (iChar >= 0 && iChar < TOTAL_CHARACTERS) { CoopLand_OffUndress(&Characters[iChar]); }
		}
	}
	if (wID >= 0 && wID < COOP_MAXCLIENTS) { DeleteAttribute(&NSClients[wID], "Coop.LandGen"); }
	if (wID >= 0 && wID < COOP_MAXCLIENTS) { DeleteAttribute(&NSClients[wID], "Coop.Solo"); DeleteAttribute(&NSClients[wID], "Coop.NoTp"); }		// s70
	if (wID >= 0 && wID < COOP_MAXCLIENTS) { DeleteAttribute(&NSClients[wID], "Coop.Stay"); }		// s90
	CoopSea_Leave(wID);		// s50
}

// ------------------------------------------------------------------------------------------------
// the start of a client: the location, the clock, the skin of the host, the loadouts
// ------------------------------------------------------------------------------------------------
void CoopLand_SendStart(int wID)
{
	int i;
	NSClients[wID].Coop.LandGen = CoopLand_Gen();
	NSClients[wID].Coop.Loaded = -1;
	NSClients[wID].Coop.Dead = -1;
	int iSMsg = CoopLand_SendLandMsg(wID);
	CoopHost_SendFF(wID);		// s49g: the damage between the friends
	CoopLand_SendHostLoadout(wID);
	for (i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (i == wID) { continue; }
		if (!CoopLand_IsMember(i)) { continue; }
		if (!CheckAttribute(&NSClients[i], "Coop.Lo.Blade")) { continue; }
		iSMsg = CoopLand_LoMsg(i);
		NetServer_SendMessage(wID, iSMsg, true);
		NMDelete(iSMsg);
	}
	Trace("COOP s49f: " + NSClients[wID].NickName + " goes to " + CoopLandH.Loc);
}

// the location, the clock and the skin of the host (s49g: sent again when he puts on another skin: the client stays, his
// puppet is made anew)
int CoopLand_SendLandMsg(int wID)
{
	CoopLand_LandMsgTo(wID, true);
	return 0;
}

// s49j: bGar false: the location again (CoopLand_Frame)
void CoopLand_LandMsgTo(int wID, bool bGar)
{
	int iHour = 12;
	int iMin = 0;
	if (CheckAttribute(&worldMap, "date.hour")) { iHour = sti(worldMap.date.hour); }
	if (CheckAttribute(&worldMap, "date.min")) { iMin = sti(worldMap.date.min); }
	string sAni = "man";
	if (CheckAttribute(pchar, "model.animation")) { sAni = pchar.model.animation; }
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_COOP);
	NMAddByte(iSMsg, CH_NSC_COOP_LAND);
	NMAddString(iSMsg, CoopLandH.Loc, 32);
	NMAddByte(iSMsg, iHour);
	NMAddByte(iSMsg, iMin);
	NMAddString(iSMsg, GetFullName(pchar), 32);
	NMAddString(iSMsg, pchar.model, 24);
	NMAddString(iSMsg, sAni, 16);
	NMAddWord(iSMsg, CoopLand_Gen());
	NetServer_SendMessage(wID, iSMsg, bGar);
	NMDelete(iSMsg);
	// s49n: the weather of the host with it (the officers have the same one: CoopAdm_Env)
	if (iCurWeatherNum >= 0 && iCurWeatherNum < 256) { CoopLand_SendAdmV(wID, CH_LANDADM_WEATHER, iCurWeatherNum, bGar); }
	CoopLand_SendAdmV(wID, CH_LANDADM_ALARM, CoopLand_AlarmNow(), bGar);		// s87: the battle music of the host
	CoopRain_SendTo(wID, bGar);		// s52: and his rain (every 2 s with the location)
	// s50f: the boat of single player at the shore where the ship of the host lies (locations_loader.c LocLoadShips)
	int iBoat = 0;
	if (CheckAttribute(pchar, "location.from_sea"))
	{
		if (pchar.location.from_sea == CoopLandH.Loc)
		{
			if (sti(pchar.Ship.Type) != SHIP_NOTUSED) { iBoat = 1 + sti(pchar.nation); }
		}
	}
	if (iBoat < 0 || iBoat > 200) { iBoat = 0; }
	CoopLand_SendAdmV(wID, CH_LANDADM_BOAT, iBoat, bGar);
}

// s87: the alarm of the host: 1 = the battle music plays
int CoopLand_AlarmNow()
{
	if (LAi_grp_alarmactive) { return 1; }
	return 0;
}

// the blade and the gun of the host (a change goes to the clients)
string CoopLand_HostLoKey()
{
	string sK = "";
	if (CheckAttribute(pchar, "equip.blade")) { sK = pchar.equip.blade; }
	sK = sK + "|";
	if (CheckAttribute(pchar, "equip.gun")) { sK = sK + pchar.equip.gun; }
	return sK;
}

// the loadout of the puppet of the host: his blade and his gun (the format of NSC_LAND_LOADOUT_R)
void CoopLand_SendHostLoadout(int wTo)
{
	int i;
	string sBlade = "";
	string sGun = "";
	if (CheckAttribute(pchar, "equip.blade")) { sBlade = CoopLand_BaseItem(pchar.equip.blade); }
	if (CheckAttribute(pchar, "equip.gun")) { sGun = CoopLand_BaseItem(pchar.equip.gun); }
	int iLvl = sti(pchar.rank);
	if (iLvl > 50) { iLvl = 50; }
	if (iLvl < 1) { iLvl = 1; }
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_LAND);
	NMAddByte(iSMsg, CH_LAND_LOADOUT_R);
	NMAddClientID(iSMsg, CH_HOST_ID);
	NMAddString(iSMsg, sBlade, 24);
	NMAddString(iSMsg, sGun, 24);
	NMAddByte(iSMsg, iLvl);
	for (i=0; i<7; i++) { NMAddByte(iSMsg, 5); }
	for (i=0; i<5; i++) { NMAddByte(iSMsg, 0); }
	for (i=0; i<CH_LAND_PERKS; i++) { NMAddByte(iSMsg, 0); }
	NMAddByte(iSMsg, 0);
	NMAddString(iSMsg, "", 12);
	if (wTo == DST_ALL) { CoopLand_SendOthers(DST_INVALID, iSMsg, true); }
	else { NetServer_SendMessage(wTo, iSMsg, true); }
	NMDelete(iSMsg);
}

// the loadout of an officer kept by the host (NSC_LAND_LOADOUT of his player) as NSC_LAND_LOADOUT_R
int CoopLand_LoMsg(int wID)
{
	int i;
	string sK;
	aref lo;
	makearef(lo, NSClients[wID].Coop.Lo);
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_LAND);
	NMAddByte(iSMsg, CH_LAND_LOADOUT_R);
	NMAddClientID(iSMsg, wID);
	NMAddString(iSMsg, lo.Blade, 24);
	NMAddString(iSMsg, lo.Gun, 24);
	NMAddByte(iSMsg, sti(lo.Level));
	for (i=0; i<7; i++) { sK = "s" + i; NMAddByte(iSMsg, sti(lo.SP.(sK))); }
	for (i=0; i<5; i++) { sK = "k" + i; NMAddByte(iSMsg, sti(lo.Sk.(sK))); }
	for (i=0; i<CH_LAND_PERKS; i++) { sK = "p" + i; NMAddByte(iSMsg, sti(lo.Perk.(sK))); }
	NMAddByte(iSMsg, sti(lo.Poison));
	NMAddString(iSMsg, lo.Armor, 12);
	return iSMsg;
}

void CoopLand_ReadLo(int iMsg, int wID)
{
	int i;
	string sK;
	DeleteAttribute(&NSClients[wID], "Coop.Lo");
	NSClients[wID].Coop.Lo = "";
	aref lo;
	makearef(lo, NSClients[wID].Coop.Lo);
	lo.Blade = NMGetString(iMsg);
	lo.Gun = NMGetString(iMsg);
	lo.Level = NMGetByte(iMsg);
	for (i=0; i<7; i++) { sK = "s" + i; lo.SP.(sK) = NMGetByte(iMsg); }
	for (i=0; i<5; i++) { sK = "k" + i; lo.Sk.(sK) = NMGetByte(iMsg); }
	for (i=0; i<CH_LAND_PERKS; i++) { sK = "p" + i; lo.Perk.(sK) = NMGetByte(iMsg); }
	lo.Poison = NMGetByte(iMsg);
	lo.Armor = NMGetString(iMsg);
}

// ------------------------------------------------------------------------------------------------
// the host as the puppet CH_HOST_ID
// ------------------------------------------------------------------------------------------------
string CoopLand_GetAnim(ref chr, int iPlayer)
{
	string sAct = "";
	int iOk = SendMessage(chr, "lsle", MSG_CHARACTER_EX_MSG, "GetAnim", iPlayer, &sAct);
	if (iOk == 0) { return ""; }
	if (strlen(sAct) > 23) { return ""; }
	return sAct;
}

// s49g: the keys of the host (Control Activation / Deactivation, the same names as net\Land.c NetLand_CtrlOn)
void CoopLand_CtrlOn()
{
	string sCtl = GetEventData();
	if (sCtl == "ChrAction") { CoopLand_RevAct("key"); }		// s50g: the door command of the menu sends it too
	if (sCtl == "ChrForward") { bCoopKFwd = true; }
	if (sCtl == "ChrBackward") { bCoopKBack = true; }
	if (sCtl == "ChrStrafeLeft") { bCoopKLeft = true; }
	if (sCtl == "ChrStrafeRight") { bCoopKRight = true; }
}

void CoopLand_CtrlOff()
{
	string sCtl = GetEventData();
	if (sCtl == "ChrForward") { bCoopKFwd = false; }
	if (sCtl == "ChrBackward") { bCoopKBack = false; }
	if (sCtl == "ChrStrafeLeft") { bCoopKLeft = false; }
	if (sCtl == "ChrStrafeRight") { bCoopKRight = false; }
}

void CoopLand_KeysOff()
{
	bCoopKFwd = false;
	bCoopKBack = false;
	bCoopKLeft = false;
	bCoopKRight = false;
}

// the state of the host as the client of a duel sends his own one (net\Land.c NetLand_Tick): the flags of the fight, the block,
// the run, the keys W / S, the animation of the hero (64) and his fight state (128); on W / S with A / D the game turns his
// model along the way while his "ay" stays with the camera: the angle of the model is sent (the puppet ran straight)
void CoopLand_SendHostState(int iNow)
{
	float fX = 0.0;
	float fY = 0.0;
	float fZ = 0.0;
	float fAy = 0.0;
	if (GetCharacterPos(pchar, &fX, &fY, &fZ)) { GetCharacterAy(pchar, &fAy); }
	else { fX = fCoopHostAX; fY = fCoopHostAY; fZ = fCoopHostAZ; fAy = fCoopHostAAy; }		// s50j: a dead host: where he fell
	float fVX = 0.0;
	float fVZ = 0.0;
	int iDt = iNow - iCoopHostLAt;
	if (iCoopHostLAt > 0 && iDt > 20 && iDt < 1000)
	{
		fVX = (fX - fCoopHostLX) * 1000.0 / makefloat(iDt);
		fVZ = (fZ - fCoopHostLZ) * 1000.0 / makefloat(iDt);
	}
	fCoopHostLX = fX;
	fCoopHostLZ = fZ;
	iCoopHostLAt = iNow;
	iCoopLandStateAt = iNow;
	if (sti(InterfaceStates.Launched)) { CoopLand_KeysOff(); }		// a window: the release of a key does not come
	float fSp = sqrt(fVX * fVX + fVZ * fVZ);
	if (fSp > 12.0) { fVX = 0.0; fVZ = 0.0; fSp = 0.0; }		// a teleport, not a run
	fCoopHostSpEMA = fCoopHostSpEMA * 0.6 + fSp * 0.4;
	int iPk = SendMessage(pchar, "ls", MSG_CHARACTER_EX_MSG, "GetFightState");
	int iFSt = iPk - (iPk / 256) * 256;
	if (iPk != 0) { if (iFSt >= 1 && iFSt <= 16) { fVX = 0.0; fVZ = 0.0; } }		// the lunge of a blow is no run
	float fSendAy = fAy;
	bool bSideK = false;
	bool bFBK = false;
	if (bCoopKLeft || bCoopKRight) { bSideK = true; }
	if (bCoopKFwd || bCoopKBack) { bFBK = true; }
	if (bSideK && bFBK)
	{
		int iCombo = 0;
		if (bCoopKRight) { iCombo = 1; }
		if (bCoopKBack && !bCoopKFwd) { iCombo = iCombo + 2; }
		if (iCombo == 1 || iCombo == 2) { fSendAy = fAy + CH_FACE_OFF; }
		else { fSendAy = fAy - CH_FACE_OFF; }
	}
	int iFl = 64;		// the animation goes by CH_LAND_ANIM_R
	if (SendMessage(pchar, "ls", MSG_CHARACTER_EX_MSG, "IsFightMode") != 0) { iFl = iFl + 1; }
	if (LAi_IsDead(pchar)) { iFl = iFl + 2; }
	if (iPk != 0) { if (iFSt == 13 || iFSt == 14) { iFl = iFl + 4; } }
	if (fCoopHostSpEMA > CH_RUN_SPEED) { iFl = iFl + 8; }
	if (bCoopKFwd) { iFl = iFl + 16; }
	if (bCoopKBack) { iFl = iFl + 32; }
	if (iPk != 0) { iFl = iFl + 128; }
	int iHP = makeint(LAi_GetCharacterHP(pchar) + 0.5);
	int iHPMax = makeint(LAi_GetCharacterMaxHP(pchar) + 0.5);
	if (iHP < 0) { iHP = 0; }
	if (iHPMax < 1) { iHPMax = 1; }
	int iEn = 0;
	if (CheckAttribute(pchar, "chr_ai.energy")) { iEn = makeint(stf(pchar.chr_ai.energy) + 0.5); }
	int iEnMax = makeint(LAi_GetCharacterMaxEnergy(pchar) + 0.5);
	if (iEnMax < 1) { iEnMax = 1; }

	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_LAND);
	NMAddByte(iSMsg, CH_LAND_STATE_R);
	NMAddClientID(iSMsg, CH_HOST_ID);
	NMAddFloat(iSMsg, fX);
	NMAddFloat(iSMsg, fY);
	NMAddFloat(iSMsg, fZ);
	NMAddFloat(iSMsg, fSendAy);
	NMAddByte(iSMsg, iFl);
	NMAddWord(iSMsg, iHP);
	NMAddWord(iSMsg, iHPMax);
	NMAddFloat(iSMsg, fVX);
	NMAddFloat(iSMsg, fVZ);
	NMAddWord(iSMsg, iEn);
	NMAddWord(iSMsg, iEnMax);
	CoopLand_SendOthers(DST_INVALID, iSMsg, false);
	NMDelete(iSMsg);
}

void CoopLand_SendHostAnim(int iNow)
{
	string sA0 = CoopLand_GetAnim(pchar, 0);
	string sA1 = CoopLand_GetAnim(pchar, 1);
	string sA2 = CoopLand_GetAnim(pchar, 2);
	int iPk = SendMessage(pchar, "ls", MSG_CHARACTER_EX_MSG, "GetFightState");
	int iFS = iPk - (iPk / 256) * 256;
	bool bCh = false;
	if (sA0 != sCoopAnim0 || sA1 != sCoopAnim1 || sA2 != sCoopAnim2) { bCh = true; }
	if (iFS != iCoopAnimFS) { bCh = true; }
	CoopLand_HostBlowCount(sA0, sA2, iFS, iNow);		// s49l
	if (iCoopHostBlowV != iCoopHostBlowSent) { bCh = true; }
	int iSince = iNow - iCoopLandAnimAt;
	if (!bCh && iSince >= 0 && iSince < CH_ANIM_MS) { return; }
	sCoopAnim0 = sA0;
	sCoopAnim1 = sA1;
	sCoopAnim2 = sA2;
	iCoopAnimFS = iFS;
	iCoopLandAnimAt = iNow;
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_LAND);
	NMAddByte(iSMsg, CH_LAND_ANIM_R);
	NMAddClientID(iSMsg, CH_HOST_ID);
	NMAddString(iSMsg, sA0, 24);
	NMAddString(iSMsg, sA1, 24);
	NMAddString(iSMsg, sA2, 24);
	NMAddByte(iSMsg, iFS);
	NMAddByte(iSMsg, iCoopHostBlowV);		// s49l: the number of the blow
	iCoopHostBlowSent = iCoopHostBlowV;
	NMAddByte(iSMsg, 0);
	NMAddByte(iSMsg, 0);
	CoopLand_SendOthers(DST_INVALID, iSMsg, false);
	NMDelete(iSMsg);
}

// ------------------------------------------------------------------------------------------------
// NC_LAND of a client (CoopHost_OnNetMessage). The server takes one message of a packet: the fields of the message are read
// ------------------------------------------------------------------------------------------------
void CoopLand_OnLand(int wID, int iMsg)
{
	int iSMsg;
	float fX, fY, fZ, fAy, fVX, fVZ;
	int iFl, iHP, iHPMax, iEn, iEnMax, iAct, iSeq, wKiller, iVar, iGen, k, iD, iKind;
	string sA0, sA1, sA2;
	int iFS, iFB, iAckF, iAckS, wVic, iDmg, iDmgB, iView, iHKind, iHSeq;
	int iSub = NMGetByte(iMsg);
	bool bSoloP = false;		// s71: a player in a location of his own: his packets go only to the players there
	if (!CoopLand_InGen(wID))
	{
		if (!CoopSolo_Is(wID)) { return; }
		bSoloP = true;
	}
	switch (iSub)
	{
		case CH_LAND_HIT:		// s49g: a blow of a player on the host or on another officer (only with "Урон от своих")
			wVic = NMGetClientID(iMsg);
			iDmg = NMGetWord(iMsg);
			iDmgB = NMGetWord(iMsg);
			iView = NMGetWord(iMsg);
			iHKind = NMGetByte(iMsg);
			iHSeq = NMGetByte(iMsg);
			if (!bSoloP) { CoopLand_OnFriendHit(wID, wVic, iDmg, iDmgB, iView, iHKind, iHSeq); }
			else { if (CoopSolo_Peer(wID, wVic)) { CoopLand_OnFriendHit(wID, wVic, iDmg, iDmgB, iView, iHKind, iHSeq); } }		// s72
		break;

		case CH_LAND_STATE:
			fX = NMGetFloat(iMsg);
			fY = NMGetFloat(iMsg);
			fZ = NMGetFloat(iMsg);
			fAy = NMGetFloat(iMsg);
			iFl = NMGetByte(iMsg);
			iHP = NMGetWord(iMsg);
			iHPMax = NMGetWord(iMsg);
			fVX = NMGetFloat(iMsg);
			fVZ = NMGetFloat(iMsg);
			iEn = NMGetWord(iMsg);
			iEnMax = NMGetWord(iMsg);
			iSMsg = NMCreate();
			NMAddByte(iSMsg, CH_NC_LAND);
			NMAddByte(iSMsg, CH_LAND_STATE_R);
			NMAddClientID(iSMsg, wID);
			NMAddFloat(iSMsg, fX);
			NMAddFloat(iSMsg, fY);
			NMAddFloat(iSMsg, fZ);
			NMAddFloat(iSMsg, fAy);
			NMAddByte(iSMsg, iFl);
			NMAddWord(iSMsg, iHP);
			NMAddWord(iSMsg, iHPMax);
			NMAddFloat(iSMsg, fVX);
			NMAddFloat(iSMsg, fVZ);
			NMAddWord(iSMsg, iEn);
			NMAddWord(iSMsg, iEnMax);
			CoopLand_SendOthers(wID, iSMsg, false);
			NMDelete(iSMsg);
			if (!bSoloP)
			{
				CoopLand_OffState(wID, fX, fY, fZ, fAy, iFl, iHP, iHPMax, fVX, fVZ);
				CoopLand_OffEnergy(wID, iEn, iEnMax);		// s49l
			}
		break;

		case CH_LAND_ANIM:
			sA0 = NMGetString(iMsg);
			sA1 = NMGetString(iMsg);
			sA2 = NMGetString(iMsg);
			iFS = NMGetByte(iMsg);
			iFB = NMGetByte(iMsg);
			iAckF = NMGetByte(iMsg);
			iAckS = NMGetByte(iMsg);
			iSMsg = NMCreate();
			NMAddByte(iSMsg, CH_NC_LAND);
			NMAddByte(iSMsg, CH_LAND_ANIM_R);
			NMAddClientID(iSMsg, wID);
			NMAddString(iSMsg, sA0, 24);
			NMAddString(iSMsg, sA1, 24);
			NMAddString(iSMsg, sA2, 24);
			NMAddByte(iSMsg, iFS);
			NMAddByte(iSMsg, iFB);
			NMAddByte(iSMsg, iAckF);
			NMAddByte(iSMsg, iAckS);
			CoopLand_SendOthers(wID, iSMsg, false);
			NMDelete(iSMsg);
			// s49g: the action that the game plays (player 2, a blow, a shot) or the body (player 0), as the puppets of net\Land.c do
			if (!bSoloP) { CoopLand_OffAnimIn(wID, sA0, sA2, iFS, iFB); }		// s49h; s50n: the number of the swing of the player
		break;

		case CH_LAND_ACT:
			iAct = NMGetByte(iMsg);
			iSeq = NMGetByte(iMsg);
			iSMsg = NMCreate();
			NMAddByte(iSMsg, CH_NC_LAND);
			NMAddByte(iSMsg, CH_LAND_ACT_R);
			NMAddClientID(iSMsg, wID);
			NMAddByte(iSMsg, iAct);
			NMAddByte(iSMsg, iSeq);
			CoopLand_SendOthers(wID, iSMsg, false);
			NMDelete(iSMsg);
		break;

		case CH_LAND_DEAD:
			wKiller = NMGetClientID(iMsg);
			iVar = NMGetByte(iMsg);
			iSMsg = NMCreate();
			NMAddByte(iSMsg, CH_NC_LAND);
			NMAddByte(iSMsg, CH_LAND_DEAD_R);
			NMAddClientID(iSMsg, wID);
			NMAddClientID(iSMsg, DST_INVALID);
			NMAddWord(iSMsg, 0);
			NMAddByte(iSMsg, iVar);
			CoopLand_SendOthers(wID, iSMsg, true);
			NMDelete(iSMsg);
			if (!bSoloP) { CoopLand_OffDead(wID, iVar); }
			else { CoopSolo_Died(wID); }		// s72
		break;

		case CH_LAND_BOTEVT:		// s50d: a player gets a dead friend up (his potion is gone on his side)
			wVic = NMGetClientID(iMsg);
			k = NMGetClientID(iMsg);
			iKind = NMGetByte(iMsg);
			if (iKind == CH_BOTEVT_REVIVE)
			{
				if (!bSoloP) { CoopLand_RevByPlayer(wID, wVic); }
				else { CoopSolo_Revive(wID, wVic); }		// s72
			}
		break;

		case CH_LAND_LOADOUT:
			CoopLand_ReadLo(iMsg, wID);
			iSMsg = CoopLand_LoMsg(wID);
			CoopLand_SendOthers(wID, iSMsg, true);
			NMDelete(iSMsg);
			if (!bSoloP) { CoopLand_OffDress(wID); }		// s49g: his officer has his blade / musket on the host too
		break;

		case CH_LAND_HITRES:		// s49s: the blow of an NPC went into the dodge / the feint of the player
			wVic = NMGetClientID(iMsg);
			iKind = NMGetByte(iMsg);
			// s49t: the client id is a byte (DST_INVALID of the client comes as 254): any id out of the players is the NPC
			// s50l: what became of a blow / a shot of the host on the screen of the player (he answers him as the attacker of a duel)
			if (wVic == CH_HOST_ID) { if (!bSoloP) { CoopLand_HostHitRes(wID, iKind); } }
			else
			{
				if (wVic < 0 || wVic >= COOP_MAXCLIENTS) { if (!bSoloP) { CoopLand_NpcDodged(wID, iKind, wVic); } }
			}
		break;

		case CH_LAND_NPCDMG:
			iGen = NMGetWord(iMsg);
			k = NMGetByte(iMsg);
			iD = NMGetWord(iMsg);
			iKind = NMGetByte(iMsg);
			if (!bSoloP) { CoopLand_NpcTakeHit(wID, iGen, k, iD, iKind); }
			else { CoopSolo_NpcDmg(wID, iGen, k, iD, iKind); }		// s73: to the leader of his own location
		break;

		case CH_LAND_NPCLIST:		// s73: the NPC of the leader of an own location to the others there
			if (bSoloP) { CoopSolo_RelayNpc(wID, iSub, iMsg); }
		break;

		case CH_LAND_NPCSTATE:
			if (bSoloP) { CoopSolo_RelayNpc(wID, iSub, iMsg); }
		break;

		case CH_LAND_NPCHITP:		// s73: an NPC of the leader hits another player there
			wVic = NMGetClientID(iMsg);
			iDmg = NMGetWord(iMsg);
			iDmgB = NMGetWord(iMsg);
			iView = NMGetWord(iMsg);
			iKind = NMGetByte(iMsg);
			if (bSoloP) { CoopSolo_NpcHitP(wID, wVic, iDmg, iDmgB, iView, iKind); }
		break;
		// the hits between the players (friends: no damage), the bots, the numbers of the damage: nothing here
	}
}

// ------------------------------------------------------------------------------------------------
// the officer of a player on the host
// ------------------------------------------------------------------------------------------------
int CoopLand_OffChr(int wID)
{
	if (!CoopLand_IsMember(wID)) { return -1; }
	int iChar = sti(NSClients[wID].Coop.Char);
	if (iChar < 0 || iChar >= TOTAL_CHARACTERS) { return -1; }
	return iChar;
}

// the first state of a player in this location: he is there. He goes to the host, his officer is driven by his packets
void CoopLand_OffTake(int wID)
{
	NSClients[wID].Coop.Loaded = CoopLand_Gen();
	if (CheckAttribute(&NSClients[wID], "Coop.NoTp")) { DeleteAttribute(&NSClients[wID], "Coop.NoTp"); }		// s70: he came back through a door: he stays there
	else
	{
		CoopLand_SendTp(wID);
		// once more a bit later: the puppet of the host may not have its place on the client yet
		NSClients[wID].Coop.TpAt = Net_GetTickCount() + 1500;
	}

	int iChar = CoopLand_OffChr(wID);
	if (iChar < 0) { return; }
	ref ch = &Characters[iChar];
	DeleteAttribute(ch, "CoopBlkOn");		// s49q: the hold table of the game is new in a new location
	bool bPutOff = false;
	if (!IsEntity(ch)) { bPutOff = true; }
	else
	{
		// s58: the captain of a companion ship came from the sea with the host: an entity of no location here (the host did not
		// see him in the town, the tavern then was right)
		string sWasLoc = "";
		if (CheckAttribute(ch, "location")) { sWasLoc = ch.location; }
		if (sWasLoc != pchar.location)
		{
			bPutOff = true;
			Trace("COOP s58: the officer " + ch.id + " is an entity of <" + sWasLoc + ">, not of " + pchar.location + ": he is put here");
		}
	}
	if (bPutOff)
	{
		// s49o: a cabin / a hold has no goto locators (rld only)
		string sGrpT = "goto";
		string sLoc = LAi_FindNearestFreeLocator2Pchar("goto");
		if (sLoc == "") { sGrpT = "reload"; sLoc = LAi_FindNearestFreeLocator2Pchar("reload"); }
		if (sLoc == "") { sGrpT = "rld"; sLoc = LAi_FindNearestFreeLocator2Pchar("rld"); }
		if (sLoc != "") { ChangeCharacterAddressGroup(ch, pchar.location, sGrpT, sLoc); }
		Trace("COOP s49o: the officer " + ch.id + " is put into " + pchar.location + " at " + sGrpT + " " + sLoc);
	}
	if (!CheckAttribute(ch, "CoopDrv"))
	{
		ch.CoopDrv = 1;
		ch.CoopHPHad = LAi_GetCharacterHP(ch);
		ch.CoopHPMaxHad = LAi_GetCharacterMaxHP(ch);
	}
	// s49g: no AI of its own (Loc_ai\LAi_events.c: the blade and the pistol can be drawn by an actor, like the puppet of a
	// bot of a duel); before the actor type: LAi_actor.c makes a musketeer of a "mushketer" without isMusketer.weapon
	ch.NetLandBotPup = 1;
	DeleteAttribute(ch, "CoopDress.key");
	DeleteAttribute(ch, "CoopBackKey");		// s89: the key of the save matched the new body: nothing was tied on it
	DeleteAttribute(ch, "CoopBeltKey");
	DeleteAttribute(ch, "CoopBeltB");
	DeleteAttribute(ch, "CoopBeltG");
	DeleteAttribute(ch, "CoopNsEndAt");
	DeleteAttribute(ch, "CoopFOnAt");
	DeleteAttribute(ch, "CoopChargeSent");
	CoopLand_OffDress(wID);
	LAi_SetActorType(ch);
	SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "SetFightWOWeapon", false);
	LAi_SetHP(ch, CH_OFF_HPBUF, CH_OFF_HPBUF);
	DeleteAttribute(ch, "CoopAnimPlayed");
	DeleteAttribute(ch, "CoopAnimSeq");		// s49h: the animation of the player is played anew
	DeleteAttribute(ch, "CoopClearAt");
	DeleteAttribute(ch, "CoopAnimCur");		// s49i
	DeleteAttribute(ch, "CoopFightTry");
	ch.CoopHPSet = CH_OFF_HPBUF;
	CoopLand_OffAmmo(ch, true);		// s49k
	Trace("COOP s49f: " + NSClients[wID].NickName + " is in " + CoopLandH.Loc + ", his officer " + ch.id + " follows his packets");
}

// the player goes to the host (the admin teleport of a land duel: net\Land.c NetLand_OnAdmin)
void CoopLand_SendTp(int wID)
{
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_LAND);
	NMAddByte(iSMsg, CH_LAND_ADMIN_R);
	NMAddByte(iSMsg, CH_LAND_ADM_TPTO);
	NMAddClientID(iSMsg, CH_HOST_ID);
	NMAddByte(iSMsg, 0);
	NetServer_SendMessage(wID, iSMsg, true);
	NMDelete(iSMsg);
}

// the officer goes back to the game (a move, the sea, a disconnect): his health is the one of his player
void CoopLand_OffRelease(int wID, bool bOut)
{
	int iChar = CoopLand_OffChr(wID);
	if (iChar < 0)
	{
		if (wID < 0 || wID >= COOP_MAXCLIENTS) { return; }
		if (!CheckAttribute(&NSClients[wID], "Coop.Char")) { return; }
		iChar = sti(NSClients[wID].Coop.Char);
		if (iChar < 0 || iChar >= TOTAL_CHARACTERS) { return; }
	}
	ref ch = &Characters[iChar];
	if (CheckAttribute(ch, "CoopDrv"))
	{
		float fHP = stf(ch.CoopHPHad);
		float fMax = stf(ch.CoopHPMaxHad);
		if (CheckAttribute(ch, "CoopCliHP")) { fHP = stf(ch.CoopCliHP); fMax = stf(ch.CoopCliHPMax); }
		if (fMax < 1.0) { fMax = 1.0; }
		if (fHP < 1.0) { fHP = 1.0; }
		if (fHP > fMax) { fHP = fMax; }
		LAi_SetHP(ch, fHP, fMax);
		DeleteAttribute(ch, "CoopDrv");
		DeleteAttribute(ch, "NetLandBotPup");
		DeleteAttribute(ch, "CoopHPSet");		// s49i: the fight mode is not locked any more
		DeleteAttribute(ch, "CoopRearmAt");		// s49j
		if (CheckAttribute(ch, "CoopImm")) { DeleteAttribute(ch, "CoopImm"); LAi_SetImmortal(ch, false); }		// s49q
		DeleteAttribute(ch, "CoopNpcBlkD");
		DeleteAttribute(ch, "CoopNpcBlkDB");
		DeleteAttribute(ch, "CoopNpcShotD");
		if (CheckAttribute(ch, "CoopBlkOn"))
		{
			DeleteAttribute(ch, "CoopBlkOn");
			if (IsEntity(ch)) { SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "SetBlockHold", 0); }
		}
		if (IsEntity(ch)) { SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "LockFightMode", 0); }
		if (IsEntity(ch)) { LAi_SetOfficerType(ch); }
	}
	DeleteAttribute(ch, "CoopT");
	if (bOut) { if (IsEntity(ch)) { ChangeCharacterAddressGroup(ch, "none", "", ""); } }
}

void CoopLand_OffState(int wID, float fX, float fY, float fZ, float fAy, int iFl, int iHP, int iHPMax, float fVX, float fVZ)
{
	if (!CheckAttribute(&NSClients[wID], "Coop.Loaded")) { NSClients[wID].Coop.Loaded = -1; }
	if (sti(NSClients[wID].Coop.Loaded) != CoopLand_Gen()) { CoopLand_OffTake(wID); }
	int iChar = CoopLand_OffChr(wID);
	if (iChar < 0) { return; }
	ref ch = &Characters[iChar];
	// s49j: a jump of more than 15 m between two packets: he has loaded the location (late) or was put somewhere: to the host
	if (CheckAttribute(ch, "CoopT.x"))
	{
		float fJX = fX - stf(ch.CoopT.x);
		float fJZ = fZ - stf(ch.CoopT.z);
		if (fJX * fJX + fJZ * fJZ > 225.0)
		{
			if (!CheckAttribute(&NSClients[wID], "Coop.TpAt"))
			{
				NSClients[wID].Coop.TpAt = Net_GetTickCount() + 800;
				Trace("COOP s49j: " + NSClients[wID].NickName + " has jumped: he goes to the host");
			}
		}
	}
	ch.CoopT.x = fX;
	ch.CoopT.y = fY;
	ch.CoopT.z = fZ;
	ch.CoopT.ay = fAy;
	ch.CoopT.vx = fVX;
	ch.CoopT.vz = fVZ;
	ch.CoopT.at = Net_GetTickCount();
	ch.CoopT.fight = iFl - (iFl / 2) * 2;
	int iDeadF = (iFl / 2) - (iFl / 4) * 2;
	ch.CoopT.dead = iDeadF;
	ch.CoopT.block = (iFl / 4) - (iFl / 8) * 2;		// s49g
	if (iHPMax > 0)
	{
		ch.CoopCliHP = iHP;
		ch.CoopCliHPMax = iHPMax;
	}
}

// the player has died: his officer lies dead where he fell (s50d: he left the location before) until a friend gets him up
// (CoopLand_Revive) or the location is left (the game brings him with the host into the next one)
void CoopLand_OffDead(int wID, int iVar)
{
	bool bKeptDead = CoopLand_DeadKept(wID);		// s50i: he died in a location before and nobody got him up
	NSClients[wID].Coop.DeadKeep = 1;
	NSClients[wID].Coop.Dead = CoopLand_Gen();
	int iChar = CoopLand_OffChr(wID);
	if (iChar < 0) { return; }
	ref ch = &Characters[iChar];
	ch.CoopCliHP = 1;
	if (IsEntity(ch))
	{
		if (iVar < 1) { iVar = 1; }
		if (CheckAttribute(ch, "CoopBlkOn")) { DeleteAttribute(ch, "CoopBlkOn"); SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "SetBlockHold", 0); }
		NetLand_MushUntie(ch);
		DeleteAttribute(ch, "CoopAnimSeq");
		ch.CoopAnimCur = "";
		NetLand_SetDeathVariant(ch, iVar);
		CharacterPlayAction(ch, "");
		CoopLand_DeadPosKeep(ch);		// s50j: the body tells nothing of its place after the death task
		SetCharacterTask_Dead(ch);
		ch.CoopCorpse = CoopLand_Gen();
		ch.chr_ai.hp = 0.0;		// s50g: the icon of the HUD shows a dead player
	}
	else { CoopLand_OffRelease(wID, true); }
	if (bKeptDead) { Trace("COOP s50i: " + NSClients[wID].NickName + " lies dead in " + CoopLandH.Loc + " too"); return; }
	Log_Info("Кооп: " + NSClients[wID].NickName + " пал в бою. Поднимите его лечебным зельем: подойдите к телу");		// s50l
	Trace("COOP s49f: " + NSClients[wID].NickName + " died in " + CoopLandH.Loc);
}

float CoopLand_FAbs(float f)
{
	if (f < 0.0) { return 0.0 - f; }
	return f;
}

// the officers go where their players are; the health they lost goes to their players
// s87: the musket on the back (mod weapswitch: its models have the locator Mush_Back; it sets InterfaceStates.ModWSw):
// carried and not held. The host ties it on the officers here and tells the players the backs of all (net/Land.c NetLand_CoopBack)
int CoopLand_BackOf(ref ch)
{
	if (!CheckAttribute(&InterfaceStates, "ModWSw")) { return 0; }
	if (CheckAttribute(ch, "model.animation")) { if (ch.model.animation == "mushketer") { return 0; } }
	if (GetCharacterItem(ch, "mushket2x2") > 0) { return 2; }
	if (GetCharacterItem(ch, "mushket") > 0) { return 1; }
	return 0;
}

void CoopLand_BackTie(ref ch, int iV)
{
	if (!IsEntity(ch)) { return; }
	string sAniB = "";
	if (CheckAttribute(ch, "model.animation")) { sAniB = ch.model.animation; }
	string sKeyB = "" + iV + "|" + ch.model + "|" + sAniB + "|" + CoopLand_Gen();
	if (CheckAttribute(ch, "CoopBackKey")) { if (ch.CoopBackKey == sKeyB) { return; } }
	bool bHadB = CheckAttribute(ch, "CoopBackKey");
	ch.CoopBackKey = sKeyB;
	int iMB = GetItemIndex("mushket");
	int iM2B = GetItemIndex("mushket2x2");
	if (bHadB)
	{
		if (iMB >= 0) { SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "UntieItem", 65536 + iMB); }
		if (iM2B >= 0) { SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "UntieItem", 65536 + iM2B); }
	}
	if (iV == 0) { return; }
	int iIB = iMB;
	if (iV == 2) { iIB = iM2B; }
	if (iIB < 0) { return; }
	string sModelB = "mushket";
	if (CheckAttribute(&Items[iIB], "model")) { sModelB = Items[iIB].model; }
	SendMessage(ch, "lslss", MSG_CHARACTER_EX_MSG, "TieItem", 65536 + iIB, sModelB, "Mush_Back");
}

// s88: + the saber and the pistol on the belt of a musket holder ("<blade>|<pistol>", CoopLand_BeltOf); bSelf: also to the
// player of that officer (his own saber on his belt)
void CoopLand_BackSendOne(int wExcept, int wWho, int iV, string sBelt, bool bSelf, int iCh)
{
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_LAND);
	NMAddByte(iSMsg, CH_LAND_ADMIN_R);
	NMAddByte(iSMsg, CH_LANDADM_BACK);
	NMAddClientID(iSMsg, wWho);
	NMAddByte(iSMsg, iV);
	NMAddString(iSMsg, sBelt, 64);
	NMAddByte(iSMsg, iCh);		// s89: the charges of his gun (255: none known)
	CoopLand_SendOthers(wExcept, iSMsg, false);
	if (bSelf && wWho >= 0 && wWho < COOP_MAXCLIENTS) { if (CoopLand_InGen(wWho)) { NetServer_SendMessage(wWho, iSMsg, false); } }
	NMDelete(iSMsg);
}

// s88: what a hero who holds the musket has on the belt: the saber and the pistol (the base ids) or "" (no musket in the hands)
string CoopLand_BeltOf(ref ch)
{
	if (!CheckAttribute(ch, "model.animation")) { return ""; }
	string sAniB = ch.model.animation;
	if (findSubStr(sAniB, "mush", 0) != 0) { return ""; }		// mushketer, mushketer_mp, mush_<skin>
	string sBB = "";
	string sBG = "";
	if (sti(ch.index) == GetMainCharacterIndex())
	{
		if (CheckAttribute(ch, "equip.blade")) { sBB = ch.equip.blade; }
		if (CheckAttribute(ch, "IsMushketer.LastGunID")) { sBG = ch.IsMushketer.LastGunID; }
		if (sBG != "") { if (GetCharacterItem(ch, sBG) <= 0) { sBG = ""; } }
	}
	else
	{
		sBB = CoopHost_WSwBlade(ch, "unarmed");
		sBG = CoopHost_WSwGun(ch);
	}
	if (sBB == "unarmed") { sBB = ""; }
	if (sBB == "" && sBG == "") { return ""; }
	return CoopLand_BaseItem(sBB) + "|" + CoopLand_BaseItem(sBG);
}

// s88: the saber and the pistol on the belt of an officer who holds the musket (as net\Land.c NetLand_BeltTie)
void CoopLand_OffBeltTie(ref ch)
{
	if (!IsEntity(ch)) { return; }
	string sBeltT = CoopLand_BeltOf(ch);
	string sKeyT = sBeltT + "|" + ch.model + "|" + CoopLand_Gen();
	if (CheckAttribute(ch, "CoopBeltKey")) { if (ch.CoopBeltKey == sKeyT) { return; } }
	ch.CoopBeltKey = sKeyT;
	if (CheckAttribute(ch, "CoopBeltB")) { SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "UntieItem", 65536 + sti(ch.CoopBeltB)); DeleteAttribute(ch, "CoopBeltB"); }
	if (CheckAttribute(ch, "CoopBeltG")) { SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "UntieItem", 65536 + sti(ch.CoopBeltG)); DeleteAttribute(ch, "CoopBeltG"); }
	if (sBeltT == "") { return; }
	int iSepT = findSubStr(sBeltT, "|", 0);
	string sBB = sBeltT;
	string sBG = "";
	if (iSepT >= 0)
	{
		int iLenT = strlen(sBeltT);
		sBB = "";
		if (iSepT > 0) { sBB = strcut(sBeltT, 0, iSepT - 1); }
		if (iSepT < iLenT - 1) { sBG = strcut(sBeltT, iSepT + 1, iLenT - 1); }
	}
	int iBI = -1;
	if (sBB != "") { iBI = GetItemIndex(sBB); }
	if (iBI >= 0)
	{
		if (CheckAttribute(&Items[iBI], "model"))
		{
			SendMessage(ch, "lslss", MSG_CHARACTER_EX_MSG, "TieItem", 65536 + iBI, Items[iBI].model, "Saber_belt");
			ch.CoopBeltB = iBI;
		}
	}
	int iGI = -1;
	if (sBG != "" && CheckAttribute(&InterfaceStates, "ModWSw")) { iGI = GetItemIndex(sBG); }
	if (iGI >= 0)
	{
		if (CheckAttribute(&Items[iGI], "model"))
		{
			SendMessage(ch, "lslss", MSG_CHARACTER_EX_MSG, "TieItem", 65536 + iGI, Items[iGI].model, "WSw_GunBelt");
			ch.CoopBeltG = iGI;
		}
	}
	Trace("COOP s88: the officer " + ch.id + " holds the musket: on the belt <" + sBB + "> <" + sBG + ">");
}

// every 2 s: the back of the host and of every officer to the players (a new puppet takes it by the next one)
void CoopLand_BackSend(int iNow)
{
	// s89: + at once when the charges of a gun change
	bool bAllB = false;
	int iAgoB = iNow - iCoopBackSendAt;
	if (iAgoB < 0 || iAgoB >= 2000) { bAllB = true; iCoopBackSendAt = iNow; }
	int iChH = CoopLand_ChargeOf(pchar);
	bool bNewH = CoopLand_ChargeNew(pchar, iChH);
	if (bAllB || bNewH) { CoopLand_BackSendOne(DST_INVALID, CH_HOST_ID, CoopLand_BackOf(pchar), CoopLand_BeltOf(pchar), false, iChH); }
	for (int iB=0; iB<COOP_MAXCLIENTS; iB++)
	{
		if (!CoopLand_InGen(iB)) { continue; }
		int iCB = CoopLand_OffChr(iB);
		if (iCB < 0) { continue; }
		int iChO = CoopLand_ChargeOf(&Characters[iCB]);
		bool bNewO = CoopLand_ChargeNew(&Characters[iCB], iChO);
		if (bAllB || bNewO) { CoopLand_BackSendOne(iB, iB, CoopLand_BackOf(&Characters[iCB]), CoopLand_BeltOf(&Characters[iCB]), true, iChO); }
	}
}

// s89: the charges of the gun of the host / of an officer (the one his player has), 255 = no gun
int CoopLand_ChargeOf(ref ch)
{
	if (!CheckAttribute(ch, "equip.gun")) { return 255; }
	if (ch.equip.gun == "") { return 255; }
	if (CheckAttribute(ch, "CoopChargeN")) { return sti(ch.CoopChargeN); }
	if (!CheckAttribute(ch, "chr_ai.charge")) { return 255; }
	int iC = makeint(stf(ch.chr_ai.charge) + 0.001);
	if (iC < 0) { iC = 0; }
	if (iC > 254) { iC = 254; }
	return iC;
}

bool CoopLand_ChargeNew(ref ch, int iC)
{
	if (CheckAttribute(ch, "CoopChargeSent")) { if (sti(ch.CoopChargeSent) == iC) { return false; } }
	ch.CoopChargeSent = iC;
	return true;
}

// s89: the player tells the charges of his gun: the officer has them (the game does not reload him by time)
void CoopLand_OffChargeSet(ref ch, int iCh)
{
	if (iCh >= 255) { DeleteAttribute(ch, "CoopChargeN"); return; }
	ch.CoopChargeN = iCh;
	ch.chr_ai.charge = makefloat(iCh);
	ch.chr_ai.chargeprc = "0";
}

void CoopLand_OfficersTick(int iNow)
{
	CoopLand_BackSend(iNow);		// s87
	int i, iChar, iAge, iFW, iFH, iD, iDB;
	float fT, fTX, fTY, fTZ, fTAy, fCX, fCY, fCZ, fCAy, fDX, fDZ, fDist, fDA, fNX, fNZ, fNAy, fHP, fSet;
	string sAnim, sPlayed;
	for (i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopLand_InGen(i)) { continue; }
		if (!CheckAttribute(&NSClients[i], "Coop.Loaded")) { continue; }
		if (sti(NSClients[i].Coop.Loaded) != CoopLand_Gen()) { continue; }
		if (CheckAttribute(&NSClients[i], "Coop.Dead")) { if (sti(NSClients[i].Coop.Dead) == CoopLand_Gen()) { continue; } }
		if (CheckAttribute(&NSClients[i], "Coop.TpAt"))
		{
			if (iNow >= sti(NSClients[i].Coop.TpAt))
			{
				DeleteAttribute(&NSClients[i], "Coop.TpAt");
				CoopLand_SendTp(i);
			}
		}
		if (CheckAttribute(&NSClients[i], "Coop.TpAt2"))		// s49k: once more after a revive (the location is loaded again)
		{
			if (iNow >= sti(NSClients[i].Coop.TpAt2)) { DeleteAttribute(&NSClients[i], "Coop.TpAt2"); CoopLand_SendTp(i); }
		}
		iChar = CoopLand_OffChr(i);
		if (iChar < 0) { continue; }
		ref ch = &Characters[iChar];
		if (!IsEntity(ch)) { continue; }
		if (!CheckAttribute(ch, "CoopDrv")) { continue; }

		// s49g: the game gives an officer his own type / template again now and then (the follow template walked on the
		// place while the packets kept him there: he slid over the location): he stays an actor that only stands
		CoopLand_OffKeepActor(ch);
		// the musket of a skin without a twin is put into the hand by a message (an animation puts it back to the belt)
		if (CheckAttribute(ch, "NetLandMushTie"))
		{
			if (sti(ch.NetLandMushTie) == 1)
			{
				int iMushAgo = 1000;
				if (CheckAttribute(ch, "CoopMushAt")) { iMushAgo = iNow - sti(ch.CoopMushAt); }
				if (iMushAgo < 0 || iMushAgo >= 100) { ch.CoopMushAt = iNow; CoopLand_MushAngles(); NetLand_MushHand(ch); }
			}
		}

		// the health: what an NPC took goes to the player
		// s49i: from the health that was set (the part of the health of the player, CoopLand_OffHPShow)
		bool bBlkSent = false;
		if (CheckAttribute(ch, "CoopNpcBlkD"))		// s49p2: a blow that the officer has blocked here (his player blocks)
		{
			iD = sti(ch.CoopNpcBlkD);
			iDB = sti(ch.CoopNpcBlkDB);
			DeleteAttribute(ch, "CoopNpcBlkD");
			DeleteAttribute(ch, "CoopNpcBlkDB");
			if (iD > 0) { if (CoopLand_IsGod(i)) { iD = 0; } }
			if (iD > 0)
			{
				CoopLand_SendNpcHitV(i, iD, iDB, 0, CoopLand_NpcHitView(ch));		// s49v
				bBlkSent = true;
			}
		}
		if (CheckAttribute(ch, "CoopNpcShotD"))		// s49q: a shot of an NPC that hit him here (no block)
		{
			iD = sti(ch.CoopNpcShotD);
			DeleteAttribute(ch, "CoopNpcShotD");
			if (iD > 0) { if (CoopLand_IsGod(i)) { iD = 0; } }
			if (iD > 0)
			{
				CoopLand_SendNpcHit(i, iD, iD, 1);
				bBlkSent = true;
			}
		}
		if (!LAi_IsImmortal(ch)) { LAi_SetImmortal(ch, true); ch.CoopImm = 1; }		// s49q: no health / no number here
		CoopLand_DeadKeepTick(i, ch, iNow);		// s50i
		fHP = LAi_GetCharacterHP(ch);
		fSet = CH_OFF_HPBUF;
		if (CheckAttribute(ch, "CoopHPSet")) { fSet = stf(ch.CoopHPSet); }
		if (fHP < fSet - 0.5)
		{
			iD = makeint(fSet - fHP + 0.5);
			// s49p: single player: a blocked blade blow takes nothing (a quarter went: the player lost his health in the
			// block), a break a third of it; a shot is no blade (no block)
			int iKindN = CoopLand_NpcBlowKind(ch, iNow);
			iDB = 0;
			if (iKindN == 2) { iDB = iD / 3; iKindN = 0; }
			if (iD > 0) { if (CoopLand_HitByHost(ch, iNow)) { iD = 0; } }		// s49j
			if (iD > 0) { if (CoopLand_IsGod(i)) { iD = 0; } }
			if (bBlkSent) { iD = 0; }
			if (iD > 0)
			{
				CoopLand_SendNpcHit(i, iD, iDB, iKindN);
				if (CheckAttribute(ch, "CoopCliHP")) { ch.CoopCliHP = stf(ch.CoopCliHP) - makefloat(iD); }
			}
		}
		CoopLand_OffHPShow(ch);

		if (!CheckAttribute(ch, "CoopT.at")) { continue; }
		// the place: the one of the last packet and the way made since then
		iAge = iNow - sti(ch.CoopT.at);
		fT = makefloat(iAge) / 1000.0;
		if (fT > 0.3) { fT = 0.3; }
		if (iAge > 450 || iAge < 0) { fT = 0.0; }
		fTX = stf(ch.CoopT.x) + stf(ch.CoopT.vx) * fT;
		fTY = stf(ch.CoopT.y);
		fTZ = stf(ch.CoopT.z) + stf(ch.CoopT.vz) * fT;
		fTAy = stf(ch.CoopT.ay);
		fCX = 0.0;
		fCY = 0.0;
		fCZ = 0.0;
		fCAy = 0.0;
		GetCharacterPos(ch, &fCX, &fCY, &fCZ);
		GetCharacterAy(ch, &fCAy);
		fDX = fTX - fCX;
		fDZ = fTZ - fCZ;
		fDist = sqrt(fDX * fDX + fDZ * fDZ);
		fDA = fTAy - fCAy;
		while (fDA > PI) { fDA = fDA - PIm2; }
		while (fDA < -PI) { fDA = fDA + PIm2; }
		if (fDist > 3.0)
		{
			TeleportCharacterToPosAy(ch, fTX, fTY, fTZ, fTAy);
		}
		else
		{
			if (fDist > 0.02 || CoopLand_FAbs(fDA) > 0.02)
			{
				fNX = fCX + fDX * 0.35;
				fNZ = fCZ + fDZ * 0.35;
				fNAy = fCAy + fDA * 0.35;
				TeleportCharacterToPosAy(ch, fNX, fTY, fNZ, fNAy);
			}
		}

		// the sword out / in
		iFW = sti(ch.CoopT.fight);
		CoopLand_OffFight(ch, iFW, iNow);		// s49i: as net\Land.c does it for a puppet

		// s49h: the animation of his hero (CoopLand_OffAnimTick)
		CoopLand_OffAnimTick(i, ch, iNow);
		CoopLand_OffNsTick(ch, iNow);		// s87
		CoopLand_OffJumpTick(ch, iNow);		// s89b
		CoopLand_BackTie(ch, CoopLand_BackOf(ch));		// s87: the musket on his back
		CoopLand_OffBeltTie(ch);		// s88: the saber and the pistol on his belt next to the musket
		CoopLand_OffRearmTick(ch, iNow);		// s49j
		CoopLand_OffShotTick(ch, iNow);		// s49k
		CoopLand_OffBlockTick(i, ch, iNow);		// s49p2, s49q
	}
}

// s49h: a new animation name of the player (CH_LAND_ANIM): the officer plays it once (CoopLand_OffAnimTick)
void CoopLand_OffAnimIn(int wID, string sA0, string sA2, int iFS, int iFB)
{
	string sPick = sA0;
	if (sA2 != "") { sPick = sA2; }
	string sOld = "";
	if (CheckAttribute(&NSClients[wID], "Coop.Anim")) { sOld = NSClients[wID].Coop.Anim; }
	int iNowIn = Net_GetTickCount();
	int iOldFS = -1;
	if (CheckAttribute(&NSClients[wID], "Coop.AnimFS")) { iOldFS = sti(NSClients[wID].Coop.AnimFS); }
	NSClients[wID].Coop.AnimFS = iFS;
	bool bNumNew = CoopLand_OffBlowNum(wID, iFB);		// s50n
	if (sPick == sOld)
	{
		// s49l: the same blow again (a spam of the attack). s50n: the player counts the swings of his hero (the byte of the
		// variant): a newer number is the same blow again exactly; the s49l guess by the length only for a client that sends 0
		bool bAgainIn = false;
		if (iFB != 0)
		{
			if (bNumNew)
			{
				if (findSubStr(sPick, "attack_", 0) == 0) { bAgainIn = true; }
			}
		}
		else
		{
			int iSinceIn = 100000;
			if (CheckAttribute(&NSClients[wID], "Coop.AnimInAt")) { iSinceIn = iNowIn - sti(NSClients[wID].Coop.AnimInAt); }
			if (CoopLand_BlowAgain(sPick, iFS, iOldFS, iSinceIn)) { bAgainIn = true; }
		}
		if (!bAgainIn) { return; }
		if (iCoopBlowLog < 60) { iCoopBlowLog++; Trace("COOP s49l: the officer of " + NSClients[wID].NickName + " does " + sPick + " again (the swing " + iFB + ")"); }
	}
	// how long a blow / a shot of the player was (the next name has come): the officer clears his one by that time
	if (sOld != "" && sOld != sPick && CheckAttribute(&NSClients[wID], "Coop.AnimInAt"))		// s49l: not on a repeat
	{
		if (CoopLand_AnimKind(sOld) == 2) { CoopLand_LearnDur(sOld, iNowIn - sti(NSClients[wID].Coop.AnimInAt)); }
	}
	NSClients[wID].Coop.Anim = sPick;
	NSClients[wID].Coop.AnimInAt = iNowIn;
	int iSeq = 0;
	if (CheckAttribute(&NSClients[wID], "Coop.AnimSeq")) { iSeq = sti(NSClients[wID].Coop.AnimSeq); }
	iSeq++;
	if (iSeq > 30000) { iSeq = 1; }
	NSClients[wID].Coop.AnimSeq = iSeq;
}

// s49h: 0 a stand / an idle / a turn / the sword out or in (the actor plays his own), 1 a walk / a run / a swim / the held
// block (played as long as the player keeps it), 2 a blow / a shot / a hit / a hop (once)
int CoopLand_AnimKind(string sA)
{
	if (sA == "") { return 0; }
	if (findSubStr(sA, "sprint", 0) >= 0) { return 1; }		// s87: the mod "sprint" (sprint / fight sprint / swim sprint): was a one-shot, the officer slid standing
	if (findSubStr(sA, "ns_aim_", 0) == 0) { return 1; }		// s87: the mod "newshoot": the aim and the reload are held
	if (findSubStr(sA, "ns_reload_", 0) == 0) { return 1; }
	if (CoopLand_IsEmote(sA)) { return 1; }		// s87: the mod "emotes" (N) and the talk of the chat: held (cleared after a second before)
	if (findSubStr(sA, "attack_", 0) == 0) { return 2; }
	if (findSubStr(sA, "hit_", 0) == 0) { return 2; }
	if (findSubStr(sA, "block_hit", 0) == 0) { return 2; }
	if (findSubStr(sA, "parry_", 0) == 0) { return 2; }
	if (findSubStr(sA, "straif_", 0) == 0) { return 2; }
	if (findSubStr(sA, "ecoil", 0) >= 0) { return 2; }
	if (findSubStr(sA, "hot", 0) >= 0) { return 2; }
	if (findSubStr(sA, "death", 0) >= 0) { return 0; }
	// s53: the sword out / in plays once (it began its cycle again until the next name came)
	if (findSubStr(sA, "ight to normal", 0) >= 0) { return 2; }
	if (findSubStr(sA, "ormal to fight", 0) >= 0) { return 2; }
	if (findSubStr(sA, " to ", 0) >= 0) { return 0; }
	if (findSubStr(sA, "stand", 0) >= 0) { return 0; }
	if (findSubStr(sA, "idle", 0) >= 0) { return 0; }
	if (findSubStr(sA, "turn", 0) >= 0) { return 0; }
	if (findSubStr(sA, "walk", 0) >= 0) { return 1; }
	if (findSubStr(sA, "run", 0) >= 0) { return 1; }
	if (findSubStr(sA, "wim", 0) >= 0) { return 1; }
	if (findSubStr(sA, "block", 0) == 0) { return 1; }
	return 2;
}

// s87: the animations of the mod "emotes" (and "dialog_stay*" of the chat talk): the player keeps them until he moves
bool CoopLand_IsEmote(string sA)
{
	if (findSubStr(sA, "dialog_stay", 0) == 0) { return true; }
	if (findSubStr(sA, "Ground_", 0) == 0) { return true; }
	if (findSubStr(sA, "Gov_", 0) == 0) { return true; }
	if (findSubStr(sA, "Barman_", 0) == 0) { return true; }
	if (findSubStr(sA, "Sit_", 0) == 0) { return true; }
	if (findSubStr(sA, "Sit2_", 0) == 0) { return true; }
	if (findSubStr(sA, "lay_", 0) == 0) { return true; }
	if (sA == "afraid" || sA == "bow" || sA == "knicksen" || sA == "Poklon" || sA == "Merchant_invite") { return true; }
	return false;
}

// s49h: the length of a one-shot animation of the players (rises fast, falls slowly, as net\Land.c NetLand_LearnAnimDur)
object CoopAnimDur;
void CoopLand_LearnDur(string sA, int iMs)
{
	if (iMs < 150 || iMs > 2500) { return; }
	int iOld = 0;
	if (CheckAttribute(&CoopAnimDur, sA)) { iOld = sti(CoopAnimDur.(sA)); }
	int iNew = iMs;
	if (iOld > 0)
	{
		if (iMs > iOld) { iNew = iOld + (iMs - iOld) / 3; }
		else { iNew = iOld - (iOld - iMs) / 12; }
	}
	CoopAnimDur.(sA) = iNew;
}

int CoopLand_OneShotMs(string sA)
{
	if (CheckAttribute(&CoopAnimDur, sA))
	{
		int iL = sti(CoopAnimDur.(sA)) - 60;
		if (iL > 200) { return iL; }
	}
	if (findSubStr(sA, "hot", 0) >= 0) { return 1200; }
	if (findSubStr(sA, "attack_", 0) == 0) { return 750; }
	return 600;
}

// s49i: the animation of the player is played on his officer as net\Land.c NetLand_PuppetPlayName plays it on a puppet: every
// new name once (CharacterPlayAction repeats it until another one comes); a one-shot (a blow, a shot, a hit, a hop) is cleared
// when the game tells that it has played to its end (CoopLand_EndAction), else by its learned length. s49h had the stand of the
// actor and a replay of the walk / run: the body twitched when the fight mode or a blow began
void CoopLand_OffAnimTick(int wID, ref ch, int iNow)
{
	string sAnim = "";
	if (CheckAttribute(&NSClients[wID], "Coop.Anim")) { sAnim = NSClients[wID].Coop.Anim; }
	int iSeq = 0;
	if (CheckAttribute(&NSClients[wID], "Coop.AnimSeq")) { iSeq = sti(NSClients[wID].Coop.AnimSeq); }
	int iDone = -1;
	if (CheckAttribute(ch, "CoopAnimSeq")) { iDone = sti(ch.CoopAnimSeq); }
	if (iSeq == iDone)
	{
		// the safety timer of a one-shot (only when the game has not told its end)
		if (!CheckAttribute(ch, "CoopClearAt")) { return; }
		if (iNow - sti(ch.CoopClearAt) < 0) { return; }
		DeleteAttribute(ch, "CoopClearAt");
		if (iCoopAnimTrc < 1500) { iCoopAnimTrc++; Trace("OFFA: " + ch.id + " clear (game " + NetLand_GetAnim(ch, 0) + ") at " + iNow); }		// s90e
		CharacterPlayAction(ch, "");
		return;
	}
	ch.CoopAnimSeq = iSeq;
	if (sAnim == "") { return; }
	if (CheckAttribute(ch, "CoopBlkOn")) { if (findSubStr(sAnim, "block", 0) >= 0) { return; } }		// s49q
	string sCur = "";
	if (CheckAttribute(ch, "CoopAnimCur")) { sCur = ch.CoopAnimCur; }
	// s90d: a late "jump" / "fall" of his player after the landing of the officer: no second jump (net\Land.c NetLand_PuppetPlayName)
	if (sAnim == "jump" || sAnim == "fall")
	{
		// s91: 350 ms only; a landing the game made itself counts from now
		int iFallAgoO = 100000;
		if (CheckAttribute(ch, "CoopFallAt")) { iFallAgoO = iNow - sti(ch.CoopFallAt); }
		if (iFallAgoO < 0) { iFallAgoO = 100000; }
		if (iFallAgoO > 2000) { if (NetLand_GetAnim(ch, 0) == "fall_land") { ch.CoopFallAt = iNow; return; } }
		if (iFallAgoO < 350) { return; }
	}
	if (sAnim == "fall_land") { ch.CoopFallAt = iNow; }
	DeleteAttribute(ch, "CoopClearAt");
	// the shot is over: the fight state machine is reset (the game puts the pistol away), as net\Land.c does
	// s88: not after the aim shot of "newshoot" (ns_shot_*): the reset put the saber into the hand of the officer in the aim
	if (findSubStr(sCur, "hot", 0) >= 0 && findSubStr(sCur, "ns_", 0) != 0)
	{
		if (findSubStr(sAnim, "hot", 0) < 0) { SendMessage(ch, "lsll", MSG_CHARACTER_EX_MSG, "SetFightState", 0, 0); }
	}
	// s49l: the same blow again: from its start. s50n: "" in this frame, the name in the next one (in one frame the game may keep
	// the old swing on): the number of the sequence is not taken now, the next frame comes here again
	// s89b: the landing that plays already (CoopLand_OffJumpTick, or the game from [jump] on) is not started again
	if (sAnim == "fall_land")
	{
		bool bLandOn = false;
		if (NetLand_GetAnim(ch, 0) == "fall_land") { bLandOn = true; }
		string sAirO = NetLand_GetAnim(ch, 0);		// s90: the landing only from the air (the game lands him at the end of [jump])
		if (sAirO != "jump" && sAirO != "fall") { bLandOn = true; }
		if (sCur == "fall_land" && CheckAttribute(ch, "CoopJumpLandAt"))
		{
			int iJLAgoO = iNow - sti(ch.CoopJumpLandAt);
			if (iJLAgoO >= 0 && iJLAgoO < 1500) { bLandOn = true; }
		}
		DeleteAttribute(ch, "CoopJumpLandAt");
		if (bLandOn) { ch.CoopAnimCur = sAnim; ch.CoopAnimAt = iNow; return; }
	}
	if (sCur == sAnim)
	{
		if (!CheckAttribute(ch, "CoopReplay"))
		{
			if (iCoopAnimTrc < 1500) { iCoopAnimTrc++; Trace("OFFA: " + ch.id + " replay " + sAnim + " seq " + iSeq + " at " + iNow); }		// s90e
			CharacterPlayAction(ch, "");
			ch.CoopReplay = 1;
			ch.CoopAnimSeq = iDone;
			return;
		}
	}
	DeleteAttribute(ch, "CoopReplay");
	// s87: the aim / reload of the mod "newshoot": the pistol in the hand of the officer (as net\Land.c NetLand_PupNsHand)
	bool bNsNewO = false;
	bool bNsOldO = false;
	if (findSubStr(sAnim, "ns_", 0) == 0) { bNsNewO = true; }
	if (findSubStr(sCur, "ns_", 0) == 0) { bNsOldO = true; }
	if (bNsNewO && !bNsOldO) { CoopLand_OffNsHand(ch, true); }
	if (!bNsNewO && bNsOldO) { CoopLand_OffNsHand(ch, false); }
	if (iCoopAnimTrc < 1500) { iCoopAnimTrc++; Trace("OFFA: " + ch.id + " " + sCur + " -> " + sAnim + " seq " + iSeq + " (game " + NetLand_GetAnim(ch, 0) + ") at " + iNow); }		// s90e
	ch.CoopAnimCur = sAnim;
	ch.CoopAnimAt = iNow;
	CharacterPlayAction(ch, sAnim);
	if (findSubStr(sAnim, "hot", 0) >= 0) { ch.CoopShotAt = iNow; }		// s49k: the charge
	if (findSubStr(sAnim, "ns_shot", 0) == 0) { CoopLand_NsSmoke(ch, sAnim); }		// s88
	// s49j: a shot with the pistol: the timer puts it back to the holster (CoopLand_OffRearmTick). s88: not the aim shot
	if (findSubStr(sAnim, "hot", 0) >= 0 && findSubStr(sAnim, "ns_", 0) != 0)
	{
		bool bMushR = false;
		if (CheckAttribute(ch, "model.animation")) { if (ch.model.animation == "mushketer") { bMushR = true; } }
		if (!bMushR)
		{
			ch.CoopRearmAt = iNow + 1300;
			ch.CoopRearmTry = 0;
		}
	}
	if (CoopLand_AnimKind(sAnim) != 2) { return; }
	int iKnown = CoopLand_KnownDur(sAnim);
	if (iKnown <= 400) { return; }
	if (bCoopEndActOk) { ch.CoopClearAt = iNow + iKnown + 400; }
	else { ch.CoopClearAt = iNow + iKnown - 80; }
}

// s87: the hands of the officer for the aim of the mod "newshoot" (bAim) and after it; a musketeer holds his musket himself
void CoopLand_OffNsHand(ref ch, bool bAim)
{
	if (!IsEntity(ch)) { return; }
	if (CheckAttribute(ch, "model.animation")) { if (ch.model.animation == "mushketer") { return; } }
	if (bAim)
	{
		SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "GunBelt", 100);
		SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "GunBelt", 0);
		ch.CoopNsBeltAt = Net_GetTickCount();		// s87: CoopLand_OffNsTick sends it again a while
		DeleteAttribute(ch, "CoopNsEndAt");
		return;
	}
	DeleteAttribute(ch, "CoopNsBeltAt");
	SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "GunBelt", 1);
	ch.CoopNsEndAt = Net_GetTickCount();		// s89: the saber into the hand only when the fight goes on (CoopLand_OffNsTick)
}

// s89b: the landing of an officer: the mod "jump" sees it by his height (ch.JumpLandAt); the name "fall_land" of his player
// comes later (the landing was late on the screen of the host). It plays now (as net\Land.c NetLand_PupJumpTick)
void CoopLand_OffJumpTick(ref ch, int iNow)
{
	if (!CheckAttribute(ch, "JumpLandAt")) { return; }
	int iLA = sti(ch.JumpLandAt);
	if (CheckAttribute(ch, "CoopJumpLand")) { if (sti(ch.CoopJumpLand) == iLA) { return; } }
	ch.CoopJumpLand = iLA;
	int iAgoL = iNow - iLA;
	if (iAgoL < 0 || iAgoL > 300) { return; }
	string sCurJ = "";
	if (CheckAttribute(ch, "CoopAnimCur")) { sCurJ = ch.CoopAnimCur; }
	if (sCurJ != "jump" && sCurJ != "fall") { return; }
	ch.CoopAnimCur = "fall_land";
	ch.CoopAnimAt = iNow;
	ch.CoopJumpLandAt = iNow;
	ch.CoopFallAt = iNow;		// s90d
	DeleteAttribute(ch, "CoopClearAt");
	if (NetLand_GetAnim(ch, 0) == "fall_land") { return; }		// the game plays it already
	string sAirJ = NetLand_GetAnim(ch, 0);		// s90: only from the air (the game has landed him already)
	if (sAirJ != "jump" && sAirJ != "fall") { return; }
	CharacterPlayAction(ch, "fall_land");
}

// s89: the officer plays an animation of "newshoot"
bool CoopLand_OffNsNow(ref ch)
{
	if (!CheckAttribute(ch, "CoopAnimCur")) { return false; }
	if (findSubStr(ch.CoopAnimCur, "ns_", 0) == 0) { return true; }
	return false;
}

// s87: the saber of the officer stays on the belt in the aim / reload of "newshoot": the fight mode that came before the
// animation drew it (its draw animation puts it into the hand later): the belt again every 150 ms over the first second
void CoopLand_OffNsTick(ref ch, int iNow)
{
	if (CheckAttribute(ch, "CoopNsEndAt") && CheckAttribute(ch, "model.animation"))		// s89b: not a musketeer
	{
		if (ch.model.animation == "mushketer") { DeleteAttribute(ch, "CoopNsEndAt"); }
	}
	if (CheckAttribute(ch, "CoopNsEndAt") && !CoopLand_OffNsNow(ch))		// s89: after the aim (as net\Land.c NetLand_PupNsTick)
	{
		int iEndAgo = iNow - sti(ch.CoopNsEndAt);
		bool bFmE = false;
		if (SendMessage(ch, "ls", MSG_CHARACTER_EX_MSG, "IsFightMode") != 0) { bFmE = true; }
		if (iEndAgo < 0 || iEndAgo > 2000) { DeleteAttribute(ch, "CoopNsEndAt"); }
		else
		{
			if (bFmE)
			{
				if (iEndAgo >= 400)
				{
					SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "GunBelt", 101);
					DeleteAttribute(ch, "CoopNsEndAt");
				}
			}
			else
			{
				int iEndS = 1000;
				if (CheckAttribute(ch, "CoopNsEndSent")) { iEndS = iNow - sti(ch.CoopNsEndSent); }
				if (iEndS < 0 || iEndS >= 150)
				{
					ch.CoopNsEndSent = iNow;
					SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "GunBelt", 100);
					SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "GunBelt", 1);
				}
			}
		}
	}
	if (!CheckAttribute(ch, "CoopNsBeltAt")) { return; }
	string sNsCurO = "";
	if (CheckAttribute(ch, "CoopAnimCur")) { sNsCurO = ch.CoopAnimCur; }
	if (findSubStr(sNsCurO, "ns_", 0) != 0) { DeleteAttribute(ch, "CoopNsBeltAt"); return; }
	// s88: all the aim long (every 500 ms after the first second): the saber of the officer came back into the hand later
	int iNsAgo = iNow - sti(ch.CoopNsBeltAt);
	int iNsStepO = 150;
	if (iNsAgo < 0 || iNsAgo > 1000) { iNsStepO = 500; }
	if (CheckAttribute(ch, "CoopNsBeltSent")) { int iNsS = iNow - sti(ch.CoopNsBeltSent); if (iNsS >= 0 && iNsS < iNsStepO) { return; } }
	ch.CoopNsBeltSent = iNow;
	SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "GunBelt", 100);
	SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "GunBelt", 0);
}

// s88: the aim shot of "newshoot" on an officer: the smoke of the gun (as net\Land.c NetLand_NsSmoke: the game fires only
// for a hero in his own shot state)
void CoopLand_NsSmoke(ref ch, string sA)
{
	if (!IsEntity(ch)) { return; }
	float fSX = 0.0;
	float fSY = 0.0;
	float fSZ = 0.0;
	if (!GetCharacterPos(ch, &fSX, &fSY, &fSZ)) { return; }
	float fSAy = 0.0;
	GetCharacterAy(ch, &fSAy);
	float fFwd = 0.6;
	float fUp = 1.45;
	if (findSubStr(sA, "ns_shot_m", 0) == 0) { fFwd = 1.15; fUp = 1.5; }
	float fPitch = 0.0;
	if (findSubStr(sA, "u2", 0) >= 0) { fPitch = 0.5; }
	if (findSubStr(sA, "u1", 0) >= 0) { fPitch = 0.25; }
	if (findSubStr(sA, "d1", 0) >= 0) { fPitch = -0.25; }
	if (findSubStr(sA, "d2", 0) >= 0) { fPitch = -0.5; }
	float fHor = fFwd * cos(fPitch);
	fUp = fUp + fFwd * sin(fPitch);
	CreateParticleSystem("gunfire", fSX + sin(fSAy) * fHor, fSY + fUp, fSZ + cos(fSAy) * fHor, 0.0 - fPitch, fSAy, 0.0, 0);
	if (iCoopFightLog < 40) { iCoopFightLog++; Trace("COOP s88: the officer " + ch.id + " fires " + sA + ": the smoke of his gun"); }
}

int CoopLand_KnownDur(string sA)
{
	if (CheckAttribute(&CoopAnimDur, sA)) { return sti(CoopAnimDur.(sA)); }
	return 0;
}

// s49i: the game tells that the action asked by the script has played to its end (as net\Land.c NetLand_PuppetEndAction):
// the one-shot of the player is not begun again while his next name is on the way
void CoopLand_EndAction()
{
	aref chr = GetEventData();
	if (!CheckAttribute(chr, "CoopDrv")) { return; }
	if (!CheckAttribute(chr, "CoopAnimCur")) { return; }
	if (!CheckAttribute(chr, "CoopAnimAt")) { return; }
	if (!CheckAttribute(chr, "index")) { return; }
	string sCurE = chr.CoopAnimCur;
	if (CoopLand_AnimKind(sCurE) != 2) { return; }
	int iAgeE = Net_GetTickCount() - sti(chr.CoopAnimAt);
	if (iAgeE <= 120) { return; }
	if (!bCoopEndActOk) { Trace("COOP s49i: the game tells the end of the animations of the officers (" + sCurE + " " + iAgeE + " ms)"); }
	bCoopEndActOk = true;
	CoopLand_LearnDur(sCurE, iAgeE);
	DeleteAttribute(chr, "CoopClearAt");
	ref ch = &Characters[sti(chr.index)];
	CharacterPlayAction(ch, "");
}

// s49i: the sword out / in as net\Land.c does it for a puppet: the game refuses a change while the body is busy (the draw, a
// shot): a retry not more often than every 200 ms; the fight mode is locked when the sword is out
void CoopLand_OffFight(ref ch, int iOn, int iNow)
{
	int iEng = 0;
	if (SendMessage(ch, "ls", MSG_CHARACTER_EX_MSG, "IsFightMode") != 0) { iEng = 1; }
	if (iEng == iOn) { DeleteAttribute(ch, "CoopFOnAt"); return; }
	// s89: the pistol mode of "newshoot" out of the fight comes before the name of its animation: the officer drew the saber.
	// The fight is taken 300 ms later when no "ns_" came
	if (iOn == 1 && !CoopLand_OffNsNow(ch))
	{
		if (!CheckAttribute(ch, "CoopFOnAt")) { ch.CoopFOnAt = iNow; return; }
		int iOnAgoO = iNow - sti(ch.CoopFOnAt);
		if (iOnAgoO >= 0 && iOnAgoO < 300) { return; }
	}
	DeleteAttribute(ch, "CoopFOnAt");
	if (CheckAttribute(ch, "CoopFightTry"))
	{
		int iAgoF = iNow - sti(ch.CoopFightTry);
		if (iAgoF >= 0 && iAgoF < 200) { return; }
	}
	ch.CoopFightTry = iNow;
	SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "LockFightMode", 0);
	if (iOn == 1)
	{
		// a musketeer twin holds its musket itself; a skin without a twin has the musket as its gun (it must stay drawn)
		// s87: false as single player gives its musketeers (Loc_ai types): true took the musket of the twin "<skin>_mush" (it
		// has no musket of its own, it is the gun at its locator) out of the hands in the fight
		SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "SetFightWOWeapon", false);
		// s87: the pistol mode of the mod "newshoot" (the aim / the reload): the fight mode at once, with no drawing of the saber
		// (the draw animation put the saber into the hand after the GunBelt 100 of CoopLand_OffNsHand)
		bool bNsF = false;
		if (CheckAttribute(ch, "CoopAnimCur")) { if (findSubStr(ch.CoopAnimCur, "ns_", 0) == 0) { bNsF = true; } }
		if (bNsF)
		{
			SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "SetFightMode", 1);
			CoopLand_OffNsHand(ch, true);
		}
		else { SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "ChangeFightMode", 1); }
		SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "LockFightMode", 1);
	}
	else
	{
		// s89: the end of the pistol mode of "newshoot": at once (the sheath animation showed the saber in the hand)
		bool bMushOffO = false;		// s89b: a musketeer has no saber: the belt messages took the musket from the hands
		if (CheckAttribute(ch, "model.animation")) { if (ch.model.animation == "mushketer") { bMushOffO = true; } }
		bool bNsEndO = CoopLand_OffNsNow(ch);
		if (CheckAttribute(ch, "CoopNsEndAt")) { bNsEndO = true; }
		if (bMushOffO) { DeleteAttribute(ch, "CoopNsEndAt"); bNsEndO = false; }
		if (bNsEndO)
		{
			SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "SetFightMode", 0);
			SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "GunBelt", 100);
			SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "GunBelt", 1);
			ch.CoopNsEndAt = iNow;
		}
		else { SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "ChangeFightMode", 0); }
	}
	CoopLand_MushAngles();
	NetLand_MushHand(ch);
	int iAfter = 0;
	if (SendMessage(ch, "ls", MSG_CHARACTER_EX_MSG, "IsFightMode") != 0) { iAfter = 1; }
	if (iCoopFightLog < 40) { iCoopFightLog++; Trace("COOP s49i: the officer " + ch.id + " fight " + iOn + " (game says " + iAfter + ")"); }
}

// s49i: the HUD of the host shows hp / hp_max of the officer: it is the part of the health of his player now (the buffer of
// 10000 showed a full bar). A floor keeps a blow of an NPC from killing the officer on the host (the player dies himself)
#define CH_OFF_HPMIN			400.0
void CoopLand_OffHPShow(ref ch)
{
	if (CheckAttribute(ch, "CoopCorpse")) { ch.chr_ai.hp = 0.0; return; }		// s50g
	float fShow = CH_OFF_HPBUF;
	if (CheckAttribute(ch, "CoopCliHPMax"))
	{
		float fCliMax = stf(ch.CoopCliHPMax);
		if (fCliMax >= 1.0)
		{
			float fCli = fCliMax;
			if (CheckAttribute(ch, "CoopCliHP")) { fCli = stf(ch.CoopCliHP); }
			if (fCli < 0.0) { fCli = 0.0; }
			if (fCli > fCliMax) { fCli = fCliMax; }
			fShow = CH_OFF_HPBUF * fCli / fCliMax;
		}
	}
	if (fShow < CH_OFF_HPMIN) { fShow = CH_OFF_HPMIN; }
	ch.CoopHPSet = fShow;
	float fNowHP = LAi_GetCharacterHP(ch);
	float fNowMax = LAi_GetCharacterMaxHP(ch);
	if (CoopLand_FAbs(fNowHP - fShow) < 0.5)
	{
		if (CoopLand_FAbs(fNowMax - CH_OFF_HPBUF) < 0.5) { return; }
	}
	LAi_SetHP(ch, fShow, CH_OFF_HPBUF);
}

// s49g: the animations that go on as long as the player keeps them (the others end by themselves)
bool CoopLand_AnimLoop(string sA)
{
	if (findSubStr(sA, "stand", 0) >= 0) { return true; }
	if (findSubStr(sA, "walk", 0) >= 0) { return true; }
	if (findSubStr(sA, "run", 0) >= 0) { return true; }
	if (findSubStr(sA, "wim", 0) >= 0) { return true; }
	return false;
}

// s49g: the officer driven by his player is an actor that stands (no follow / goto template, no officer type)
void CoopLand_OffKeepActor(ref ch)
{
	bool bType = false;
	if (CheckAttribute(ch, "chr_ai.type")) { if (ch.chr_ai.type == LAI_TYPE_ACTOR) { bType = true; } }
	if (!bType)
	{
		Trace("COOP s49g: " + ch.id + " got another type: an actor again");
		LAi_SetActorType(ch);
		SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "SetFightWOWeapon", false);
		return;
	}
	if (CheckAttribute(ch, "chr_ai.tmpl"))
	{
		if (ch.chr_ai.tmpl != LAI_TMPL_STAY)
		{
			if (iCoopFightLog < 40) { iCoopFightLog++; Trace("COOP s49i: " + ch.id + " got the template " + ch.chr_ai.tmpl + ": stay again"); }
			LAi_tmpl_stay_InitTemplate(ch);
		}
	}
}

// ------------------------------------------------------------------------------------------------
// s49g: the officer on the host wears what his player wears (the net loadout: a blade and a pistol, or a musket with the
// animation of the musketeer, as net\Land.c NetLand_ApplyLo does for a puppet). The things of the save are kept: what is
// given here is noted (CoopGave) and taken back when the player leaves (CoopLand_OffUndress)
// ------------------------------------------------------------------------------------------------
bool CoopLand_IsMush(string sGun)
{
	if (sGun == "mushket") { return true; }
	if (sGun == "mushket2x2") { return true; }
	return false;
}

void CoopLand_GiveEq(ref ch, string sItem)
{
	if (sItem == "") { return; }
	if (FindItem(sItem) < 0) { return; }
	if (!CheckCharacterItem(ch, sItem))
	{
		GiveItem2Character(ch, sItem);
		ch.CoopGave.(sItem) = 1;
	}
	EquipCharacterByItem(ch, sItem);
	CoopLand_MushForce(ch, sItem);		// s50c
}

// s50c: single player gives a musketeer NPC the simple musket only (characterUtilite.c EquipCharacterByItem: the double one is
// of "OffMushketer"): the gun of the player goes on all the same
void CoopLand_MushForce(ref ch, string sItem)
{
	if (!CoopLand_IsMush(sItem)) { return; }
	if (!CheckCharacterItem(ch, sItem)) { return; }
	if (GetCharacterEquipByGroup(ch, GUN_ITEM_TYPE) == sItem) { return; }
	ch.equip.gun = sItem;
	if (IsEntity(ch)) { SetEquipedItemToCharacter(ch, GUN_ITEM_TYPE, sItem); }
	Trace("COOP s50c: the officer " + ch.id + " takes the musket " + sItem + " past the rule of single player");
}

void CoopLand_OffDress(int wID)
{
	int iChar = CoopLand_OffChr(wID);
	if (iChar < 0) { return; }
	ref ch = &Characters[iChar];
	if (!CheckAttribute(&NSClients[wID], "Coop.Lo.Blade")) { return; }
	// s50v: the blade and the gun of the officer in the save (the start kit of a new game, the exchange with the host), not
	// the ones of the net loadout of the player: his client takes these (the coop profile, NSC_COOP_HITEMS)
	string sBlade = "";
	string sGun = "";
	if (CheckAttribute(ch, "equip.blade")) { sBlade = ch.equip.blade; }
	if (CheckAttribute(ch, "equip.gun")) { sGun = ch.equip.gun; }
	bool bMush = CoopLand_IsMush(sGun);
	string sArm = "";		// s50z: the cuirass of the officer in the save: its model where the skin of the player has one
	if (CheckAttribute(ch, "equip.cirass")) { sArm = ch.equip.cirass; }
	string sKey = sBlade + "|" + sGun + "|" + sArm;
	if (CheckAttribute(ch, "CoopDress.key")) { if (ch.CoopDress.key == sKey) { return; } }
	if (!CheckAttribute(ch, "CoopDress.model"))
	{
		ch.CoopDress.model = ch.model;
		ch.CoopDress.ani = ch.model.animation;
		ch.CoopDress.blade = "";
		ch.CoopDress.gun = "";
		if (CheckAttribute(ch, "equip.blade")) { ch.CoopDress.blade = ch.equip.blade; }
		if (CheckAttribute(ch, "equip.gun")) { ch.CoopDress.gun = ch.equip.gun; }
	}
	ch.CoopDress.key = sKey;
	// s88: the blade and the gun the player has chosen (F2, the keys 2 / 3) are the ones of the save when he leaves:
	// CoopLand_OffUndress put the ones of his first join back (the falchion for Morgana, no pistol after a load). With the
	// musket in the hands the pistol and the blade of the set without it
	if (bMush)
	{
		if (CheckAttribute(ch, "CoopWSw.blade")) { if (ch.CoopWSw.blade != "") { ch.CoopDress.blade = ch.CoopWSw.blade; } }
		if (sBlade != "" && sBlade != "unarmed") { ch.CoopDress.blade = sBlade; }
		if (CheckAttribute(ch, "CoopWSw.gun")) { if (ch.CoopWSw.gun != "") { ch.CoopDress.gun = ch.CoopWSw.gun; } }
	}
	else
	{
		if (sBlade != "" && sBlade != "unarmed") { ch.CoopDress.blade = sBlade; }
		ch.CoopDress.gun = sGun;
	}
	string sSkin = NetLand_BaseModel(ch.CoopDress.model);
	if (CheckAttribute(ch, "CoopSkin")) { sSkin = ch.CoopSkin; }
	string sDressM = NetLand_ArmorModel(sSkin, sArm);		// s50z
	string sWantModel = NetLand_BladeModel(sDressM);
	string sWantAni = NetLand_ModelAnim(sSkin);
	string sWantFile = "";
	if (bMush)
	{
		sWantModel = NetLand_MushModel(sDressM, 0);
		sWantAni = "mushketer";
		sWantFile = NetLand_MushAnimFile(sSkin);
	}
	ch.NetLandMushTie = 0;
	if (bMush && sWantModel == sDressM)
	{
		if (!NetLand_IsMushSkin(sSkin)) { ch.NetLandMushTie = 1; }
	}
	if (sti(ch.NetLandMushTie) != 1) { NetLand_MushUntie(ch); }		// s49r: the musket leaves the hand
	string sCurFile = "";
	if (CheckAttribute(ch, "model.animfile")) { sCurFile = ch.model.animfile; }
	bool bRefresh = false;
	if (ch.model != sWantModel) { bRefresh = true; }
	if (ch.model.animation != sWantAni) { bRefresh = true; }
	if (sCurFile != sWantFile) { bRefresh = true; }
	bool bNewBody = bRefresh;
	// s49t: the body of the save was made with other attributes than the ones of CoopHost_MakeOfficer (the musket of the save,
	// a blade at the join: the attributes were right already, the body kept the musket)
	if (CheckAttribute(ch, "CoopBodyKey"))
	{
		string sBodyHad = ch.CoopBodyKey;
		DeleteAttribute(ch, "CoopBodyKey");
		string sBodyWant = sWantModel + "|" + sWantAni + "|" + sWantFile;
		bNewBody = false;
		if (sBodyHad != sBodyWant) { bNewBody = true; }
		if (bNewBody) { Trace("COOP s49t: the body of the save of " + ch.id + " (" + sBodyHad + ") is not the one of the loadout"); }
	}
	if (bRefresh || bNewBody)
	{
		ch.model = sWantModel;
		ch.model.animation = sWantAni;
		if (sWantFile == "") { DeleteAttribute(ch, "model.animfile"); }
		else { ch.model.animfile = sWantFile; }
		if (bNewBody) { if (IsEntity(ch)) { CoopLand_OffNewBody(ch); } }		// s49r
	}
	if (bMush)
	{
		if (sBlade != "" && sBlade != "unarmed") { ch.CoopWSw.blade = sBlade; }		// s87: back in the hand without the musket
		CoopLand_GiveEq(ch, "unarmed");
		CoopLand_GiveEq(ch, sGun);
		ch.isMusketer = true;
		ch.isMusketer.weapon = true;
		ch.MusketerDistance = 0;
		ch.CoopDress.mush = 1;
	}
	else
	{
		if (CheckAttribute(ch, "CoopDress.mush"))
		{
			DeleteAttribute(ch, "isMusketer");
			DeleteAttribute(ch, "MusketerDistance");
			DeleteAttribute(ch, "CoopDress.mush");
		}
		if (sBlade == "" || sBlade == "unarmed")		// s87: the blade he had before the musket (the fists after it before)
		{
			if (CheckAttribute(ch, "CoopWSw.blade"))
			{
				string sWBl = ch.CoopWSw.blade;
				if (sWBl != "" && CheckCharacterItem(ch, sWBl)) { sBlade = sWBl; }
			}
		}
		CoopLand_GiveEq(ch, sBlade);
		if (sGun != "") { CoopLand_GiveEq(ch, sGun); }
	}
	if (IsEntity(ch))
	{
		SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "SetFightWOWeapon", false);
		// the equip messages of the old model are lost when it is made anew: once more when the body is there
		PostEvent("CoopLand_ReEquip", 400, "l", wID);
		PostEvent("CoopLand_ReEquip", 1500, "l", wID);
	}
	Trace("COOP s49g: the officer " + ch.id + " wears " + sWantModel + " (" + sWantAni + "), blade <" + sBlade + "> gun <" + sGun + ">");
}

// s49r: the body of the officer is made anew with his model and animation where it stands (the live body kept its old
// animation set when only the animation changed: the musket of the save after a load)
void CoopLand_OffNewBody(ref ch)
{
	float fBX = 0.0;
	float fBY = 0.0;
	float fBZ = 0.0;
	float fBA = 0.0;
	if (GetCharacterPos(ch, &fBX, &fBY, &fBZ)) { GetCharacterAy(ch, &fBA); }
	else
	{
		if (CheckAttribute(ch, "CoopDeadX"))		// s50j: a dead body: the place where he fell
		{
			fBX = stf(ch.CoopDeadX);
			fBY = stf(ch.CoopDeadY);
			fBZ = stf(ch.CoopDeadZ);
			fBA = stf(ch.CoopDeadAy);
		}
	}
	string sBLoc = pchar.location;
	string sBGrp = "goto";
	string sBLct = LAi_FindNearestFreeLocator2Pchar("goto");
	if (sBLct == "") { sBGrp = "reload"; sBLct = LAi_FindNearestFreeLocator2Pchar("reload"); }
	if (sBLct == "") { sBGrp = "rld"; sBLct = LAi_FindNearestFreeLocator2Pchar("rld"); }
	if (sBLct == "") { Characters_RefreshModel(ch); return; }
	ChangeCharacterAddressGroup(ch, "none", "", "");
	ChangeCharacterAddressGroup(ch, sBLoc, sBGrp, sBLct);
	if (!IsEntity(ch)) { Trace("COOP s49r: the officer " + ch.id + " has no body after the change"); return; }
	TeleportCharacterToPosAy(ch, fBX, fBY, fBZ, fBA);
	if (CheckAttribute(ch, "CoopDrv"))
	{
		LAi_SetActorType(ch);
		SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "SetFightWOWeapon", false);
	}
	DeleteAttribute(ch, "CoopAnimSeq");
	DeleteAttribute(ch, "CoopAnimCur");
	DeleteAttribute(ch, "CoopClearAt");
	DeleteAttribute(ch, "CoopFightTry");
	DeleteAttribute(ch, "CoopBlkOn");
	DeleteAttribute(ch, "CoopBodyKey");		// s49t
	Trace("COOP s49r: the officer " + ch.id + " has a new body: " + ch.model + " (" + ch.model.animation + ")");
}

void CoopLand_ReEquip()
{
	int wID = GetEventData();
	int iChar = CoopLand_OffChr(wID);
	if (iChar < 0) { return; }
	ref ch = &Characters[iChar];
	if (!IsEntity(ch)) { return; }
	string sB = "";
	string sG = "";
	if (CheckAttribute(ch, "equip.blade")) { sB = ch.equip.blade; }
	if (CheckAttribute(ch, "equip.gun")) { sG = ch.equip.gun; }
	if (sB != "")
	{
		RemoveCharacterEquip(ch, BLADE_ITEM_TYPE);
		EquipCharacterByItem(ch, sB);
	}
	if (sG != "")
	{
		RemoveCharacterEquip(ch, GUN_ITEM_TYPE);
		EquipCharacterByItem(ch, sG);
		CoopLand_MushForce(ch, sG);		// s50d: the double musket is refused to a musketeer NPC by single player
	}
	CoopLand_MushAngles();		// s49h
	NetLand_MushHand(ch);
}

// s49h: the turn of the musket in the right hand. net\Land.c sets these globals when a land duel starts (their start values
// do not reach the game): on the host they were 0 0 0, the musket of a skin without a twin lay crooked in the officer's hand
void CoopLand_MushAngles()
{
	iNetLandMushRX = NET_LAND_MUSH_RX;
	iNetLandMushRY = NET_LAND_MUSH_RY;
	iNetLandMushRZ = NET_LAND_MUSH_RZ;
}

// the player leaves: the things of the net loadout go, the skin and the things of the save come back
void CoopLand_OffUndress(ref ch)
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
		for (i=0; i<=iLen; i++)
		{
			bool bEnd = false;
			if (i == iLen) { bEnd = true; }
			else { if (strcut(sGave, i, i) == ",") { bEnd = true; } }
			if (!bEnd) { continue; }
			if (i > iFrom)
			{
				string sIt = strcut(sGave, iFrom, i - 1);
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
	string sOldB = ch.CoopDress.blade;
	string sOldG = ch.CoopDress.gun;
	if (sOldB != "") { if (CheckCharacterItem(ch, sOldB)) { EquipCharacterByItem(ch, sOldB); } }
	if (sOldG != "") { if (CheckCharacterItem(ch, sOldG)) { EquipCharacterByItem(ch, sOldG); } }
	NetLand_MushUntie(ch);
	DeleteAttribute(ch, "NetLandMushTie");
	DeleteAttribute(ch, "CoopDress");
	if (IsEntity(ch)) { Characters_RefreshModel(ch); }
	Trace("COOP s49g: the officer " + ch.id + " has his things of the save again");
}

// ------------------------------------------------------------------------------------------------
// s49g: "Урон от своих" (CoopHost_FF of CoopHost.c)
// ------------------------------------------------------------------------------------------------
int iCoopHostHitSeq = 0;

// a blow / a shot of a player: on the host (his health; no death by a friend: the hero of the save would end the game) or
// on another officer (to his player, like the server of a duel)
void CoopLand_OnFriendHit(int wAtt, int wVic, int iDmg, int iDmgB, int iView, int iKind, int iSeq)
{
	if (!CoopHost_FF()) { return; }
	// the packet goes twice
	if (CheckAttribute(&NSClients[wAtt], "Coop.HitSeq"))
	{
		if (sti(NSClients[wAtt].Coop.HitSeq) == iSeq)
		{
			int iSeqAgo = Net_GetTickCount() - sti(NSClients[wAtt].Coop.HitSeqAt);
			if (iSeqAgo >= 0 && iSeqAgo < 2000) { return; }
		}
	}
	NSClients[wAtt].Coop.HitSeq = iSeq;
	NSClients[wAtt].Coop.HitSeqAt = Net_GetTickCount();
	if (wVic == CH_HOST_ID) { CoopLand_HostTakeHit(wAtt, iDmg, iDmgB, iView, iKind); return; }		// s50l: the view word too
	if (wVic < 0 || wVic >= COOP_MAXCLIENTS || wVic == wAtt) { return; }
	if (!CoopLand_InGen(wVic)) { if (!CoopSolo_Peer(wAtt, wVic)) { return; } }		// s72: or both in one own location
	if (CoopLand_IsGod(wVic)) { return; }		// s49j
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_LAND);
	NMAddByte(iSMsg, CH_LAND_HIT_R);
	NMAddClientID(iSMsg, wAtt);
	NMAddWord(iSMsg, iDmg);
	NMAddWord(iSMsg, iDmgB);
	NMAddWord(iSMsg, iView);
	NMAddByte(iSMsg, iKind);
	NMAddByte(iSMsg, iSeq);
	NetServer_SendMessage(wVic, iSMsg, false);
	NetServer_SendMessage(wVic, iSMsg, false);
	NMDelete(iSMsg);
}

// s50l: a blow / a shot of a player on the host as the hero of a land duel takes it (net\Land.c NetLand_ApplyHit): what the
// player saw (iView: 1 the block, 2 the dodge, 3 the feint, + 4 a break blow, + 16 * the variant of the hit, + 64 Sliding) or
// the defence of the host now counts; the result goes back to the player (NSC_LAND_HITRES_R, as from the victim of a duel).
// A blow in the block plays the block hit also with no damage (the return came before the reaction)
void CoopLand_HostTakeHit(int wAtt, int iDmg, int iDmgB, int iView, int iKind)
{
	if (LAi_IsDead(pchar)) { return; }
	if (CheckAttribute(pchar, "CoopGod")) { return; }		// s49m: the immortality of the admin menu
	int iNow = Net_GetTickCount();
	int iSeen = iView - (iView / 4) * 4;
	int iV4 = iView / 4;
	bool bBreak = false;
	if (iV4 - (iV4 / 2) * 2 == 1) { bBreak = true; }
	int iV16 = iView / 16;
	int iHitVIn = iV16 - (iV16 / 4) * 4;		// the variant of the hit reaction chosen by the player (0: none)
	int iV64 = iView / 64;
	bool bPierce = false;		// the perk Sliding of the player: a blow into the block does its full damage
	if (iV64 - (iV64 / 2) * 2 == 1) { bPierce = true; }
	int iOwn = 0;
	int iRes = CH_RES_HIT;
	if (iKind == 0)
	{
		iOwn = CoopLand_HostDefence(iNow);
		if (iOwn == 2 || iSeen == 2) { iRes = CH_RES_PARRY; }
		if (iRes == CH_RES_HIT)
		{
			if (iOwn == 3 || iSeen == 3) { iRes = CH_RES_FEINT; }
		}
		if (iRes == CH_RES_HIT && !bBreak)
		{
			if (iOwn == 1 || iSeen == 1) { iRes = CH_RES_BLOCK; }
		}
	}
	int iPkL = SendMessage(pchar, "ls", MSG_CHARACTER_EX_MSG, "GetFightState");
	Trace("COOP s50l: the host is hit by " + NSClients[wAtt].NickName + ": " + iDmg + "/" + iDmgB + " kind " + iKind + " seen " + iView + " own " + iOwn + " result " + CoopLand_ResName(iRes) + " state " + (iPkL - (iPkL / 256) * 256) + " hp " + LAi_GetCharacterHP(pchar));
	// s50m: his blow came right after a clean hit of the host on him: it went through his hit reaction (both blows were on the
	// way at once). A miss, as his game does with a blow of the host after his own clean hit (net\Land.c NetLand_RaceMiss)
	if (iRes == CH_RES_HIT)
	{
		if (CoopLand_HostRace(wAtt, iNow))
		{
			CoopLand_SendHostRes(wAtt, CH_RES_MISS);
			return;
		}
	}
	CoopLand_SendHostRes(wAtt, iRes);
	if (iRes == CH_RES_PARRY) { return; }		// the dodge: no damage, the player is thrown back on his screen
	if (iRes == CH_RES_FEINT) { CoopLand_HostCounter(); return; }		// the feint: no damage, the host strikes back
	int iD = iDmg;
	if (iRes == CH_RES_BLOCK)
	{
		LAi_CharacterPlaySound(pchar, "fgt_collision");
		CoopLand_HostFightReact(14, 0, "block_hit", CH_T_BLOCKHIT);
		iD = iDmgB;
		if (bPierce && iDmg > iDmgB) { iD = iDmg; }
	}
	if (iD <= 0) { return; }
	float fHP = LAi_GetCharacterHP(pchar);
	float fMax = LAi_GetCharacterMaxHP(pchar);
	float fNew = fHP - makefloat(iD);
	if (fNew < 1.0)
	{
		// s50h: the friend kills the host (the switch of the friendly fire): the death of the game, the coop goes on as with
		// the death by an NPC (CoopHost_Died, the menu of the dead host, the players can get him up)
		LAi_SetHP(pchar, 0.0, fMax);
		LAi_CheckKillCharacter(pchar);
		if (LAi_IsDead(pchar))
		{
			Log_Info(NSClients[wAtt].NickName + " убил вас");
			CoopHost_ChatSys("Кооп: " + NSClients[wAtt].NickName + " убил хоста");
			Trace("COOP s50h: the host is killed by " + NSClients[wAtt].NickName + " (" + iD + ")");
			return;
		}
		fNew = 1.0;
	}
	// s50l: the blood and the health of the game, as a hit of an NPC (not when the hit was cut to 1 hp: it would give 0)
	if (iRes == CH_RES_HIT && fHP - makefloat(iD) >= 1.0) { LAi_ApplyCharacterDamage(pchar, iD); }
	LAi_SetHP(pchar, fNew, fMax);
	if (iRes == CH_RES_HIT)
	{
		if (iKind == 1) { CoopLand_HostFightReact(12, 0, "hit_fire", CH_T_HIT); }
		else
		{
			if (bBreak && iOwn == 1) { CoopLand_HostFightReact(15, 0, "block_break", CH_T_HIT); }
			else
			{
				// the reaction that plays now is not taken again (the second blow of a round blow gets another one)
				int iHV = rand(2);
				string sHA = CoopLand_GetAnim(pchar, 0);
				if (sHA == "hit_attack_" + (iHV + 1))
				{
					iHV = iHV + 1;
					if (iHV > 2) { iHV = 0; }
				}
				if (iHitVIn >= 1 && iHitVIn <= 3) { iHV = iHitVIn - 1; }		// the player has chosen it (his puppet of the host plays it)
				CoopLand_HostFightReact(8, iHV, "hit_attack_" + (iHV + 1), CH_T_HIT);
			}
		}
	}
	Trace("COOP s49g: the host takes " + iD + " from " + NSClients[wAtt].NickName + ", hp " + fNew);
}

// the blows of the host: the game of the host does not hit his own officers (one group). With the switch on, a blow / shot of
// the host that is begun with an officer in front of him is a hit of the puppet of the host on the screen of that player
// (NSC_LAND_HIT_R of CH_HOST_ID: his game decides the block, the dodge and the reach, as with the blows of the duel)
void CoopLand_HostBlowCheck()
{
	if (!CoopHost_FF()) { sCoopHostBlowAnim = ""; return; }
	string sA = CoopLand_GetAnim(pchar, 2);
	if (sA == "") { sA = CoopLand_GetAnim(pchar, 0); }
	bool bBlow = false;
	if (findSubStr(sA, "attack_", 0) == 0) { bBlow = true; }
	// s50m: a feint is no blow (it hurt the player 425 ms after it began, before the counter blow); attack_feintc_N is one
	if (findSubStr(sA, "attack_feint_", 0) == 0) { bBlow = false; }
	bool bShot = false;
	if (findSubStr(sA, "Shot", 0) == 0) { bShot = true; }
	if (findSubStr(sA, "shot", 0) == 0) { bShot = true; }
	if (!bBlow && !bShot) { sCoopHostBlowAnim = ""; return; }
	if (sA == sCoopHostBlowAnim) { return; }
	sCoopHostBlowAnim = sA;
	// s50h: the blow is taken at the touch of the blade (300 ms: the player took it before the puppet of the host had swung)
	bool bHMush = false;
	string sHAni = "";
	if (CheckAttribute(pchar, "model.animation")) { sHAni = pchar.model.animation; }
	if (findSubStr(sHAni, "mush", 0) >= 0) { bHMush = true; }
	if (bShot) { return; }		// s50l: the shot goes at the fire of the game (CoopLand_OnFire -> CoopLand_HostShotFired)
	int iDelay = NetLand_NpcSwingMs(sA, bHMush);
	PostEvent("CoopLand_HostBlow", iDelay, "sl", sA, CoopLand_Gen());
}

void CoopLand_HostBlow()
{
	string sA = GetEventData();
	int iGen = GetEventData();
	if (iGen != CoopLand_Gen() || !CoopLand_IsOn() || !CoopHost_FF()) { return; }
	CoopLand_HostBlowDo(sA);
}

// s50l: the blow at the touch of the blade (CoopLand_HostBlow), the shot at the fire of the game (CoopLand_HostShotFired)
void CoopLand_HostBlowDo(string sA)
{
	if (LAi_IsDead(pchar)) { return; }
	bool bPred = false;		// the host is thrown back by the dodge / the feint of a player already
	bool bShot = false;
	if (findSubStr(sA, "hot", 0) >= 0) { bShot = true; }
	string sType = "fast";
	if (findSubStr(sA, "force", 0) >= 0) { sType = "force"; }
	if (findSubStr(sA, "round", 0) >= 0) { sType = "round"; }
	if (findSubStr(sA, "break", 0) >= 0) { sType = "break"; }
	if (findSubStr(sA, "feint", 0) >= 0) { sType = "feintc"; }
	float fHX = 0.0;
	float fHY = 0.0;
	float fHZ = 0.0;
	float fHAy = 0.0;
	GetCharacterPos(pchar, &fHX, &fHY, &fHZ);
	GetCharacterAy(pchar, &fHAy);
	float fFX = sin(fHAy);
	float fFZ = cos(fHAy);
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopLand_InGen(i)) { continue; }
		if (!CheckAttribute(&NSClients[i], "Coop.Loaded")) { continue; }
		if (sti(NSClients[i].Coop.Loaded) != CoopLand_Gen()) { continue; }
		if (CheckAttribute(&NSClients[i], "Coop.Dead")) { if (sti(NSClients[i].Coop.Dead) == CoopLand_Gen()) { continue; } }
		int iChar = CoopLand_OffChr(i);
		if (iChar < 0) { continue; }
		ref ch = &Characters[iChar];
		if (!IsEntity(ch)) { continue; }
		float fX = 0.0;
		float fY = 0.0;
		float fZ = 0.0;
		GetCharacterPos(ch, &fX, &fY, &fZ);
		float fDX = fX - fHX;
		float fDZ = fZ - fHZ;
		float fDY = fY - fHY;
		float fDist = sqrt(fDX * fDX + fDZ * fDZ);
		if (fDY > 2.0 || fDY < -2.0) { continue; }
		if (fDist < 0.05) { continue; }
		float fDot = (fDX * fFX + fDZ * fFZ) / fDist;
		float fD = 0.0;
		float fDB = 0.0;
		int iKind = 0;
		int iView = 0;		// s50l: what the host sees of the player (the view word of a duel)
		if (bShot)
		{
			if (fDist > 30.0 || fDot < 0.97) { continue; }
			fD = LAi_GunCalcDamage(pchar, ch);
			fDB = fD;
			iKind = 1;
		}
		else
		{
			if (fDist > 2.6 || fDot < 0.3) { continue; }
			fD = LAi_CalcDamageForBlade(pchar, ch, sType, false);
			fDB = LAi_CalcDamageForBlade(pchar, ch, sType, true);
			iView = CoopLand_HostSeen(i, sType);		// s50l
			if (!bPred) { bPred = CoopLand_HostPred(i, iView); }
		}
		CoopLand_SendHostHit(i, fD, fDB, iKind, iView);
	}
}

void CoopLand_SendHostHit(int wID, float fD, float fDB, int iKind, int iView)
{
	if (CoopLand_IsGod(wID)) { return; }		// s49j
	int iD = makeint(fD + 0.5);
	int iDB = makeint(fDB + 0.5);
	if (iD <= 0 && iDB <= 0) { return; }
	if (iDB > iD) { iDB = iD; }
	iCoopHostHitSeq = iCoopHostHitSeq + 1;
	if (iCoopHostHitSeq > 255) { iCoopHostHitSeq = 0; }
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_LAND);
	NMAddByte(iSMsg, CH_LAND_HIT_R);
	NMAddClientID(iSMsg, CH_HOST_ID);
	NMAddWord(iSMsg, iD);
	NMAddWord(iSMsg, iDB);
	NMAddWord(iSMsg, iView);		// s50l: the view word of a duel (it was 0)
	NMAddByte(iSMsg, iKind);
	NMAddByte(iSMsg, iCoopHostHitSeq);
	NetServer_SendMessage(wID, iSMsg, false);
	NetServer_SendMessage(wID, iSMsg, false);
	NMDelete(iSMsg);
	Trace("COOP s49g: the blow of the host on " + NSClients[wID].NickName + ": " + iD + " / " + iDB + " view " + iView + " kind " + iKind);
	// s50m: the time of the blow (half a ping by its answer, CoopLand_HostHitRes) and of a clean hit (CoopLand_HostRace)
	NSClients[wID].Coop.HSentAt = Net_GetTickCount();
	if (iView - (iView / 4) * 4 == 0) { NSClients[wID].Coop.HRaceAt = Net_GetTickCount(); }
}

// s49p: what hit the officer just now (Location_CharacterAttack / Location_CharacterFire: CoopLand_OnAttack / CoopLand_OnFire):
// 1 a shot, 2 a break, 0 another blade blow
int CoopLand_NpcBlowKind(ref ch, int iNow)
{
	int iAgoK;
	if (CheckAttribute(ch, "CoopNpcShotAt"))
	{
		iAgoK = iNow - sti(ch.CoopNpcShotAt);
		DeleteAttribute(ch, "CoopNpcShotAt");
		if (iAgoK >= 0 && iAgoK < 500) { return 1; }
	}
	if (CheckAttribute(ch, "CoopNpcAtkT"))
	{
		iAgoK = iNow - sti(ch.CoopNpcAtkAt);
		if (iAgoK >= 0 && iAgoK < 500) { if (ch.CoopNpcAtkT == "break") { return 2; } }
	}
	return 0;
}

void CoopLand_SendNpcHit(int wID, int iD, int iDB, int iKind)
{
	CoopLand_SendNpcHitV(wID, iD, iDB, iKind, 0);
}

// s49v: the view word of a blade blow tells the NPC (its place k + 1 in the high byte) and the kind of its swing (bits 4..6): the
// client takes the blow when the blade of its copy gets to the hero there (net\LandNpc.c NetLand_NpcHitSched); bits 0 and 2 as before
void CoopLand_SendNpcHitV(int wID, int iD, int iDB, int iKind, int iView)
{
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_LAND);
	NMAddByte(iSMsg, CH_LAND_NPCHIT_R);
	NMAddWord(iSMsg, iD);
	NMAddWord(iSMsg, iDB);
	NMAddWord(iSMsg, iView);
	NMAddByte(iSMsg, iKind);
	NetServer_SendMessage(wID, iSMsg, true);
	NMDelete(iSMsg);
	Trace("COOP s49f: the officer of " + NSClients[wID].NickName + " is hit: " + iD + " / " + iDB + " kind " + iKind + " view " + iView);
}

// s49v: the NPC that struck the officer just now (CoopLand_OnAttack) and the kind of its blow, for the client
int CoopLand_NpcHitView(ref chO)
{
	if (!CheckAttribute(chO, "CoopNpcAtkIdx")) { return 0; }
	string sCV = "c" + sti(chO.CoopNpcAtkIdx);
	if (!CheckAttribute(&CoopLandH, "Npc." + sCV)) { return 0; }
	int kV = sti(CoopLandH.Npc.(sCV));
	if (kV < 0 || kV >= CH_NPC_MAX) { return 0; }
	int iTyV = 0;
	if (CheckAttribute(chO, "CoopNpcAtkT")) { iTyV = CoopLand_NpcAtkType(chO.CoopNpcAtkT); }
	return iTyV * 16 + (kV + 1) * 256;
}

// the kind of a blow (Location_CharacterAttack) as net\LandNpc.c NetLand_NpcSwingType: 1 fast, 2 force, 3 round, 4 break, 5 the
// counter blow of a feint, 6 a feint
int CoopLand_NpcAtkType(string sT)
{
	if (sT == "fast") { return 1; }
	if (sT == "force") { return 2; }
	if (sT == "round") { return 3; }
	if (sT == "break") { return 4; }
	if (sT == "feintc") { return 5; }
	if (sT == "feint") { return 6; }
	return 0;
}

// ------------------------------------------------------------------------------------------------
// the NPC of the location (the host part of net\LandNpc.c, sent by the server itself)
// ------------------------------------------------------------------------------------------------
bool CoopLand_NpcCandidate(int iChr)
{
	if (iChr < 0 || iChr >= TOTAL_CHARACTERS) { return false; }
	if (iChr == GetMainCharacterIndex()) { return false; }
	ref ch = &Characters[iChr];
	if (!IsEntity(ch)) { return false; }
	if (CheckAttribute(ch, "CoopNick")) { return false; }		// an officer of a player: his puppet is there
	if (CheckAttribute(ch, "NetLandSkin")) { return false; }
	if (CheckAttribute(ch, "NetLandNpcPup")) { return false; }
	if (!CoopLand_NpcHere(ch, iChr)) { return false; }		// s49l
	if (!CheckAttribute(ch, "model")) { return false; }
	if (ch.model == "") { return false; }
	return true;
}

int CoopLand_NpcChr(int k)
{
	string sK = "k" + k;
	if (!CheckAttribute(&CoopLandH, "Npc." + sK)) { return -1; }
	int iChr = sti(CoopLandH.Npc.(sK));
	if (iChr < 0 || iChr >= TOTAL_CHARACTERS) { return -1; }
	if (!IsEntity(&Characters[iChr])) { return -1; }
	return iChr;
}

void CoopLand_NpcScan()
{
	int k, i, iChr, iOld, kFree;
	string sK, sHas;
	int iNum = sti(CoopLandH.Npc.num);
	for (k=0; k<iNum; k++)
	{
		sK = "k" + k;
		if (!CheckAttribute(&CoopLandH, "Npc." + sK)) { continue; }
		iOld = sti(CoopLandH.Npc.(sK));
		if (iOld < 0) { continue; }
		if (CoopLand_NpcCandidate(iOld)) { continue; }
		DeleteAttribute(&CoopLandH, "Npc.c" + iOld);
		CoopLandH.Npc.(sK) = -1;
	}
	for (i=0; i<LAi_numloginedcharacters; i++)
	{
		iChr = LAi_loginedcharacters[i];
		if (!CoopLand_NpcCandidate(iChr)) { continue; }
		sHas = "c" + iChr;
		if (CheckAttribute(&CoopLandH, "Npc." + sHas)) { continue; }
		if (LAi_IsDead(&Characters[iChr])) { continue; }
		kFree = -1;
		for (k=0; k<iNum; k++)
		{
			sK = "k" + k;
			if (!CheckAttribute(&CoopLandH, "Npc." + sK)) { kFree = k; break; }
			if (sti(CoopLandH.Npc.(sK)) < 0) { kFree = k; break; }
		}
		if (kFree < 0 && iNum < CH_NPC_MAX) { kFree = iNum; iNum++; }
		// s49u: the list is full (the bodies lie, the game makes new soldiers): the place of the oldest body goes to the new
		// NPC, an angry one takes the place of the calm NPC farthest from the players (the soldiers fought the player unseen)
		if (kFree < 0) { kFree = CoopLand_NpcOldestBody(iNum); }
		if (kFree < 0)
		{
			if (CoopLand_NpcAngry(&Characters[iChr])) { kFree = CoopLand_NpcFarCalm(iNum); }
		}
		if (kFree < 0) { kFree = CoopLand_NpcNearSwap(iChr, iNum); }		// s64: a quest NPC / one near a player
		if (kFree < 0)
		{
			if (!bCoopNpcFullLog) { bCoopNpcFullLog = true; Trace("COOP s49k: the list of the NPC is full (" + CH_NPC_MAX + "): " + Characters[iChr].id + " is not sent"); }
			continue;
		}
		sK = "k" + kFree;
		if (CheckAttribute(&CoopLandH, "Npc." + sK))
		{
			iOld = sti(CoopLandH.Npc.(sK));
			if (iOld >= 0)
			{
				DeleteAttribute(&CoopLandH, "Npc.c" + iOld);
				if (iCoopNpcSwapLog < 40) { iCoopNpcSwapLog++; Trace("COOP s49u: the place " + kFree + " of " + Characters[iOld].id + " goes to the new NPC " + Characters[iChr].id + " (" + Characters[iChr].model + ")"); }
			}
		}
		DeleteAttribute(&CoopLandH, "Npc.d" + kFree);
		DeleteAttribute(&CoopLandH, "Npc.s" + kFree);
		CoopLandH.Npc.(sHas) = kFree;
		CoopLandH.Npc.(sK) = iChr;
		iCoopNpcAdded++;		// s49k
		if (CoopLandH.Npc.num != "0") { Trace("COOP s49k: a new NPC " + Characters[iChr].id + " (" + Characters[iChr].model + ") goes to the clients as " + kFree); }
	}
	CoopLandH.Npc.num = iNum;
}

// s49u: the place of the body that has lain longest (CoopLand_NpcStateNow keeps the time of the death), -1: none
int CoopLand_NpcOldestBody(int iNum)
{
	int kBest = -1;
	int iBestT = 0;
	int iNowB = Net_GetTickCount();
	int iCB = -1;
	int iAgoB = 0;
	string sDB;
	for (int k=0; k<iNum; k++)
	{
		iCB = CoopLand_NpcChr(k);
		if (iCB < 0) { continue; }
		if (!LAi_IsDead(&Characters[iCB])) { continue; }
		iAgoB = 0;
		sDB = "d" + k;
		if (CheckAttribute(&CoopLandH, "Npc." + sDB)) { iAgoB = iNowB - sti(CoopLandH.Npc.(sDB)); }
		if (iAgoB < 0) { iAgoB = 0; }
		if (kBest < 0 || iAgoB > iBestT) { kBest = k; iBestT = iAgoB; }
	}
	return kBest;
}

// s49u: the place of the living calm NPC that is farthest from the host and the officers, -1: none
int CoopLand_NpcFarCalm(int iNum)
{
	int kBest = -1;
	float fBestF = -1.0;
	float fDF = 0.0;
	int iCF = -1;
	for (int k=0; k<iNum; k++)
	{
		iCF = CoopLand_NpcChr(k);
		if (iCF < 0) { continue; }
		if (LAi_IsDead(&Characters[iCF])) { continue; }
		if (CoopLand_NpcAngry(&Characters[iCF])) { continue; }
		fDF = CoopLand_NpcNearPl(&Characters[iCF]);
		if (fDF > fBestF) { kBest = k; fBestF = fDF; }
	}
	return kBest;
}

// s49u: the square of the distance of a character to the nearest of the host and the officers of the players
float CoopLand_NpcNearPl(ref chN)
{
	float fNX = 0.0;
	float fNY = 0.0;
	float fNZ = 0.0;
	GetCharacterPos(chN, &fNX, &fNY, &fNZ);
	float fPX = 0.0;
	float fPY = 0.0;
	float fPZ = 0.0;
	GetCharacterPos(pchar, &fPX, &fPY, &fPZ);
	float fBestN = (fNX - fPX) * (fNX - fPX) + (fNZ - fPZ) * (fNZ - fPZ);
	float fDN = 0.0;
	int iON = -1;
	for (int w=0; w<COOP_MAXCLIENTS; w++)
	{
		iON = CoopLand_OffChr(w);
		if (iON < 0) { continue; }
		if (!IsEntity(&Characters[iON])) { continue; }
		GetCharacterPos(&Characters[iON], &fPX, &fPY, &fPZ);
		fDN = (fNX - fPX) * (fNX - fPX) + (fNZ - fPZ) * (fNZ - fPZ);
		if (fDN < fBestN) { fBestN = fDN; }
	}
	return fBestN;
}

string CoopLand_NpcBlade(ref ch)
{
	string sB = GetCharacterEquipByGroup(ch, BLADE_ITEM_TYPE);
	if (sB == "unarmed") { return ""; }
	return CoopLand_BaseItem(sB);
}

void CoopLand_NpcSendList()
{
	int k, j, iEnd, iCnt, iChr, iSMsg;
	float fX, fY, fZ, fAy, fH;
	string sAni, sSex;
	CoopLand_NpcScan();
	int iNum = sti(CoopLandH.Npc.num);
	if (iNum <= 0) { return; }
	k = 0;
	while (k < iNum)
	{
		iEnd = k + CH_NPC_CHUNK;
		if (iEnd > iNum) { iEnd = iNum; }
		iCnt = 0;
		for (j=k; j<iEnd; j++) { if (CoopLand_NpcChr(j) >= 0) { iCnt++; } }
		if (iCnt > 0)
		{
			iSMsg = NMCreate();
			NMAddByte(iSMsg, CH_NC_LAND);
			NMAddByte(iSMsg, CH_LAND_NPCLIST_R);
			NMAddWord(iSMsg, CoopLand_Gen());
			NMAddByte(iSMsg, iNum);
			NMAddByte(iSMsg, iCnt);
			for (j=k; j<iEnd; j++)
			{
				iChr = CoopLand_NpcChr(j);
				if (iChr < 0) { continue; }
				ref ch = &Characters[iChr];
				fX = 0.0;
				fY = 0.0;
				fZ = 0.0;
				fAy = 0.0;
				GetCharacterPos(ch, &fX, &fY, &fZ);
				GetCharacterAy(ch, &fAy);
				sAni = "man";
				if (CheckAttribute(ch, "model.animation")) { sAni = ch.model.animation; }
				sSex = "man";
				if (CheckAttribute(ch, "sex")) { sSex = ch.sex; }
				fH = 1.8;
				if (CheckAttribute(ch, "model.height")) { fH = stf(ch.model.height); }
				NMAddByte(iSMsg, j);
				NMAddString(iSMsg, ch.model, 24);
				NMAddString(iSMsg, sAni, 16);
				NMAddString(iSMsg, sSex, 8);
				NMAddString(iSMsg, CoopLand_NpcBlade(ch), 20);
				NMAddFloat(iSMsg, fH);
				NMAddFloat(iSMsg, fX);
				NMAddFloat(iSMsg, fY);
				NMAddFloat(iSMsg, fZ);
				NMAddFloat(iSMsg, fAy);
			}
			CoopLand_SendLoaded(iSMsg);
			NMDelete(iSMsg);
		}
		k = iEnd;
	}
}

// to the players who have loaded the location
void CoopLand_SendLoaded(int iSMsg)
{
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopLand_InGen(i)) { continue; }
		if (!CheckAttribute(&NSClients[i], "Coop.Loaded")) { continue; }
		if (sti(NSClients[i].Coop.Loaded) != CoopLand_Gen()) { continue; }
		NetServer_SendMessage(i, iSMsg, false);
	}
}

bool CoopLand_NpcAngry(ref ch)
{
	if (LAi_IsDead(ch)) { return false; }
	return LAi_group_IsEnemy(ch, pchar);
}

bool CoopLand_NpcStateNow(int k, bool bAll)
{
	int iChr = CoopLand_NpcChr(k);
	if (iChr < 0) { return false; }
	ref ch = &Characters[iChr];
	float fX = 0.0;
	float fY = 0.0;
	float fZ = 0.0;
	float fAy = 0.0;
	GetCharacterPos(ch, &fX, &fY, &fZ);
	GetCharacterAy(ch, &fAy);
	int iFl = 0;
	if (SendMessage(ch, "ls", MSG_CHARACTER_EX_MSG, "IsFightMode") != 0) { iFl = iFl + 1; }
	string sAct = "";
	int iHP = 0;
	int iEny = 0;
	string sDk = "d" + k;		// s49u: the time of the death (CoopLand_NpcOldestBody)
	if (LAi_IsDead(ch))
	{
		iFl = iFl + 2;
		if (!CheckAttribute(&CoopLandH, "Npc." + sDk)) { CoopLandH.Npc.(sDk) = Net_GetTickCount(); }
	}
	else
	{
		DeleteAttribute(&CoopLandH, "Npc." + sDk);
		sAct = CoopLand_GetAnim(ch, 0);
		if (CoopLand_NpcAngry(ch)) { iFl = iFl + 4; }
		iHP = makeint(LAi_GetCharacterRelHP(ch) * 100.0 + 0.5);
		iEny = makeint(LAi_GetCharacterRelEnergy(ch) * 20.0 + 0.5) * 5;
		if (iHP < 0) { iHP = 0; }
		if (iHP > 100) { iHP = 100; }
		if (iEny < 0) { iEny = 0; }
		if (iEny > 100) { iEny = 100; }
	}
	if (strlen(sAct) > 19) { sAct = ""; }
	string sS = "s" + k;
	bool bSend = bAll;
	if (!CheckAttribute(&CoopLandH, "Npc." + sS + ".x")) { bSend = true; }
	else
	{
		aref aO;
		makearef(aO, CoopLandH.Npc.(sS));
		float fD = CoopLand_FAbs(fX - stf(aO.x)) + CoopLand_FAbs(fY - stf(aO.y)) + CoopLand_FAbs(fZ - stf(aO.z));
		if (fD > 0.02) { bSend = true; }
		if (CoopLand_FAbs(fAy - stf(aO.ay)) > 0.03) { bSend = true; }
		if (sti(aO.fl) != iFl) { bSend = true; }
		if (aO.act != sAct) { bSend = true; }
		if (sti(aO.hp) != iHP) { bSend = true; }
		if (sti(aO.eny) != iEny) { bSend = true; }
	}
	CoopLandH.Npc.(sS).nx = fX;
	CoopLandH.Npc.(sS).ny = fY;
	CoopLandH.Npc.(sS).nz = fZ;
	CoopLandH.Npc.(sS).nay = fAy;
	CoopLandH.Npc.(sS).nfl = iFl;
	CoopLandH.Npc.(sS).nact = sAct;
	CoopLandH.Npc.(sS).nhp = iHP;
	CoopLandH.Npc.(sS).neny = iEny;
	return bSend;
}

void CoopLand_NpcAddState(int iSMsg, int k)
{
	string sS = "s" + k;
	aref aS;
	makearef(aS, CoopLandH.Npc.(sS));
	aS.x = aS.nx;
	aS.y = aS.ny;
	aS.z = aS.nz;
	aS.ay = aS.nay;
	aS.fl = aS.nfl;
	aS.act = aS.nact;
	aS.hp = aS.nhp;
	aS.eny = aS.neny;
	NMAddByte(iSMsg, k);
	NMAddFloat(iSMsg, stf(aS.x));
	NMAddFloat(iSMsg, stf(aS.y));
	NMAddFloat(iSMsg, stf(aS.z));
	NMAddFloat(iSMsg, stf(aS.ay));
	NMAddByte(iSMsg, sti(aS.fl));
	NMAddByte(iSMsg, sti(aS.hp));
	NMAddByte(iSMsg, sti(aS.eny));
	NMAddString(iSMsg, aS.act, 20);
}

void CoopLand_NpcSendStates(bool bAll)
{
	int j, k, iEnd, iSMsg;
	int iNum = sti(CoopLandH.Npc.num);
	if (iNum <= 0) { return; }
	int iList[CH_NPC_MAX];
	int iCnt = 0;
	for (j=0; j<iNum; j++)
	{
		if (iCnt >= CH_NPC_MAX) { break; }
		if (CoopLand_NpcStateNow(j, bAll)) { iList[iCnt] = j; iCnt++; }
	}
	k = 0;
	while (k < iCnt)
	{
		iEnd = k + CH_NPC_CHUNK;
		if (iEnd > iCnt) { iEnd = iCnt; }
		iSMsg = NMCreate();
		NMAddByte(iSMsg, CH_NC_LAND);
		NMAddByte(iSMsg, CH_LAND_NPCSTATE_R);
		NMAddWord(iSMsg, CoopLand_Gen());
		NMAddByte(iSMsg, iEnd - k);
		for (j=k; j<iEnd; j++) { CoopLand_NpcAddState(iSMsg, iList[j]); }
		CoopLand_SendLoaded(iSMsg);
		NMDelete(iSMsg);
		k = iEnd;
	}
}

// s87: the mod "physhit" pushes the body of an NPC that this blow of an officer kills (Phy_AnyDeath reads ch.PhyPush: the
// unit push in world space x1000 from the officer, the kind 0 blade / 1 shot, the time)
void CoopLand_PhyPush(ref ch, int iOff, int iKind)
{
	DeleteAttribute(ch, "PhyPush");
	if (iOff < 0) { return; }
	if (!IsEntity(&Characters[iOff])) { return; }
	float ex, ey, ez, ax, ah, az;
	if (!GetCharacterPos(ch, &ex, &ey, &ez)) { return; }
	if (!GetCharacterPos(&Characters[iOff], &ax, &ah, &az)) { return; }
	float dx = ex - ax;
	float dz = ez - az;
	float fL = sqrt(dx * dx + dz * dz);
	if (fL < 0.01) { return; }
	ch.PhyPush.lx = makeint(dx / fL * 1000.0);
	ch.PhyPush.lz = makeint(dz / fL * 1000.0);
	ch.PhyPush.kind = iKind;
	ch.PhyPush.t = Net_GetTickCount();
}

// the blow of an officer on an NPC: only an enemy of the host takes it (the officers do not start fights)
void CoopLand_NpcTakeHit(int wAtt, int iGen, int k, int iD, int iKind)
{
	if (iGen != CoopLand_Gen()) { return; }
	int iChr = CoopLand_NpcChr(k);
	if (iChr < 0) { return; }
	ref ch = &Characters[iChr];
	if (LAi_IsDead(ch)) { return; }
	if (!CoopLand_NpcAngry(ch))
	{
		// s49s: "Игроки инициируют бой": the blow makes the NPC an enemy as a blow of the host does in single player
		bool bStart = CoopHost_PlInit();
		if (!CheckAttribute(ch, "chr_ai.group") || !CheckAttribute(pchar, "chr_ai.group")) { bStart = false; }
		if (bStart) { if (ch.chr_ai.group == pchar.chr_ai.group) { bStart = false; } }		// the own people of the host
		if (!bStart)
		{
			Trace("COOP s49f: the blow of " + NSClients[wAtt].NickName + " on " + ch.id + " is ignored: no enemy of the host");
			return;
		}
		LAi_group_Attack(pchar, ch);
		LAi_group_UpdateTargets(ch);
		Trace("COOP s49s: " + NSClients[wAtt].NickName + " starts a fight with " + ch.id + " (" + ch.chr_ai.group + ")");
	}
	int iOff = CoopLand_OffChr(wAtt);
	if (iOff >= 0) { if (IsEntity(&Characters[iOff])) { LAi_group_Attack(&Characters[iOff], ch); } }
	if (LAi_IsImmortal(ch)) { return; }
	// s49p: the NPC takes the blow as single player shows it: its own dodge / block here, else the hit reaction (only the
	// health went before: the NPC of the host went on swinging, the fight of the two machines was out of sync)
	int iPkN = SendMessage(ch, "ls", MSG_CHARACTER_EX_MSG, "GetFightState");
	int iFSN = iPkN - (iPkN / 256) * 256;
	if (iPkN != 0 && iKind == 0)
	{
		if (iFSN == 16)
		{
			Trace("COOP s49p: " + ch.id + " dodges the blow of " + NSClients[wAtt].NickName);
			return;
		}
		if (iFSN == 13 || iFSN == 14)
		{
			LAi_CharacterPlaySound(ch, "fgt_collision");
			CoopLand_ChrReact(ch, 0, true);
			Trace("COOP s49p: " + ch.id + " blocks the blow of " + NSClients[wAtt].NickName);
			return;
		}
		// s49u: the NPC is thrown back by the feint / the dodge of a player (hit_feint 9 / hit_parry 10): the counter blow takes
		// the health, the game takes no other reaction out of these states (single player); the hit reaction cut hit_feint short
		if (iFSN == 9 || iFSN == 10)
		{
			CoopLand_PhyPush(ch, iOff, iKind);		// s87
			LAi_ApplyCharacterDamage(ch, iD);
			LAi_CheckKillCharacter(ch);
			Trace("COOP s49u: " + ch.id + " takes " + iD + " from " + NSClients[wAtt].NickName + " in the throw-back " + iFSN + ", no reaction");
			return;
		}
	}
	CoopLand_PhyPush(ch, iOff, iKind);		// s87
	LAi_ApplyCharacterDamage(ch, iD);
	LAi_CheckKillCharacter(ch);
	if (!LAi_IsDead(ch)) { CoopLand_ChrReact(ch, iKind, false); }
	Trace("COOP s49f: " + ch.id + " takes " + iD + " from " + NSClients[wAtt].NickName + ", hp " + LAi_GetCharacterHP(ch) + " state " + iFSN);
}

// ------------------------------------------------------------------------------------------------
// s49j: the blows that the game itself puts on an officer: the ones of the host are not taken from his player (the damage
// between the friends is CoopLand_HostBlow / CoopLand_OnFriendHit, "Урон от своих")
// ------------------------------------------------------------------------------------------------
void CoopLand_OnAttack()
{
	aref rAtt = GetEventData();
	aref rEn = GetEventData();
	string sAtkT = GetEventData();
	bool bAtkBlk = GetEventData();
	if (!CheckAttribute(rAtt, "index")) { return; }
	if (!CheckAttribute(rEn, "CoopDrv")) { return; }
	if (sti(rAtt.index) != GetMainCharacterIndex())
	{
		rEn.CoopNpcAtkT = sAtkT;		// s49p: the kind of the blow of an NPC (CoopLand_NpcBlowKind)
		rEn.CoopNpcAtkAt = Net_GetTickCount();
		rEn.CoopNpcAtkIdx = sti(rAtt.index);		// s49s: the NPC that has struck (CoopLand_NpcDodged)
		// s49q: the officer is immortal here: every blow goes to the player, his game decides the block / the dodge
		if (CheckAttribute(rAtt, "CoopDrv")) { return; }		// an officer of a player: CoopLand_OnFriendHit
		int iBlD = makeint(CoopLand_BladeDmg(rAtt, rEn, sAtkT, false) + 0.5);
		int iBlDB = makeint(CoopLand_BladeDmg(rAtt, rEn, sAtkT, true) + 0.5);
		if (CheckAttribute(rEn, "CoopNpcBlkD")) { iBlD = iBlD + sti(rEn.CoopNpcBlkD); }
		if (CheckAttribute(rEn, "CoopNpcBlkDB")) { iBlDB = iBlDB + sti(rEn.CoopNpcBlkDB); }
		rEn.CoopNpcBlkD = iBlD;
		rEn.CoopNpcBlkDB = iBlDB;
		return;
	}
	rEn.CoopHostHitAt = Net_GetTickCount();
}

void CoopLand_OnFire()
{
	aref rAtt = GetEventData();
	aref rEn = GetEventData();
	float fKDist = GetEventData();
	int iFound = GetEventData();
	if (CheckAttribute(rAtt, "CoopDrv")) { rAtt.CoopFireAt = Net_GetTickCount(); }		// s49k: the game fired his shot
	if (CheckAttribute(rAtt, "index")) { if (sti(rAtt.index) == GetMainCharacterIndex()) { CoopLand_HostShotFired(); } }		// s50l
	if (iFound == 0) { return; }
	if (!CheckAttribute(rAtt, "index")) { return; }
	if (sti(rAtt.index) != GetMainCharacterIndex())
	{
		if (CheckAttribute(rEn, "CoopDrv") && !CheckAttribute(rAtt, "CoopDrv"))
		{
			rEn.CoopNpcShotAt = Net_GetTickCount();		// s49p: a shot of an NPC
			int iShD = CoopLand_ShotDmg(rAtt, rEn, fKDist);		// s49q
			if (iShD > 0)
			{
				if (CheckAttribute(rEn, "CoopNpcShotD")) { iShD = iShD + sti(rEn.CoopNpcShotD); }
				rEn.CoopNpcShotD = iShD;
			}
		}
		return;
	}
	if (!CheckAttribute(rEn, "CoopDrv")) { return; }
	rEn.CoopHostHitAt = Net_GetTickCount();
}

// s49q: the damage of a blade blow of an NPC on an officer as LAi_ApplyCharacterAttackDamage counts it (no critical)
float CoopLand_BladeDmg(aref rAtt, aref rEn, string sT, bool bBlk)
{
	float fDm = LAi_CalcDamageForBlade(rAtt, rEn, sT, bBlk);
	if (IsCharacterPerkOn(rAtt, "Rush")) { fDm = fDm * 3.0; }
	if (IsCharacterPerkOn(rEn, "Rush")) { fDm = fDm * 0.5; }
	if (CheckAttribute(rAtt, "chr_ai.group") && CheckAttribute(rEn, "chr_ai.group"))
	{
		if (rAtt.chr_ai.group == rEn.chr_ai.group) { return 0.0; }
	}
	float fK = 1.0;
	if (IsCharacterPerkOn(rEn, "BasicDefense")) { fK = 0.9; }
	if (IsCharacterPerkOn(rEn, "AdvancedDefense")) { fK = 0.8; }
	if (IsCharacterPerkOn(rEn, "SwordplayProfessional")) { fK = 0.7; }
	fDm = fDm * fK;
	if (CheckAttribute(rEn, "cirassId")) { fDm = fDm * (1.0 - stf(Items[sti(rEn.cirassId)].CirassLevel)); }
	if (fDm < 0.0) { fDm = 0.0; }
	return fDm;
}

// s49q: the damage of a shot of an NPC on an officer as LAi_ApplyCharacterFireDamage counts it (0 = missed)
int CoopLand_ShotDmg(aref rAtt, aref rEn, float fKDist)
{
	float fP = LAi_GunCalcProbability(rAtt, fKDist);
	if (rand(10000) > fP * 10000) { return 0; }
	if (CheckAttribute(rEn, "cirassId"))
	{
		if (rand(1000) < stf(Items[sti(rEn.cirassId)].CirassLevel) * 500) { return 0; }
	}
	if (CheckAttribute(rAtt, "chr_ai.group") && CheckAttribute(rEn, "chr_ai.group"))
	{
		if (rAtt.chr_ai.group == rEn.chr_ai.group) { return 0; }
	}
	float fSD = LAi_GunCalcDamage(rAtt, rEn);
	if (fSD <= 0.0) { return 0; }
	return makeint(fSD + 0.5);
}

bool CoopLand_HitByHost(ref ch, int iNow)
{
	if (!CheckAttribute(ch, "CoopHostHitAt")) { return false; }
	int iAgoH = iNow - sti(ch.CoopHostHitAt);
	if (iAgoH < 0 || iAgoH >= 500) { return false; }
	if (iCoopFightLog < 40) { iCoopFightLog++; Trace("COOP s49j: the blow of the game of the host on " + ch.id + " is not taken from his player"); }
	return true;
}

bool CoopLand_IsGod(int wID)
{
	if (wID < 0 || wID >= COOP_MAXCLIENTS) { return false; }
	if (!CheckAttribute(&NSClients[wID], "Coop.God")) { return false; }
	return sti(NSClients[wID].Coop.God) == 1;
}

// s49j: the pistol of the officer after a shot: the game keeps it in the hand; the fight state is reset by a timer (net\Land.c
// NetLand_Rearm): it waits while the officer still shoots / swings, once more 800 ms later (the game does not always take it)
void CoopLand_OffRearmTick(ref ch, int iNow)
{
	if (!CheckAttribute(ch, "CoopRearmAt")) { return; }
	if (iNow - sti(ch.CoopRearmAt) < 0) { return; }
	int iTry = 0;
	if (CheckAttribute(ch, "CoopRearmTry")) { iTry = sti(ch.CoopRearmTry); }
	string sCurR = "";
	if (CheckAttribute(ch, "CoopAnimCur")) { sCurR = ch.CoopAnimCur; }
	bool bBusyR = false;
	if (findSubStr(sCurR, "hot", 0) >= 0) { bBusyR = true; }
	if (CoopLand_AnimKind(sCurR) == 2) { bBusyR = true; }
	if (bBusyR)
	{
		if (iTry == 100) { DeleteAttribute(ch, "CoopRearmAt"); return; }
		if (iTry < 8)
		{
			ch.CoopRearmAt = iNow + 300;
			ch.CoopRearmTry = iTry + 1;
			return;
		}
	}
	SendMessage(ch, "lsll", MSG_CHARACTER_EX_MSG, "SetFightState", 0, 0);
	if (iCoopFightLog < 40) { iCoopFightLog++; Trace("COOP s49j: the officer " + ch.id + " after the shot: reset (try " + iTry + "), animation " + sCurR); }
	if (iTry < 100)
	{
		ch.CoopRearmAt = iNow + 800;
		ch.CoopRearmTry = 100;
		return;
	}
	DeleteAttribute(ch, "CoopRearmAt");
}

// s90: the checkbox "players act for the host": the host goes to another location on land, the players who stood with him
// stay where they are (a location of their own, no load: CoopSolo_Enter with the locator "#stay", net\coop\CoopClient.c
// NetClient_CoopSolo); they walk to the host themselves or "/host". To the sea / the world map they go with the host
bool CoopLand_StayMark(int wID)
{
	if (!CoopHost_DlgOn()) { return false; }
	if (CoopSolo_Is(wID)) { return false; }
	if (!CheckAttribute(&CoopLandH, "Loc")) { return false; }
	string sStayLoc = CoopLandH.Loc;
	if (sStayLoc == "") { return false; }
	if (!CheckAttribute(&NSClients[wID], "Coop.Loaded")) { return false; }
	if (sti(NSClients[wID].Coop.Loaded) != CoopLand_Gen()) { return false; }
	if (CheckAttribute(&NSClients[wID], "Coop.Dead")) { if (sti(NSClients[wID].Coop.Dead) == CoopLand_Gen()) { return false; } }
	NSClients[wID].Coop.Stay = sStayLoc;
	DeleteAttribute(&NSClients[wID], "Coop.StayAwayAt");
	Trace("COOP s90: " + NSClients[wID].NickName + " stays in " + sStayLoc + " (the host goes on)");
	return true;
}

// s90: the host is at sea / on the world map for 3 s (the load of the next ship location is a moment at sea)
bool CoopLand_StayAway(int wID, int iNow)
{
	bool bAway = false;
	if (IsEntity(&worldMap)) { bAway = true; }
	if (bSeaActive && !bCabinStarted && !bDeckBoatStarted && !bAbordageStarted) { bAway = true; }
	if (!bAway) { DeleteAttribute(&NSClients[wID], "Coop.StayAwayAt"); return false; }
	if (!CheckAttribute(&NSClients[wID], "Coop.StayAwayAt"))
	{
		NSClients[wID].Coop.StayAwayAt = iNow;
		return false;
	}
	int iAwayMs = iNow - sti(NSClients[wID].Coop.StayAwayAt);
	if (iAwayMs >= 0 && iAwayMs < 3000) { return false; }
	return true;
}

// s90: the host stands in his next location: the players who stayed get the last one as their own
void CoopLand_StayGo(string sLoc)
{
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CheckAttribute(&NSClients[i], "Coop.Stay")) { continue; }
		string sStayLoc = NSClients[i].Coop.Stay;
		DeleteAttribute(&NSClients[i], "Coop.Stay");
		DeleteAttribute(&NSClients[i], "Coop.StayAwayAt");
		if (!CoopLand_IsMember(i)) { continue; }
		if (sStayLoc == sLoc) { continue; }		// the host is back in it: the location of the host again (the same one: no load)
		CoopSolo_Enter(i, sStayLoc, "#stay");
	}
}

// s49j: the LANDEND again while the host is not on land (not guaranteed: the guaranteed one may be lost)
void CoopLand_EndResend(int iNow)
{
	if (iNow - iCoopLandEndReAt < 3000 && iNow >= iCoopLandEndReAt) { return; }
	iCoopLandEndReAt = iNow;
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopLand_IsMember(i)) { continue; }
		if (CoopWalk_Is(i)) { continue; }		// s76: he walks the ship of the host (net\coop\CoopHost.c CoopWalk_*)
		if (CoopSolo_Is(i)) { continue; }		// s90: a location of his own: the host goes from deck to deck (CoopSolo_Tick takes him back when the host sails)
		if (CheckAttribute(&NSClients[i], "Coop.Stay"))		// s90: he stayed in the last location of the host
		{
			if (!CoopLand_StayAway(i, iNow)) { continue; }
			Trace("COOP s90: " + NSClients[i].NickName + " goes with the host to the sea / the map");
			DeleteAttribute(&NSClients[i], "Coop.Stay");
		}
		int iSMsg = NMCreate();
		NMAddByte(iSMsg, CH_NC_COOP);
		NMAddByte(iSMsg, CH_NSC_COOP_LANDEND);
		NetServer_SendMessage(i, iSMsg, false);
		NMDelete(iSMsg);
	}
}

// ------------------------------------------------------------------------------------------------
// s49j: the admin menu of the coop host (interface\game_menu.c "Админ-меню": the data go through InterfaceStates.CoopAdm)
// ------------------------------------------------------------------------------------------------
void CoopHost_AdmFill()
{
	DeleteAttribute(&InterfaceStates, "CoopAdm.p");
	// s49m: the first row is the host himself (immortality, heal)
	InterfaceStates.CoopAdm.p.p0.id = CH_ADM_HOST;
	InterfaceStates.CoopAdm.p.p0.nick = GetFullName(pchar) + " (вы)";
	InterfaceStates.CoopAdm.p.p0.where = "хост";
	if (LAi_IsDead(pchar)) { InterfaceStates.CoopAdm.p.p0.where = "погиб"; }
	InterfaceStates.CoopAdm.p.p0.hp = "" + makeint(LAi_GetCharacterHP(pchar) + 0.5) + " / " + makeint(LAi_GetCharacterMaxHP(pchar) + 0.5);
	InterfaceStates.CoopAdm.p.p0.mute = "-";
	InterfaceStates.CoopAdm.p.p0.god = "нет";
	if (CheckAttribute(pchar, "CoopGod")) { InterfaceStates.CoopAdm.p.p0.god = "да"; }
	int n = 1;
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopLand_IsMember(i)) { continue; }
		string sP = "p" + n;
		InterfaceStates.CoopAdm.p.(sP).id = i;
		InterfaceStates.CoopAdm.p.(sP).nick = NSClients[i].NickName;
		if (CoopAdm_IsAdmin(i)) { InterfaceStates.CoopAdm.p.(sP).nick = NSClients[i].NickName + " [админ]"; }		// s49n
		string sWhere = "ждёт хоста";
		if (CoopLand_IsOn())
		{
			sWhere = "загружается";
			if (CoopLand_InGen(i))
			{
				bool bLoaded = false;
				if (CheckAttribute(&NSClients[i], "Coop.Loaded")) { if (sti(NSClients[i].Coop.Loaded) == CoopLand_Gen()) { bLoaded = true; } }
				if (bLoaded) { sWhere = "с вами"; }
				if (CheckAttribute(&NSClients[i], "Coop.Dead")) { if (sti(NSClients[i].Coop.Dead) == CoopLand_Gen()) { sWhere = "пал в бою"; } }
			}
		}
		InterfaceStates.CoopAdm.p.(sP).where = sWhere;
		string sHP = "-";
		int iChar = sti(NSClients[i].Coop.Char);
		if (iChar >= 0 && iChar < TOTAL_CHARACTERS)
		{
			if (CheckAttribute(&Characters[iChar], "CoopCliHP"))
			{
				if (CheckAttribute(&Characters[iChar], "CoopCliHPMax"))
				{
					sHP = "" + makeint(stf(Characters[iChar].CoopCliHP) + 0.5) + " / " + makeint(stf(Characters[iChar].CoopCliHPMax) + 0.5);
				}
			}
		}
		InterfaceStates.CoopAdm.p.(sP).hp = sHP;
		string sMute = "вкл";
		if (CheckAttribute(&NSClients[i], "Muted")) { if (sti(NSClients[i].Muted)) { sMute = "выкл"; } }
		InterfaceStates.CoopAdm.p.(sP).mute = sMute;
		string sGod = "нет";
		if (CoopLand_IsGod(i)) { sGod = "да"; }
		InterfaceStates.CoopAdm.p.(sP).god = sGod;
		n++;
	}
	InterfaceStates.CoopAdm.n = n;
	InterfaceStates.CoopAdm.env = CoopAdm_EnvText();		// s49n
}

void CoopLand_SendAdm(int wID, int iKind)
{
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_LAND);
	NMAddByte(iSMsg, CH_LAND_ADMIN_R);
	NMAddByte(iSMsg, iKind);
	NMAddClientID(iSMsg, CH_HOST_ID);
	NMAddByte(iSMsg, 0);
	NetServer_SendMessage(wID, iSMsg, true);
	NMDelete(iSMsg);
}

// s49k: once more, not guaranteed (a guaranteed message has been lost before)
void CoopLand_SendAdmAgain(int wID, int iKind)
{
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_LAND);
	NMAddByte(iSMsg, CH_LAND_ADMIN_R);
	NMAddByte(iSMsg, iKind);
	NMAddClientID(iSMsg, CH_HOST_ID);
	NMAddByte(iSMsg, 0);
	NetServer_SendMessage(wID, iSMsg, false);
	NMDelete(iSMsg);
}

void CoopHost_AdmCmd()
{
	int i;
	string sCmd = "";
	if (CheckAttribute(&InterfaceStates, "CoopAdm.cmd")) { sCmd = InterfaceStates.CoopAdm.cmd; }
	int wID = -1;
	if (CheckAttribute(&InterfaceStates, "CoopAdm.id")) { wID = sti(InterfaceStates.CoopAdm.id); }
	InterfaceStates.CoopAdm.msg = "";
	if (CoopAdm_HostCmd(sCmd, wID)) { return; }
	if (CoopBot_HostCmd(sCmd)) { return; }		// s64: the bots of the admin menu (net\coop\CoopHostSea.c)		// s49n: noclip, freecam, the admin of a player, the weather
	if (CoopAdm_SeaTp(sCmd, wID)) { return; }		// s66: at sea the ships go (net\coop\CoopHostSea.c)
	if (sCmd == "bringall")
	{
		int iBr = 0;
		for (i=0; i<COOP_MAXCLIENTS; i++)
		{
			if (!CoopLand_InGen(i)) { continue; }
			CoopLand_SendTp(i);
			iBr++;
		}
		InterfaceStates.CoopAdm.msg = "Призвано игроков: " + iBr;
		Trace("COOP s49j: admin: bring all (" + iBr + ")");
		return;
	}
	if (wID == CH_ADM_HOST) { CoopHost_AdmHost(sCmd); return; }		// s49m
	if (!CoopLand_IsMember(wID)) { InterfaceStates.CoopAdm.msg = "Выберите игрока в таблице"; return; }
	string sNick = NSClients[wID].NickName;
	Trace("COOP s49j: admin: " + sCmd + " " + sNick);
	if (sCmd == "mute")
	{
		int iMuted = 0;
		if (CheckAttribute(&NSClients[wID], "Muted")) { iMuted = sti(NSClients[wID].Muted); }
		if (iMuted) { NSClients[wID].Muted = false; InterfaceStates.CoopAdm.msg = sNick + ": чат включён"; }
		else { NSClients[wID].Muted = true; InterfaceStates.CoopAdm.msg = sNick + ": чат выключен"; }
		return;
	}
	if (sCmd == "god")
	{
		if (CoopLand_IsGod(wID)) { NSClients[wID].Coop.God = 0; InterfaceStates.CoopAdm.msg = sNick + ": бессмертие снято"; }
		else { NSClients[wID].Coop.God = 1; InterfaceStates.CoopAdm.msg = sNick + ": бессмертен (урон от NPC и своих не проходит)"; }
		NSClients[wID].God = sti(NSClients[wID].Coop.God);		// s49n: the flag of the admin tables of the players
		CoopAdm_Keep(wID);		// s49s
		NetServer_AdminSendFlags(DST_ALL, wID);
		return;
	}
	if (sCmd == "kick")
	{
		CoopHost_AdmKick(wID);
		InterfaceStates.CoopAdm.msg = sNick + " выгнан из игры";
		return;
	}
	if (sCmd == "heal" || sCmd == "kill")
	{
		if (CoopSea_HostReady()) { CoopAdm_SeaHK(wID, sCmd, sNick); return; }		// s64: at sea: the officer and his own ship
	}
	if (!CoopLand_InGen(wID)) { InterfaceStates.CoopAdm.msg = sNick + " сейчас не в вашей локации"; return; }
	if (sCmd == "bring")
	{
		CoopLand_SendTp(wID);
		InterfaceStates.CoopAdm.msg = sNick + " призван к вам";
		return;
	}
	if (sCmd == "heal")
	{
		// s49k: a dead officer gets up (the client loads the location again as at the respawn of the duel), the host brings him
		bool bWasDead = false;
		if (CheckAttribute(&NSClients[wID], "Coop.Dead")) { if (sti(NSClients[wID].Coop.Dead) == CoopLand_Gen()) { bWasDead = true; } }
		if (bWasDead)
		{
			CoopLand_Revive(wID);		// s50d
			InterfaceStates.CoopAdm.msg = sNick + " возвращён в строй";
			Trace("COOP s49k: admin: " + sNick + " gets up");
			return;
		}
		CoopLand_SendAdm(wID, NET_LANDADM_HEAL);
		CoopLand_SendAdmAgain(wID, NET_LANDADM_HEAL);		// s64: once more (the heal did not show)
		Trace("COOP s64: admin: the heal goes to " + sNick);
		InterfaceStates.CoopAdm.msg = sNick + " вылечен";
		return;
	}
	if (sCmd == "kill")
	{
		CoopLand_SendAdm(wID, NET_LANDADM_KILL);
		CoopLand_SendAdmAgain(wID, NET_LANDADM_KILL);		// s64
		Trace("COOP s64: admin: the kill goes to " + sNick);
		InterfaceStates.CoopAdm.msg = sNick + " убит";
		return;
	}
	if (sCmd == "tpto")
	{
		int iChar = CoopLand_OffChr(wID);
		bool bDone = false;
		if (iChar >= 0)
		{
			ref ch = &Characters[iChar];
			if (IsEntity(ch))
			{
				float fX = 0.0;
				float fY = 0.0;
				float fZ = 0.0;
				float fAy = 0.0;
				GetCharacterPos(ch, &fX, &fY, &fZ);
				GetCharacterAy(ch, &fAy);
				// COOP s49x: on his very place first (net\Land.c NetLand_OnAdmin)
				bDone = TeleportCharacterToPosAy(pchar, fX, fY, fZ, fAy);
				if (!bDone) { bDone = TeleportCharacterToPosAy(pchar, fX + cos(fAy) * 1.2, fY, fZ - sin(fAy) * 1.2, fAy); }
				if (!bDone) { bDone = TeleportCharacterToPosAy(pchar, fX - cos(fAy) * 1.2, fY, fZ + sin(fAy) * 1.2, fAy); }
			}
		}
		if (bDone) { InterfaceStates.CoopAdm.msg = "Вы рядом с " + sNick; }
		else { InterfaceStates.CoopAdm.msg = "Не удалось переместиться к " + sNick; }
		return;
	}
}

// the player is told to leave (as the exit of the host: the guaranteed message may be lost) and goes from the server
void CoopHost_AdmKick(int wID)
{
	int k, iSMsg;
	if (CheckAttribute(&NSClients[wID], "dwIP"))
	{
		for (k=0; k<3; k++)
		{
			iSMsg = NMCreate();
			NMAddByte(iSMsg, NC_CONNECT);
			NMAddByte(iSMsg, NSC_CONNECT_DISCONNECT);
			NetServer_SendMessageDirect(sti(NSClients[wID].dwIP), sti(NSClients[wID].wPort), iSMsg);
			NMDelete(iSMsg);
		}
	}
	CoopHost_OfficerLeaves(wID);
	NetServer_DropClient(wID);
	Trace("COOP s49j: admin: the officer of slot " + wID + " is kicked");
}

// ------------------------------------------------------------------------------------------------
// s49k: the pistol of the officer: bullets and powder (the game reloads it like the one of any officer; the HUD of the host
// showed it empty). A shot of his player that the game did not fire itself takes a charge here (CoopLand_OffShotTick)
// ------------------------------------------------------------------------------------------------
void CoopLand_OffAmmo(ref ch, bool bFull)
{
	// s51: no free bullets and powder any more: the officer has the ones of his inventory (the player sees them, F2)
	ch.chr_ai.type.bottle = 6.0;		// s51: the officer type of the game drinks no potions here (his hp is the one of the player)
	ch.CoopNoCure = 6.0;		// s51b: nor antidotes (LAi_officer.c LAi_CoopNoCure): the player drinks them himself
	if (bFull)
	{
		if (CheckAttribute(ch, "chr_ai.charge_max"))
		{
			ch.chr_ai.charge = ch.chr_ai.charge_max;
			ch.chr_ai.chargeprc = "1";
		}
	}
}

void CoopLand_OffShotTick(ref ch, int iNow)
{
	if (CheckAttribute(ch, "CoopChargeN"))		// s89: the charges his player has
	{
		ch.chr_ai.charge = makefloat(sti(ch.CoopChargeN));
		ch.chr_ai.chargeprc = "0";
		DeleteAttribute(ch, "CoopShotAt");
		return;
	}
	int iAgoA = 3000;
	if (CheckAttribute(ch, "CoopAmmoAt")) { iAgoA = iNow - sti(ch.CoopAmmoAt); }
	if (iAgoA < 0 || iAgoA >= 2000) { ch.CoopAmmoAt = iNow; CoopLand_OffAmmo(ch, false); }
	if (!CheckAttribute(ch, "CoopShotAt")) { return; }
	int iShot = sti(ch.CoopShotAt);
	int iAgoS = iNow - iShot;
	if (iAgoS >= 0 && iAgoS < 700) { return; }
	DeleteAttribute(ch, "CoopShotAt");
	if (CheckAttribute(ch, "CoopFireAt"))
	{
		int iFireAgo = sti(ch.CoopFireAt) - iShot;
		if (iFireAgo >= -100 && iFireAgo < 1500) { return; }		// the game has fired it (LAi_CharacterFire took the charge)
	}
	if (!CheckAttribute(ch, "chr_ai.charge")) { return; }
	float fCh = stf(ch.chr_ai.charge) - 1.0;
	if (fCh < 0.0) { fCh = 0.0; }
	ch.chr_ai.charge = fCh;
	ch.chr_ai.chargeprc = "1";
	if (GetCharacterItem(ch, "bullet") > 0) { TakeNItems(ch, "bullet", -1); }		// s51: as LAi_events.c takes them
	if (GetCharacterItem(ch, "GunPowder") > 0) { TakeNItems(ch, "GunPowder", -1); }
}

// s50l: the reactions of the host to the blows of the players: CoopLand_HostFightReact (the end of the file)

// s49p2: the officer holds the block of the game while his player blocks (the fight state 13 / 14 of his animation packets):
// the game of the host blocks the blows of the NPC on him as the game of the player does (it played the hit reaction before)
// s49q: the block is held by the game (SetBlockHold) as the MP puppets hold it; a dodge of the player breaks the hit reaction
void CoopLand_OffBlockTick(int wID, ref ch, int iNow)
{
	int iCFS = -1;
	if (CheckAttribute(&NSClients[wID], "Coop.AnimFS")) { iCFS = sti(NSClients[wID].Coop.AnimFS); }
	bool bCliBlk = false;
	if (iCFS == 13 || iCFS == 14) { bCliBlk = true; }
	bool bFM = true;
	if (SendMessage(ch, "ls", MSG_CHARACTER_EX_MSG, "IsFightMode") == 0) { bFM = false; }
	if (!bFM) { bCliBlk = false; }
	if (LAi_IsDead(ch)) { bCliBlk = false; }
	int iPkB = SendMessage(ch, "ls", MSG_CHARACTER_EX_MSG, "GetFightState");
	int iFSB = iPkB - (iPkB / 256) * 256;
	if (!bCliBlk)
	{
		if (CheckAttribute(ch, "CoopBlkOn"))
		{
			DeleteAttribute(ch, "CoopBlkOn");
			SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "SetBlockHold", 0);
			if (iFSB == 13 || iFSB == 14) { SendMessage(ch, "lsll", MSG_CHARACTER_EX_MSG, "SetFightState", 0, 0); }
			// the newest animation of his player again
			DeleteAttribute(ch, "CoopAnimSeq");
			ch.CoopAnimCur = "";
			return;
		}
		// the player dodges: the hit reaction that the game of the host gave is broken, his dodge is played again
		// s49u: his feint (5) and his counter blow (6) too (the hit reaction played first, the counter blow after it)
		bool bCliEv = false;
		if (iCFS == 16 || iCFS == 5 || iCFS == 6) { bCliEv = true; }
		if (bCliEv && bFM && iPkB != 0)
		{
			if (iFSB >= 8 && iFSB <= 12)
			{
				SendMessage(ch, "ls", MSG_CHARACTER_EX_MSG, "BreakFight");
				DeleteAttribute(ch, "CoopAnimSeq");
				ch.CoopAnimCur = "";
				if (iCoopFightLog < 40) { iCoopFightLog++; Trace("COOP s49q: the hit reaction of " + ch.id + " gives way to the dodge / the feint of his player (" + iCFS + ")"); }
			}
		}
		return;
	}
	if (!CheckAttribute(ch, "CoopBlkOn"))
	{
		ch.CoopBlkOn = 1;
		SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "SetBlockHold", 1);
		DeleteAttribute(ch, "CoopClearAt");
		CharacterPlayAction(ch, "");
		ch.CoopAnimCur = "";
		Trace("COOP s49q: the officer " + ch.id + " holds the block by the game");
	}
	if (iFSB >= 13 && iFSB <= 15) { return; }		// in the block, a blow in it, the block broken
	if (iFSB >= 8 && iFSB <= 12)
	{
		SendMessage(ch, "ls", MSG_CHARACTER_EX_MSG, "BreakFight");
		iFSB = 0;
	}
	if (iFSB >= 1 && iFSB <= 12) { return; }		// a swing: the block comes after it
	if (CheckAttribute(ch, "CoopBlkAskAt"))
	{
		int iAskB = iNow - sti(ch.CoopBlkAskAt);
		if (iAskB >= 0 && iAskB < 40) { return; }
	}
	ch.CoopBlkAskAt = iNow;
	SendMessage(ch, "lsll", MSG_CHARACTER_EX_MSG, "SetFightState", 13, 0);
}

// s49p: the hit / the block reaction of a character of the host (the host himself, an NPC hit by a player)
// s49s: the NPC that struck the officer of wID is thrown back by his dodge (hit_parry, state 10) / his feint (hit_feint, 9),
// as single player and the players between them show it (the player strikes back by the feint on his side)
int iCoopDodgeLog = 0;		// s49t
void CoopLand_NpcDodged(int wID, int iRes, int wNpcId)
{
	// s49v: the client names the NPC of the blow (100 + its place): it takes the blow when the swing of the copy gets to its hero
	// (up to a second later than the touch here); else the last NPC that struck the officer
	int iKD = -1;
	if (wNpcId >= 100 && wNpcId < 100 + CH_NPC_MAX) { iKD = wNpcId - 100; }
	int iOffD = CoopLand_OffChr(wID);
	if (iOffD < 0) { CoopLand_DodgeLog(wID, "no officer"); return; }
	ref rO = &Characters[iOffD];
	if (!CheckAttribute(rO, "CoopNpcAtkIdx")) { CoopLand_DodgeLog(wID, "no blow of an NPC yet"); return; }
	int iNowD = Net_GetTickCount();
	int iAtkAgo = 100000;
	if (CheckAttribute(rO, "CoopNpcAtkAt")) { iAtkAgo = iNowD - sti(rO.CoopNpcAtkAt); }
	if (iAtkAgo < 0 || iAtkAgo > 3000) { CoopLand_DodgeLog(wID, "the blow of the NPC is " + iAtkAgo + " ms old"); return; }
	int iDdgAgo = 100000;
	if (CheckAttribute(rO, "CoopDodgeAt")) { iDdgAgo = iNowD - sti(rO.CoopDodgeAt); }
	if (iDdgAgo >= 0 && iDdgAgo < 400) { return; }		// the second copy of the packet
	rO.CoopDodgeAt = iNowD;
	// s49u: the hit reaction that the game of the host gave the officer for this blow goes (his player has dodged it /
	// countered it): the animation of his player again
	if (IsEntity(rO))
	{
		int iPkO = SendMessage(rO, "ls", MSG_CHARACTER_EX_MSG, "GetFightState");
		int iFSO = iPkO - (iPkO / 256) * 256;
		if (iPkO != 0 && iFSO >= 8 && iFSO <= 12)
		{
			SendMessage(rO, "ls", MSG_CHARACTER_EX_MSG, "BreakFight");
			DeleteAttribute(rO, "CoopAnimSeq");
			rO.CoopAnimCur = "";
			Trace("COOP s49u: the hit reaction of " + rO.id + " goes at the result " + iRes + " of his player");
		}
	}
	int iN = sti(rO.CoopNpcAtkIdx);
	if (iKD >= 0)
	{
		int iNK = CoopLand_NpcChr(iKD);
		if (iNK >= 0) { iN = iNK; }
	}
	if (iN < 0 || iN >= TOTAL_CHARACTERS) { return; }
	ref rN = &Characters[iN];
	if (!IsEntity(rN)) { CoopLand_DodgeLog(wID, "the NPC " + rN.id + " has no body"); return; }
	if (LAi_IsDead(rN)) { return; }
	if (SendMessage(rN, "ls", MSG_CHARACTER_EX_MSG, "IsFightMode") == 0) { CoopLand_DodgeLog(wID, "the NPC " + rN.id + " is not in the fight mode"); return; }
	int iStD = 10;
	if (iRes == NET_LANDRES_FEINT) { iStD = 9; }
	SendMessage(rN, "ls", MSG_CHARACTER_EX_MSG, "BreakFight");
	SendMessage(rN, "lsll", MSG_CHARACTER_EX_MSG, "SetFightState", iStD, 0);
	int iPkT = SendMessage(rN, "ls", MSG_CHARACTER_EX_MSG, "GetFightState");
	int iFST = iPkT - (iPkT / 256) * 256;
	Trace("COOP s49s: " + rN.id + " is thrown back by " + NSClients[wID].NickName + " (result " + iRes + ", state " + iStD + ", the game has " + iFST + ")");
}

// s49t: why the dodge of a player has thrown nobody back (the first 30)
void CoopLand_DodgeLog(int wID, string sWhy)
{
	if (iCoopDodgeLog >= 30) { return; }
	iCoopDodgeLog++;
	Trace("COOP s49t: the dodge of " + NSClients[wID].NickName + " throws nobody back: " + sWhy);
}

void CoopLand_ChrReact(ref rCh, int iKind, bool bBlocked)
{
	if (!IsEntity(rCh)) { return; }
	if (SendMessage(rCh, "ls", MSG_CHARACTER_EX_MSG, "IsFightMode") == 0)
	{
		if (bBlocked) { return; }
		SendMessage(rCh, "ls", MSG_CHARACTER_EX_MSG, "NoFightHit");
		return;
	}
	int iPk = SendMessage(rCh, "ls", MSG_CHARACTER_EX_MSG, "GetFightState");
	int iCur = iPk - (iPk / 256) * 256;
	int iState = 8;
	int iSub = rand(2);
	if (iKind == 1) { iState = 12; iSub = 0; }
	if (bBlocked) { iState = 14; iSub = 0; }
	if (iState != 14)
	{
		bool bBreak = false;
		if (iCur >= 1 && iCur <= 7) { bBreak = true; }
		if (iCur >= 9 && iCur <= 12 && iCur != iState) { bBreak = true; }
		if (iCur >= 15) { bBreak = true; }
		if (bBreak) { SendMessage(rCh, "ls", MSG_CHARACTER_EX_MSG, "BreakFight"); }
	}
	SendMessage(rCh, "lsll", MSG_CHARACTER_EX_MSG, "SetFightState", iState, iSub);
}

// ------------------------------------------------------------------------------------------------
// s49l: the NPC stands in the location of the host. A quest moves an NPC by its attribute "location" at once (the woman of
// SCQ_womanPirates "goes to the church" while she still walks in the town of the host): a logged in NPC of the location stays
// ------------------------------------------------------------------------------------------------
bool CoopLand_NpcHere(ref ch, int iChr)
{
	if (CheckAttribute(ch, "location")) { if (ch.location == CoopLandH.Loc) { return true; } }
	for (int i=0; i<LAi_numloginedcharacters; i++)
	{
		if (LAi_loginedcharacters[i] == iChr) { return true; }
	}
	return false;
}

// s49l: the energy of the officer is the one of his player (the HUD of the host showed the own energy of the actor)
void CoopLand_OffEnergy(int wID, int iEn, int iEnMax)
{
	if (iEnMax <= 0) { return; }
	int iChar = CoopLand_OffChr(wID);
	if (iChar < 0) { return; }
	ref ch = &Characters[iChar];
	if (!CheckAttribute(ch, "CoopDrv")) { return; }
	if (iEn < 0) { iEn = 0; }
	if (iEn > iEnMax) { iEn = iEnMax; }
	ch.chr_ai.energyMax = makefloat(iEnMax);
	ch.chr_ai.energy = makefloat(iEn);
}

// s49l: the same blow once more (a spam of the attack: the name of the animation does not change): a new fight state of a
// blow (1..6) or the name longer than the blow is
bool CoopLand_BlowAgain(string sA, int iFS, int iOldFS, int iSince)
{
	if (findSubStr(sA, "attack_", 0) != 0) { return false; }
	if (iSince < 250) { return false; }
	if (iFS >= 1 && iFS <= 6)
	{
		if (iFS != iOldFS) { return true; }
	}
	int iK = CoopLand_KnownDur(sA);
	if (iK > 400 && iSince > iK + 150) { return true; }
	return false;
}

// s49l: the blows of the host are counted (sent in the byte of the variant of CH_LAND_ANIM_R): the puppets of the clients play
// the same blow again (net\Land.c NetLand_OnAnim: a native puppet asks the game for the fight state again, a puppet by names
// begins the name again)
void CoopLand_HostBlowCount(string sA0, string sA2, int iFS, int iNow)
{
	if (iFS != iCoopAnimFS) { iCoopHostFSAt = iNow; }
	string sPick = sA0;
	if (sA2 != "") { sPick = sA2; }
	int iSince = iNow - iCoopHostBlowAt;
	if (iCoopHTchSmp < 1000) { iCoopHTchSmp++; }		// s50n
	if (findSubStr(sPick, "attack_", 0) != 0)
	{
		if (sCoopHostBlowName != "") { CoopLand_LearnDur(sCoopHostBlowName, iSince); }
		CoopLand_HRunEnd(sPick, iNow);		// s50n
		sCoopHostBlowName = "";
		if (iCoopHTchAt != 0)
		{
			if (iNow - iCoopHTchAt >= 150 || iNow < iCoopHTchAt) { iCoopHTchAt = 0; }
		}
		return;
	}
	bool bNew = false;
	string sWhy = "";
	if (sPick != sCoopHostBlowName)
	{
		if (sCoopHostBlowName != "") { CoopLand_LearnDur(sCoopHostBlowName, iSince); }
		CoopLand_HRunEnd(sPick, iNow);		// s50n
		sCoopHostBlowName = sPick;
		iCoopHostBlowAt = iNow;
		CoopLand_HRunStart(sPick, iNow);		// s50n
		// a chain of blows in the same fight state: a native puppet does not see a new state (not right after a change of it)
		if (iNow - iCoopHostFSAt >= 200) { bNew = true; }
	}
	else
	{
		// s50n: the same blow again counted at the source (CoopLand_HRepeat) in place of the s49l guess CoopLand_BlowAgain
		sWhy = CoopLand_HRepeat(sPick, iNow);
		if (sWhy != "") { bNew = true; }
	}
	if (!bNew) { return; }
	iCoopHostBlowV++;
	if (iCoopHostBlowV > 250) { iCoopHostBlowV = 1; }
	if (iCoopBlowLog < 60) { iCoopBlowLog++; Trace("COOP s49l: the blow " + iCoopHostBlowV + " of the host: " + sPick + " " + sWhy); }
}

// s49l: an officer of a player who is not connected (a save made in a coop game keeps him in a slot of the boarders): the
// health of his player again (not the buffer), the actor goes, he leaves the location
void CoopLand_StaleRelease(ref ch)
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
		DeleteAttribute(ch, "CoopDrv");
		DeleteAttribute(ch, "NetLandBotPup");
		DeleteAttribute(ch, "CoopHPSet");
		DeleteAttribute(ch, "CoopRearmAt");
		if (IsEntity(ch)) { SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "LockFightMode", 0); }
		if (IsEntity(ch)) { LAi_SetOfficerType(ch); }
	}
	DeleteAttribute(ch, "CoopT");
	// s49t: all that the drive has put on the officer (a save of a coop game keeps it: he stood in the location as an
	// immortal statue with the net loadout); he leaves the location also when it is not loaded now
	if (CheckAttribute(ch, "CoopImm")) { DeleteAttribute(ch, "CoopImm"); LAi_SetImmortal(ch, false); }
	DeleteAttribute(ch, "CoopNpcBlkD");
	DeleteAttribute(ch, "CoopNpcBlkDB");
	DeleteAttribute(ch, "CoopNpcShotD");
	DeleteAttribute(ch, "CoopBlkOn");
	DeleteAttribute(ch, "CoopBodyKey");
	bool bStaleIn = IsEntity(ch);
	if (CheckAttribute(ch, "location")) { if (ch.location != "none") { bStaleIn = true; } }
	if (bStaleIn) { ChangeCharacterAddressGroup(ch, "none", "", ""); }
	CoopLand_OffUndress(ch);
}

// s49t: an officer of a player who is not connected still has something of the coop game on him
bool CoopLand_StaleNeeded(ref ch)
{
	if (CheckAttribute(ch, "CoopDrv")) { return true; }
	if (CheckAttribute(ch, "CoopImm")) { return true; }
	if (CheckAttribute(ch, "CoopDress.model")) { return true; }
	if (IsEntity(ch)) { return true; }
	if (CheckAttribute(ch, "location")) { if (ch.location != "none") { return true; } }
	return false;
}


// ------------------------------------------------------------------------------------------------
// s49m
// ------------------------------------------------------------------------------------------------
void CoopLand_SendAdmV(int wID, int iKind, int iValue, bool bGar)
{
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_LAND);
	NMAddByte(iSMsg, CH_LAND_ADMIN_R);
	NMAddByte(iSMsg, iKind);
	NMAddClientID(iSMsg, CH_HOST_ID);
	NMAddByte(iSMsg, iValue);
	NetServer_SendMessage(wID, iSMsg, bGar);
	NMDelete(iSMsg);
}

// the speed of the game is x1 again (a new location of the host, the sea)
void CoopLand_TimeReset()
{
	if (TimeScaleCounter == 0 && !CheckAttribute(pchar, "pause")) { return; }
	TimeScaleCounter = 0;
	DeleteAttribute(pchar, "pause");
	SetTimeScale(1.0);
	DelPerkFromActiveList("TimeSpeed");
	Trace("COOP s49m: a new location: the speed of the game x1");
}

// the officers of the players in the free icons of the HUD of the host (the game deletes the icon of an empty slot at its
// update: evntBLI_Update fills them again, the frame too when the game has deleted one)
void CoopLand_HudEvent()
{
	CoopLand_HudFill(true);
}

void CoopLand_HudFill(bool bAll)
{
	if (!IsEntity(&objLandInterface)) { return; }
	int j = 1;
	int w, iC, k;
	bool bSet;
	string sA;
	aref ar;
	for (w=0; w<COOP_MAXCLIENTS; w++)
	{
		iC = CoopLand_OffChr(w);
		if (iC < 0) { continue; }
		if (!IsEntity(&Characters[iC])) { continue; }
		if (CoopHost_OfficerSlot(iC) > 0) { continue; }
		for (k=j; k<4; k++)
		{
			if (GetOfficersIndex(pchar, k) == -1) { break; }
		}
		j = k;
		if (j >= 4) { return; }
		sA = "id" + j;
		bSet = bAll;
		if (!CheckAttribute(&objLandInterface, "data.icons." + sA + ".chrindex")) { bSet = true; }
		else
		{
			if (sti(objLandInterface.data.icons.(sA).chrindex) != iC) { bSet = true; }
		}
		if (bSet)
		{
			makearef(ar, objLandInterface.data.icons.(sA));
			SetCharacterIconData(iC, ar);
		}
		j++;
	}
}

// the row of the host in the admin menu
void CoopHost_AdmHost(string sCmd)
{
	if (sCmd == "god")
	{
		if (CheckAttribute(pchar, "CoopGod"))
		{
			bool bWas = false;
			if (CheckAttribute(pchar, "CoopGodWas")) { if (sti(pchar.CoopGodWas) == 1) { bWas = true; } }
			LAi_SetImmortal(pchar, bWas);
			DeleteAttribute(pchar, "CoopGod");
			DeleteAttribute(pchar, "CoopGodWas");
			InterfaceStates.CoopAdm.msg = "Вы: бессмертие снято";
		}
		else
		{
			int iWas = 0;
			if (LAi_IsImmortal(pchar)) { iWas = 1; }
			pchar.CoopGodWas = iWas;
			pchar.CoopGod = 1;
			LAi_SetImmortal(pchar, true);
			InterfaceStates.CoopAdm.msg = "Вы бессмертны (урон от NPC и игроков не проходит)";
		}
		Trace("COOP s49m: admin: the immortality of the host is switched");
		return;
	}
	if (sCmd == "heal")
	{
		if (LAi_IsDead(pchar)) { InterfaceStates.CoopAdm.msg = "Вы погибли: загрузите сохранение"; return; }
		LAi_SetCurHPMax(pchar);
		string sShipH = "";
		if (CheckAttribute(pchar, "Ship.Type")) { if (sti(pchar.Ship.Type) != SHIP_NOTUSED) { sShipH = CoopAdm_ShipRepair(pchar); } }		// s50x
		InterfaceStates.CoopAdm.msg = "Вы вылечены" + sShipH;
		return;
	}
	if (sCmd == "bringall") { return; }
	InterfaceStates.CoopAdm.msg = "Эта команда - для игроков: выберите игрока";
}

// ------------------------------------------------------------------------------------------------
// s49n: the admin menu of the host: noclip and freecam (land), the admin of a player, the weather, the time of day, the wind.
// The admin commands of the players (the Esc menu of the net game, net\interfaces\NetMenu.c) come to CoopAdm_OnCmd: the same
// commands as the host's, the host has the row COOP_HOST_ID there
// ------------------------------------------------------------------------------------------------
bool bCoopNc = false;
bool bCoopFc = false;
int iCoopNcBeat = 0;		// s87: the noclip / freecam frame handlers ran at this tick (a save keeps bCoopNc / bCoopFc, a load drops the handlers)
int iCoopFcBeat = 0;
bool bCoopNcFwd = false;
bool bCoopNcBack = false;
bool bCoopNcLeft = false;
bool bCoopNcRight = false;
bool bCoopNcUp = false;
bool bCoopNcDown = false;
bool bCoopNcTurnL = false;
bool bCoopNcTurnR = false;
float fCoopNcStep = 0.15;
float fCoopNcX = 0.0;
float fCoopNcY = 0.0;
float fCoopNcZ = 0.0;
float fCoopNcAy = 0.0;

bool CoopAdm_IsAdmin(int i)
{
	if (i < 0 || i >= COOP_MAXCLIENTS) { return false; }
	if (!CheckAttribute(&NSClients[i], "Admin")) { return false; }
	return sti(NSClients[i].Admin) != 0;
}

// s49s: the admin / the immortality of a player are kept on his officer (the save of the host), CoopAdm_Restore at his join
void CoopAdm_Keep(int wID)
{
	int iOffK = CoopLand_OffChr(wID);
	if (iOffK < 0) { return; }
	ref rK = &Characters[iOffK];
	if (CoopAdm_IsAdmin(wID)) { rK.CoopAdmin = 1; }
	else { DeleteAttribute(rK, "CoopAdmin"); }
	if (CoopLand_IsGod(wID)) { rK.CoopGod = 1; }
	else { DeleteAttribute(rK, "CoopGod"); }
}

void CoopAdm_Restore(int wID, ref chr)
{
	bool bRA = false;
	bool bRG = false;
	if (CheckAttribute(chr, "CoopAdmin")) { if (sti(chr.CoopAdmin) == 1) { bRA = true; } }
	if (CheckAttribute(chr, "CoopGod")) { if (sti(chr.CoopGod) == 1) { bRG = true; } }
	if (!bRA && !bRG) { return; }
	if (bRA) { NSClients[wID].Admin = true; }
	if (bRG)
	{
		NSClients[wID].Coop.God = 1;
		NSClients[wID].God = 1;
	}
	NetServer_AdminSendFlags(DST_ALL, wID);
	if (bRA)
	{
		NetServer_AdminSendStatus(wID);
		CoopAdm_EnvTo(wID);
		NetServer_SayTo(wID, "Хост: ваши права админа сохранены (Esc - админ-меню)");
	}
	Trace("COOP s49s: the admin " + bRA + " / the immortality " + bRG + " of " + NSClients[wID].NickName + " are back");
}

// s76: the noclip of the host: a location of the ship at sea (the cabin, the hold, the deck: bCabinStarted) is land too
bool CoopAdm_NcLand()
{
	if (IsEntity(&worldMap)) { return false; }
	if (bCabinStarted) { return IsEntity(&loadedLocation); }
	return CoopAdm_OnLand();
}

bool CoopAdm_OnLand()
{
	if (bSeaActive && !bAbordageStarted) { return false; }
	if (IsEntity(&worldMap)) { return false; }
	return CoopLand_IsOn();
}

string CoopAdm_EnvText()
{
	string sW = "-";
	if (iCurWeatherNum >= 0 && iCurWeatherNum < iTotalNumWeathers) { if (CheckAttribute(&Weathers[iCurWeatherNum], "id")) { sW = Weathers[iCurWeatherNum].id; } }
	int iDeg = makeint(fWeatherAngle * 57.29578);
	while (iDeg >= 360) { iDeg = iDeg - 360; }
	while (iDeg < 0) { iDeg = iDeg + 360; }
	int iMin = makeint(GetTime() * 60.0) - makeint(GetHour()) * 60;
	string sMin = "" + iMin;
	if (iMin < 10) { sMin = "0" + iMin; }
	return "Погода: " + sW + ", время " + makeint(GetHour()) + ":" + sMin + ", ветер " + iDeg + " град., сила " + makeint(fWeatherSpeed + 0.5);
}

// the host's own commands (the buttons of game_menu.ini); true = handled
bool CoopAdm_HostCmd(string sCmd, int wID)
{
	switch (sCmd)
	{
		case "noclip": CoopAdm_Noclip(); return true; break;
		case "freecam": CoopAdm_Freecam(); return true; break;
		case "wthr-": CoopAdm_Env("wthr", -1.0); return true; break;
		case "wthr+": CoopAdm_Env("wthr", 1.0); return true; break;
		case "time-": CoopAdm_Env("time", -1.0); return true; break;
		case "time+": CoopAdm_Env("time", 1.0); return true; break;
		case "wind-": CoopAdm_Env("wind", -0.2618); return true; break;
		case "wind+": CoopAdm_Env("wind", 0.2618); return true; break;
		case "wspd-": CoopAdm_Env("wspd", -2.0); return true; break;
		case "wspd+": CoopAdm_Env("wspd", 2.0); return true; break;
	}
	if (sCmd != "admin") { return false; }
	if (wID == CH_ADM_HOST) { InterfaceStates.CoopAdm.msg = "Вы - хост: у вас все права"; return true; }
	if (!CoopLand_IsMember(wID)) { InterfaceStates.CoopAdm.msg = "Выберите игрока в таблице"; return true; }
	string sNick = NSClients[wID].NickName;
	if (CoopAdm_IsAdmin(wID))
	{
		NSClients[wID].Admin = false;
		CoopAdm_Keep(wID);		// s49s
		InterfaceStates.CoopAdm.msg = sNick + ": права админа сняты";
		NetServer_SayTo(wID, "Хост снял с вас права админа");
	}
	else
	{
		NSClients[wID].Admin = true;
		CoopAdm_Keep(wID);		// s49s
		InterfaceStates.CoopAdm.msg = sNick + " теперь админ (Esc - Админ-меню)";
		NetServer_SayTo(wID, "Хост дал вам права админа: Esc - Админ-меню");
	}
	NetServer_AdminSendFlags(DST_ALL, wID);
	NetServer_AdminSendStatus(wID);
	if (CoopAdm_IsAdmin(wID)) { CoopAdm_EnvTo(wID); }
	Trace("COOP s49n: admin of " + sNick + " = " + CoopAdm_IsAdmin(wID));
	return true;
}

// the weather (the list of single player, Whr_LoadNextWeather), the time of day (3 hours), the wind and its force
void CoopAdm_Env(string sKind, float fV)
{
	int iDir = 1;
	if (fV < 0.0) { iDir = -1; }
	if (sKind == "wthr")
	{
		if (!isEntity(&Weather)) { InterfaceStates.CoopAdm.msg = "Погода сейчас не меняется"; return; }
		Whr_LoadNextWeather(iDir);
	}
	if (sKind == "time")
	{
		int iH = makeint(GetHour()) + iDir * 3;
		while (iH >= 24) { iH = iH - 24; }
		while (iH < 0) { iH = iH + 24; }
		SetCurrentTime(iH, 0);
		if (isEntity(&Weather)) { Whr_UpdateWeather(); }
	}
	if (sKind == "wind" || sKind == "wspd")
	{
		float fA = fWeatherAngle;
		float fS = fWeatherSpeed;
		if (sKind == "wind") { fA = fA + fV; }
		else { fS = fS + fV; }
		while (fA >= PIm2) { fA = fA - PIm2; }
		while (fA < 0.0) { fA = fA + PIm2; }
		if (fS < 0.0) { fS = 0.0; }
		if (fS > 30.0) { fS = 30.0; }
		fWeatherAngle = fA;
		fWeatherSpeed = fS;
		pchar.wind.angle = fA;
		pchar.wind.speed = fS;
		if (isEntity(&Weather)) { Weather.Wind.Angle = fA; Weather.Wind.Speed = fS; }
	}
	InterfaceStates.CoopAdm.msg = CoopAdm_EnvText();
	Trace("COOP s49n: admin: " + sKind + " " + fV + ": " + InterfaceStates.CoopAdm.msg);
	CoopAdm_WeatherToAll();
}

void CoopAdm_WeatherToAll()
{
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopLand_IsMember(i)) { continue; }
		if (CoopLand_InGen(i))
		{
			CoopLand_LandMsgTo(i, true);		// the clock and the weather
		}
		if (CoopAdm_IsAdmin(i)) { CoopAdm_EnvTo(i); }
	}
}

// the values of the admin menu of a player (server\Admin.c NetServer_AdminSendEnv with the weather of the host)
void CoopAdm_EnvTo(int wID)
{
	string sW = "";
	if (iCurWeatherNum >= 0 && iCurWeatherNum < iTotalNumWeathers) { if (CheckAttribute(&Weathers[iCurWeatherNum], "id")) { sW = Weathers[iCurWeatherNum].id; } }
	int iH = makeint(GetHour());
	int iT = 3;
	if (iH >= 5 && iH < 11) { iT = 0; }
	if (iH >= 11 && iH < 17) { iT = 1; }
	if (iH >= 17 && iH < 21) { iT = 2; }
	int iWT = 0;
	if (bWeatherIsRain) { iWT = 2; }
	if (bWeatherIsStorm) { iWT = 3; }
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, NC_COMMAND);
	NMAddByte(iSMsg, NSC_COMMAND_ADMIN_ENV);
	NMAddFloat(iSMsg, 1.0 + makefloat(TimeScaleCounter) * 0.25);
	NMAddFloat(iSMsg, fWeatherAngle);
	NMAddFloat(iSMsg, fWeatherSpeed);
	NMAddString(iSMsg, sW, 32);
	NMAddByte(iSMsg, iT);
	NMAddByte(iSMsg, iWT);
	NetServer_SendMessage(wID, iSMsg, true);
	NMDelete(iSMsg);
}

// the speed of the game from the admin menu of a player (the + / - keys of seadogs.c on the host)
void CoopAdm_Speed(int iDir)
{
	if (!CoopAdm_OnLand() && !bSeaActive) { return; }
	DeleteAttribute(pchar, "pause");
	if (iDir > 0)
	{
		if (TimeScaleCounter >= 12) { TimeScaleCounter += 4; }
		else
		{
			if (TimeScaleCounter >= 4) { TimeScaleCounter += 2; } else { TimeScaleCounter++; }
		}
	}
	else
	{
		if (TimeScaleCounter >= 16) { TimeScaleCounter -= 4; }
		else
		{
			if (TimeScaleCounter >= 6) { TimeScaleCounter -= 2; } else { TimeScaleCounter--; }
		}
	}
	if (TimeScaleCounter < -2) { TimeScaleCounter = -2; }
	if (bSeaActive && !bAbordageStarted) { if (TimeScaleCounter > 28) { TimeScaleCounter = 28; } }
	else { if (TimeScaleCounter > 8) { TimeScaleCounter = 8; } }
	float fNewTS = 1.0 + makefloat(TimeScaleCounter) * 0.25;
	Log_SetStringToLog("x" + fNewTS);
	if (TimeScaleCounter == 0)
	{
		SetTimeScale(1.0);
		if (IsPerkIntoList("TimeSpeed")) { DelPerkFromActiveList("TimeSpeed"); }
	}
	else
	{
		SetTimeScale(fNewTS);
		if (!IsPerkIntoList("TimeSpeed")) { AddPerkToActiveList("TimeSpeed"); }
	}
}

// the player wWho goes to the player wTo (both in the location of the host)
void CoopAdm_PlayerTo(int wWho, int wTo)
{
	if (wWho == wTo) { return; }
	if (CoopSea_HostReady()) { CoopAdm_SeaShipTo(wWho, wTo); return; }		// s66: at sea the ship of wWho goes to the ship of wTo
	if (!CoopLand_InGen(wWho) || !CoopLand_InGen(wTo)) { InterfaceStates.CoopAdm.msg = "Игрок не в локации хоста"; return; }
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_LAND);
	NMAddByte(iSMsg, CH_LAND_ADMIN_R);
	NMAddByte(iSMsg, CH_LAND_ADM_TPTO);
	NMAddClientID(iSMsg, wTo);
	NMAddByte(iSMsg, 0);
	NetServer_SendMessage(wWho, iSMsg, true);
	NMDelete(iSMsg);
	InterfaceStates.CoopAdm.msg = NSClients[wWho].NickName + " перемещён к " + NSClients[wTo].NickName;
}

// an admin command of a player (NSC_COMMAND_ADMIN_CMD: byte action, clientID target, float value)
void CoopAdm_OnCmd(int wID, int iMsg)
{
	int iAction = NMGetByte(iMsg);
	int wTarget = NMGetClientID(iMsg);
	float fValue = NMGetFloat(iMsg);
	int i;
	if (!NetServer_IsAdmin(wID)) { Trace("COOP s49n: admin command " + iAction + " of " + wID + ": not an admin"); return; }
	if (iAction == NET_ADMIN_SYNC)
	{
		for (i=0; i<COOP_MAXCLIENTS; i++)
		{
			if (!CoopLand_IsMember(i)) { continue; }
			NetServer_AdminSendFlags(wID, i);
		}
		CoopAdm_EnvTo(wID);
		return;
	}
	string sAdm = NSClients[wID].NickName;
	Trace("COOP s49n: the admin " + sAdm + ": action " + iAction + " target " + wTarget + " value " + fValue);
	InterfaceStates.CoopAdm.msg = "";
	bool bHost = (wTarget == CH_HOST_ID);
	int wRow = wTarget;
	if (bHost) { wRow = CH_ADM_HOST; }
	string sCmd = "";
	switch (iAction)
	{
		case NET_ADMIN_WEATHER: CoopAdm_Env("wthr", fValue); break;
		case NET_ADMIN_TIME: CoopAdm_Env("time", fValue); break;
		case NET_ADMIN_WIND_ANGLE: CoopAdm_Env("wind", fValue); break;
		case NET_ADMIN_WIND_SPEED: CoopAdm_Env("wspd", fValue * 2.0); break;
		case NET_ADMIN_SPEED:
			if (fValue > 0.0) { CoopAdm_Speed(1); } else { CoopAdm_Speed(-1); }
			InterfaceStates.CoopAdm.msg = "Скорость игры x" + (1.0 + makefloat(TimeScaleCounter) * 0.25);
		break;
		case NET_ADMIN_TP_TO:
			if (bHost) { sCmd = "bring"; wRow = wID; }		// the admin goes to the host
			else { CoopAdm_PlayerTo(wID, wTarget); }
		break;
		case NET_ADMIN_TP_BRING:
			if (bHost) { sCmd = "tpto"; wRow = wID; }		// the host goes to the admin
			else { CoopAdm_PlayerTo(wTarget, wID); }
		break;
		case NET_ADMIN_HEAL: sCmd = "heal"; break;
		case NET_ADMIN_DESTROY: sCmd = "kill"; break;
		case NET_ADMIN_GOD: sCmd = "god"; break;
		case NET_ADMIN_MUTE: sCmd = "mute"; break;
		case NET_ADMIN_KICK: sCmd = "kick"; break;
		case NET_ADMIN_MAKE_ADMIN: sCmd = "admin"; break;
		case NET_ADMIN_NOCLIP: CoopAdm_PlNoclip(wID, fValue); break;		// s67: the own ship of the player
		case NET_ADMIN_BOT_DELETE: InterfaceStates.CoopAdm.msg = CoopBot_Clear(); break;		// s64: the window of the bots of a player
		case NET_ADMIN_ALL_HEAL:
			CoopHost_AdmHost("heal");
			for (i=0; i<COOP_MAXCLIENTS; i++)
			{
				if (!CoopLand_InGen(i)) { continue; }
				InterfaceStates.CoopAdm.cmd = "heal";
				InterfaceStates.CoopAdm.id = i;
				CoopHost_AdmCmd();
			}
			InterfaceStates.CoopAdm.msg = "Все вылечены";
		break;
	}
	if (sCmd != "")
	{
		bool bNo = false;
		if (bHost && sCmd == "kill") { bNo = true; }
		if (bHost && sCmd == "mute") { bNo = true; }
		if (bHost && sCmd == "kick") { bNo = true; }
		if (bHost && sCmd == "admin") { bNo = true; }
		if (!bHost && sCmd == "kick" && wTarget == wID) { bNo = true; }
		if (bNo) { NetServer_SayTo(wID, "Эта команда не для хоста"); return; }
		InterfaceStates.CoopAdm.cmd = sCmd;
		InterfaceStates.CoopAdm.id = wRow;
		CoopHost_AdmCmd();
	}
	string sMsg = InterfaceStates.CoopAdm.msg;
	Trace("COOP s64: admin " + sAdm + ": the result: " + sMsg);
	if (sMsg != "")
	{
		NetServer_SayTo(wID, sMsg);
		Log_Info("Кооп: админ " + sAdm + ": " + sMsg);
	}
	InterfaceStates.CoopAdm.msg = "";
}

// ---------- noclip of the host (land): the hero is put by a step every frame (client\Admin.c NetNoclip_* for the land duel) ----------
void CoopAdm_LockHero(bool bLock, bool bCam)
{
	LockControl("ChrForward", bLock);
	LockControl("ChrForward1", bLock);
	LockControl("ChrForward2", bLock);
	LockControl("ChrBackward", bLock);
	LockControl("ChrBackward1", bLock);
	LockControl("ChrBackward2", bLock);
	LockControl("ChrStrafeLeft", bLock);
	LockControl("ChrStrafeRight", bLock);
	LockControl("ChrJump", bLock);
	LockControl("ChrRun", bLock);
	LockControl("ChrFightMode", bLock);
	LockControl("ChrFire", bLock);
	if (!bCam) { return; }
	LockControl("ChrTurnH", bLock);
	LockControl("ChrTurnH1", bLock);
	LockControl("ChrCamTurnH", bLock);
	LockControl("ChrCamTurnV", bLock);
	LockControl("ChrAction", bLock);
}

void CoopAdm_NcKeys()
{
	NetNoclip_MapKey("NcFwd", "KEY_W");
	NetNoclip_MapKey("NcBack", "KEY_S");
	NetNoclip_MapKey("NcLeft", "KEY_A");
	NetNoclip_MapKey("NcRight", "KEY_D");
	NetNoclip_MapKey("NcUp", "VK_SPACE");
	NetNoclip_MapKey("NcDown", "VK_SHIFT");
	NetNoclip_MapKey("NcTurnL", "KEY_Q");
	NetNoclip_MapKey("NcTurnR", "KEY_E");
	NetNoclip_MapKey("NcFaster", "VK_CAPSLOCK");
	NetNoclip_MapKey("NcSlower", "VK_CONTROL");
}

void CoopAdm_AllOff()
{
	CoopAdm_NoclipOff();
	CoopAdm_FreecamOff();
}

void CoopAdm_Noclip()
{
	if (bCoopNc && !CoopAdm_BeatLive(iCoopNcBeat)) { CoopAdm_NoclipOff(); Trace("COOP s87: the noclip of the save had no handlers: reset"); }		// s87
	if (bCoopNc) { CoopAdm_NoclipOff(); InterfaceStates.CoopAdm.msg = "Ноуклип выключен"; return; }
	iCoopNcBeat = Net_GetTickCount();
	if (!CoopAdm_NcLand()) { CoopAdm_NoclipSea(); return; }		// s64: at sea too; s76: the cabin / the hold / the deck are land
	if (LAi_IsDead(pchar)) { InterfaceStates.CoopAdm.msg = "Вы погибли"; return; }
	CoopAdm_FreecamOff();
	float x = 0.0;
	float y = 0.0;
	float z = 0.0;
	float ay = 0.0;
	GetCharacterPos(pchar, &x, &y, &z);
	GetCharacterAy(pchar, &ay);
	fCoopNcX = x;
	fCoopNcY = y;
	fCoopNcZ = z;
	fCoopNcAy = ay;
	if (fCoopNcStep < 0.01) { fCoopNcStep = 0.15; }
	CoopAdm_NcKeys();
	bCoopNcFwd = false;
	bCoopNcBack = false;
	bCoopNcLeft = false;
	bCoopNcRight = false;
	bCoopNcUp = false;
	bCoopNcDown = false;
	bCoopNcTurnL = false;
	bCoopNcTurnR = false;
	bCoopNc = true;
	CoopAdm_LockHero(true, false);
	SetEventHandler("Control Activation", "CoopAdm_NcCtrlOn", 0);
	SetEventHandler("Control Deactivation", "CoopAdm_NcCtrlOff", 0);
	SetEventHandler("frame", "CoopAdm_NcFrame", 0);
	InterfaceStates.CoopAdm.msg = "Ноуклип включен: W/S/A/D, Q/E поворот, Пробел вверх, Shift вниз, CapsLock/Ctrl шаг";
	Trace("COOP s49n: noclip of the host on at " + x + "," + y + "," + z);
}

void CoopAdm_NoclipOff()
{
	if (!bCoopNc) { return; }
	bCoopNc = false;
	DelEventHandler("Control Activation", "CoopAdm_NcCtrlOn");
	DelEventHandler("Control Deactivation", "CoopAdm_NcCtrlOff");
	DelEventHandler("frame", "CoopAdm_NcFrame");
	if (bCoopNcSea) { bCoopNcSea = false; CoopAdm_LockShip(false); CoopSea_NcDel(pchar); }		// s64, s66: the ship gets its physics again
	else { CoopAdm_LockHero(false, false); }
	Trace("COOP s49n: noclip of the host off");
}

void CoopAdm_NcSet(string sCtl, bool bOn)
{
	switch (sCtl)
	{
		case "NcFwd": bCoopNcFwd = bOn; break;
		case "NcBack": bCoopNcBack = bOn; break;
		case "NcLeft": bCoopNcLeft = bOn; break;
		case "NcRight": bCoopNcRight = bOn; break;
		case "NcUp": bCoopNcUp = bOn; break;
		case "NcDown": bCoopNcDown = bOn; break;
		case "NcTurnL": bCoopNcTurnL = bOn; break;
		case "NcTurnR": bCoopNcTurnR = bOn; break;
		case "NcFaster":
			if (bOn && bCoopNc)
			{
				fCoopNcStep = fCoopNcStep * 1.5;
				if (fCoopNcStep > 5.0) { fCoopNcStep = 5.0; }
				Log_SetStringToLog("Ноуклип: шаг " + makeint(fCoopNcStep * 100.0) + " см за кадр");
			}
		break;
		case "NcSlower":
			if (bOn && bCoopNc)
			{
				fCoopNcStep = fCoopNcStep / 1.5;
				if (fCoopNcStep < 0.01) { fCoopNcStep = 0.01; }
				Log_SetStringToLog("Ноуклип: шаг " + makeint(fCoopNcStep * 100.0) + " см за кадр");
			}
		break;
	}
}

void CoopAdm_NcCtrlOn()
{
	string sCtl = GetEventData();
	if (!bCoopNc && !bCoopFc) { return; }
	CoopAdm_NcSet(sCtl, true);
}

void CoopAdm_NcCtrlOff()
{
	string sCtl = GetEventData();
	if (!bCoopNc && !bCoopFc) { return; }
	CoopAdm_NcSet(sCtl, false);
}

// s87: a frame handler is alive when it ran in the last 3 s
bool CoopAdm_BeatLive(int iBeat)
{
	int iAgoBt = Net_GetTickCount() - iBeat;
	if (iAgoBt >= 0 && iAgoBt < 3000) { return true; }
	return false;
}

void CoopAdm_NcFrame()
{
	iCoopNcBeat = Net_GetTickCount();		// s87
	if (!bCoopNc) { return; }
	if (bCoopNcSea) { CoopAdm_NcSeaFrame(); return; }		// s64
	if (!CoopAdm_NcLand() || LAi_IsDead(pchar)) { Trace("COOP s76: the noclip of the host ends: land " + CoopAdm_NcLand() + ", dead " + LAi_IsDead(pchar)); CoopAdm_NoclipOff(); return; }
	if (sti(InterfaceStates.Launched)) { return; }
	if (bCoopNcTurnL) { fCoopNcAy = fCoopNcAy - 0.04; }
	if (bCoopNcTurnR) { fCoopNcAy = fCoopNcAy + 0.04; }
	float fSin = sin(fCoopNcAy);
	float fCs = cos(fCoopNcAy);
	if (bCoopNcFwd) { fCoopNcX = fCoopNcX + fSin * fCoopNcStep; fCoopNcZ = fCoopNcZ + fCs * fCoopNcStep; }
	if (bCoopNcBack) { fCoopNcX = fCoopNcX - fSin * fCoopNcStep; fCoopNcZ = fCoopNcZ - fCs * fCoopNcStep; }
	if (bCoopNcRight) { fCoopNcX = fCoopNcX + fCs * fCoopNcStep; fCoopNcZ = fCoopNcZ - fSin * fCoopNcStep; }
	if (bCoopNcLeft) { fCoopNcX = fCoopNcX - fCs * fCoopNcStep; fCoopNcZ = fCoopNcZ + fSin * fCoopNcStep; }
	if (bCoopNcUp) { fCoopNcY = fCoopNcY + fCoopNcStep; }
	if (bCoopNcDown) { fCoopNcY = fCoopNcY - fCoopNcStep; }
	TeleportCharacterToPosAy(pchar, fCoopNcX, fCoopNcY, fCoopNcZ, fCoopNcAy);
}

// ---------- freecam of the host (land): FREE_CAMERA of SEA_CAMERAS.dll (patched s27) as client\Admin.c NetFreecam_Toggle ----------
void CoopAdm_Freecam()
{
	if (bCoopFc && !CoopAdm_BeatLive(iCoopFcBeat)) { CoopAdm_FreecamOff(); Trace("COOP s87: the freecam of the save had no handlers: reset"); }		// s87
	if (bCoopFc) { CoopAdm_FreecamOff(); InterfaceStates.CoopAdm.msg = "Фрикам выключен"; return; }
	iCoopFcBeat = Net_GetTickCount();
	if (!CoopAdm_OnLand()) { CoopAdm_FreecamSea(); return; }		// s66: at sea too
	CoopAdm_NoclipOff();
	float x = 0.0;
	float y = 0.0;
	float z = 0.0;
	float ay = 0.0;
	GetCharacterPos(pchar, &x, &y, &z);
	GetCharacterAy(pchar, &ay);
	y = y + 2.5;
	CoopAdm_NcKeys();
	DeleteClass(&objNetNcCams);
	DeleteClass(&objNetNcCam);
	objNetNcCam.Perspective = 1.285;
	iNetFreecamGen++;
	objNetNcCam.x = x;
	objNetNcCam.y = y;
	objNetNcCam.z = z;
	objNetNcCam.ax = 0.3;
	objNetNcCam.ay = ay;
	objNetNcCam.gen = iNetFreecamGen;
	CreateEntity(&objNetNcCams, "SEA_CAMERAS");
	CreateEntity(&objNetNcCam, "FREE_CAMERA");
	if (!IsEntity(&objNetNcCam) || !IsEntity(&objNetNcCams))
	{
		DeleteClass(&objNetNcCam);
		DeleteClass(&objNetNcCams);
		InterfaceStates.CoopAdm.msg = "Фрикам не создан";
		Trace("COOP s49n: freecam: FREE_CAMERA / SEA_CAMERAS can not be created");
		return;
	}
	LayerAddObject("execute", &objNetNcCam, 1000000);
	locCameraSleep(true);
	SendMessage(&objNetNcCams, "li", 55000, &objNetNcCam);
	SendMessage(&objNetNcCams, "lia", 55001, &objNetNcCam, &objNetNcChr);
	bCoopFc = true;
	CoopAdm_LockHero(true, true);
	SetEventHandler("frame", "CoopAdm_FcFrame", 0);
	InterfaceStates.CoopAdm.msg = "Фрикам включен: W/S/A/D, Пробел вверх, Shift вниз, мышь - обзор";
	Trace("COOP s49n: freecam of the host on at " + x + "," + y + "," + z);
}

void CoopAdm_FreecamOff()
{
	if (!bCoopFc) { return; }
	bCoopFc = false;
	DelEventHandler("frame", "CoopAdm_FcFrame");
	if (bCoopFcSea) { CoopAdm_FcSeaOff(); return; }		// s66
	CoopAdm_LockHero(false, true);
	DeleteClass(&objNetNcCams);
	DeleteClass(&objNetNcCam);
	locCameraSleep(false);
	locCameraFollow();
	Trace("COOP s49n: freecam of the host off");
}

void CoopAdm_FcFrame()
{
	iCoopFcBeat = Net_GetTickCount();		// s87
	if (!bCoopFc) { return; }
	if (bCoopFcSea) { CoopAdm_FcSeaFrame(); return; }		// s66
	if (!CoopAdm_OnLand()) { CoopAdm_FreecamOff(); }
}
// ================================================================================================
// s50d: the revive. A friend near a body with a healing potion: the command menu (Enter) of the host has "Воскресить" (the door
// command OutDoor lent: the main segment of the host comes from his save, its BLI_* know no new command; the door command is
// shown when chrWaitReloadLocator is set and launches a "Control Activation" ChrAction that knocks at a door without a link);
// a player tells the host (CH_LAND_BOTEVT). A dead player gets up as at the "heal" of the admin (his game loads his location
// again), the host by a load of his location again (the set of the location stays: the players keep theirs)
// ================================================================================================
string CoopLand_RevPotion(ref ch)
{
	for (int i=0; i<ITEMS_QUANTITY; i++)
	{
		if (!CheckAttribute(&Items[i], "potion.health")) { continue; }
		if (!CheckAttribute(&Items[i], "id")) { continue; }
		string sId = Items[i].id;
		if (CheckCharacterItem(ch, sId)) { return sId; }
	}
	return "";
}

bool CoopLand_Revive(int wID)
{
	if (!CoopLand_IsMember(wID)) { return false; }
	bool bWasDead = false;
	if (CheckAttribute(&NSClients[wID], "Coop.Dead")) { if (sti(NSClients[wID].Coop.Dead) == CoopLand_Gen()) { bWasDead = true; } }
	if (!bWasDead) { return false; }
	string sNick = NSClients[wID].NickName;
	NSClients[wID].Coop.Dead = -1;
	DeleteAttribute(&NSClients[wID], "Coop.DeadKeep");		// s50i
	NSClients[wID].Coop.Loaded = -1;
	NSClients[wID].Coop.TpAt2 = Net_GetTickCount() + 6000;
	int iChH = CoopLand_OffChr(wID);
	if (iChH >= 0)
	{
		ref chR = &Characters[iChH];
		if (CheckAttribute(chR, "CoopCliHPMax")) { chR.CoopCliHP = chR.CoopCliHPMax; }
		if (CheckAttribute(chR, "CoopCorpse"))
		{
			DeleteAttribute(chR, "CoopCorpse");
			if (CheckAttribute(chR, "chr_ai.hp_max")) { chR.chr_ai.hp = chR.chr_ai.hp_max; }		// s50g: the body had 0
			else { chR.chr_ai.hp = CH_OFF_HPBUF; }
			if (IsEntity(chR)) { CoopLand_OffNewBody(chR); }		// a body that stands where the dead one lay
		}
	}
	CoopLand_SendAdm(wID, NET_LANDADM_HEAL);
	CoopLand_SendAdmAgain(wID, NET_LANDADM_HEAL);
	Log_Info("Кооп: " + sNick + " снова в строю");
	Trace("COOP s50d: " + sNick + " gets up");
	return true;
}

// the body of the dead player nearest to the host (CH_REV_DIST), -1 none
int CoopLand_RevNear()
{
	if (LAi_IsDead(pchar)) { return -1; }
	float fHX = 0.0;
	float fHY = 0.0;
	float fHZ = 0.0;
	GetCharacterPos(pchar, &fHX, &fHY, &fHZ);
	int wBest = -1;
	float fBest = CH_REV_DIST;
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopLand_IsMember(i)) { continue; }
		if (!CheckAttribute(&NSClients[i], "Coop.Dead")) { continue; }
		if (sti(NSClients[i].Coop.Dead) != CoopLand_Gen()) { continue; }
		int iC = CoopLand_OffChr(i);
		if (iC < 0) { continue; }
		if (!IsEntity(&Characters[iC])) { continue; }
		if (!CheckAttribute(&Characters[iC], "CoopCorpse")) { continue; }
		float fD = CoopLand_BodyDist(&Characters[iC], fHX, fHZ);		// s50j
		if (fD < fBest) { fBest = fD; wBest = i; }
	}
	return wBest;
}

// the door command of the menu becomes "Воскресить" while a body is near (a real door near keeps it a door)
void CoopLand_RevUiTick(int iNow)
{
	if (iNow - iCoopRevUiAt < 250 && iNow >= iCoopRevUiAt) { return; }
	iCoopRevUiAt = iNow;
	CoopLand_RevDiag(iNow);		// s50h
	if (!IsEntity(&objLandInterface)) { return; }
	if (!CheckAttribute(&objLandInterface, "Commands.OutDoor.picNum")) { return; }
	int wT = -1;
	if (!bCoopRevLoad)
	{
		if (CoopLand_RevPotion(pchar) != "") { wT = CoopLand_RevNear(); }
		else { CoopLand_RevHint(iNow); }		// s50j
	}
	bool bDoor = false;
	if (chrWaitReloadLocator != "" && chrWaitReloadLocator != sCoopRevLoc) { bDoor = true; }
	bool bWant = false;
	if (wT >= 0 && !bDoor) { bWant = true; }
	CoopLand_RevIcon(bWant);		// s50k: the icon of the potion where the icon of a chest is
	if (bWant == bCoopRevOD && wT == iCoopRevTarget) { return; }
	iCoopRevTarget = wT;
	if (bWant)
	{
		if (!bCoopRevOD)
		{
			objLandInterface.CoopRevOD.picNum = objLandInterface.Commands.OutDoor.picNum;
			objLandInterface.CoopRevOD.selPicNum = objLandInterface.Commands.OutDoor.selPicNum;
			objLandInterface.CoopRevOD.texNum = objLandInterface.Commands.OutDoor.texNum;
			objLandInterface.CoopRevOD.note = objLandInterface.Commands.OutDoor.note;
		}
		bCoopRevOD = true;
		objLandInterface.Commands.OutDoor.picNum = 21;		// s50k: the healing potion (LandCommands.tga), the bag before
		objLandInterface.Commands.OutDoor.selPicNum = 5;
		objLandInterface.Commands.OutDoor.texNum = 0;
		objLandInterface.Commands.OutDoor.note = "Воскресить " + NSClients[wT].NickName;
		chrWaitReloadLocator = sCoopRevLoc;
		chrWaitReloadIsNoLink = true;
		Trace("COOP s50d: the menu offers to get " + NSClients[wT].NickName + " up");
	}
	else
	{
		if (bCoopRevOD)
		{
			bCoopRevOD = false;
			objLandInterface.Commands.OutDoor.picNum = objLandInterface.CoopRevOD.picNum;
			objLandInterface.Commands.OutDoor.selPicNum = objLandInterface.CoopRevOD.selPicNum;
			objLandInterface.Commands.OutDoor.texNum = objLandInterface.CoopRevOD.texNum;
			objLandInterface.Commands.OutDoor.note = objLandInterface.CoopRevOD.note;
		}
		if (chrWaitReloadLocator == sCoopRevLoc) { chrWaitReloadLocator = ""; chrWaitReloadIsNoLink = false; }
	}
	SendMessage(&objLandInterface, "l", BI_MSG_CARE_COMMANDLIST_UPDATE);
}

// the command of the menu (battle_interface\landinterface.c BLI_ExecuteCommand runs the door: it knocks)
void CoopLand_RevLaunch()
{
	int iRvChr = GetEventData();
	string sRvCmd = GetEventData();
	Trace("COOP s50g: the command of the menu <" + sRvCmd + ">, the door <" + chrWaitReloadLocator + ">");
	if (sRvCmd == "BI_SailTo") { CoopSea_OwnSailTo(); }		// s61: the ships of the players go with him
	if (sRvCmd != "BI_OutDoor") { return; }
	CoopLand_RevAct("menu");
}

// s50g: the host gets the dead player near him up (the door command of the menu / the key of the action)
void CoopLand_RevAct(string sHow)
{
	if (chrWaitReloadLocator != sCoopRevLoc) { return; }
	if (iCoopRevTarget < 0) { Trace("COOP s50g: revive (" + sHow + "): no body in the menu"); return; }
	int wT = CoopLand_RevNear();
	if (wT < 0) { Trace("COOP s50g: revive (" + sHow + "): no body near"); return; }
	string sP = CoopLand_RevPotion(pchar);
	if (sP == "") { Trace("COOP s50g: revive (" + sHow + "): no potion"); return; }
	if (!CoopLand_Revive(wT)) { Trace("COOP s50g: revive (" + sHow + "): " + NSClients[wT].NickName + " is not dead here"); return; }
	Trace("COOP s50g: revive (" + sHow + "): " + NSClients[wT].NickName + " gets up, the potion " + sP + " is gone");
	TakeItemFromCharacter(pchar, sP);
	Log_Info("Вы подняли " + NSClients[wT].NickName + ", зелье потрачено");
	CoopHost_ChatSys("Кооп: хост поднял " + NSClients[wT].NickName);
	iCoopRevUiAt = 0;
	iCoopRevTarget = -2;		// the menu is made again at the next tick
	CoopLand_RevIcon(false);		// s50k
}

// a player has used his potion on a dead friend: wT is the host (CH_HOST_ID) or a player
void CoopLand_RevByPlayer(int wBy, int wT)
{
	if (!CoopLand_InGen(wBy)) { return; }
	string sBy = NSClients[wBy].NickName;
	if (wT == CH_HOST_ID)
	{
		if (CoopLand_HostRevive()) { CoopHost_ChatSys("Кооп: " + sBy + " поднял хоста"); Log_Info("Кооп: " + sBy + " поднял вас"); }
		return;
	}
	if (wT < 0 || wT >= COOP_MAXCLIENTS || wT == wBy) { return; }
	if (CoopLand_Revive(wT)) { CoopHost_ChatSys("Кооп: " + sBy + " поднял " + NSClients[wT].NickName); }
}

// the dead host gets up: his location is loaded once more (a dead body of the game does not get up), he stands where he lay
bool CoopLand_HostRevive()
{
	if (!LAi_IsDead(pchar)) { return false; }
	if (bCoopRevLoad) { return false; }
	if (!CoopLand_IsOn()) { return false; }
	if (!CoopLand_HostReady()) { return false; }
	// s50j: the dead body of the host tells nothing of its place (it was the point 0 of the location): where he lived last
	if (!bCoopHostAOk) { Trace("COOP s50j: the place of the dead host is not known"); }
	fCoopRevX = fCoopHostAX;
	fCoopRevY = fCoopHostAY;
	fCoopRevZ = fCoopHostAZ;
	fCoopRevAy = fCoopHostAAy;
	string sGrp = "goto";
	string sLct = LAi_FindNearestFreeLocator("goto", fCoopRevX, fCoopRevY, fCoopRevZ);
	if (sLct == "") { sGrp = "reload"; sLct = LAi_FindNearestFreeLocator("reload", fCoopRevX, fCoopRevY, fCoopRevZ); }
	if (sLct == "") { sGrp = "rld"; sLct = LAi_FindNearestFreeLocator("rld", fCoopRevX, fCoopRevY, fCoopRevZ); }
	if (sLct == "") { Trace("COOP s50d: the host cannot get up: no locator"); return false; }
	Trace("COOP s50j: the host gets up at " + fCoopRevX + ", " + fCoopRevZ + " (" + sGrp + " " + sLct + ")");
	float fMax = LAi_GetCharacterMaxHP(pchar);
	if (fMax < 1.0) { fMax = 1.0; }
	LAi_SetHP(pchar, fMax * 0.5, fMax);
	DeleteAttribute(&CoopHost, "Dead");
	InterfaceStates.Launched = false;
	string sHLoc = pchar.location;		// s50k: a failed new body left the location "none" (10:02: the host loaded "none", dark; the players saw "Где: None")
	if (CoopLand_HostUpHere(sGrp, sLct)) { return true; }		// s50e: no load of the location
	pchar.location = sHLoc;
	pchar.location.group = sGrp;
	pchar.location.locator = sLct;
	bCoopRevLoad = true;
	iCoopRevAt = Net_GetTickCount();
	Trace("COOP s50d: the host gets up: " + sHLoc + " is loaded again (" + sGrp + " " + sLct + ")");
	DoReloadCharacterToLocation(sHLoc, sGrp, sLct);
	return true;
}

// the load of the revive: the players are not told an end of the location (30 s at most)
bool CoopLand_RevWait(int iNow)
{
	if (!bCoopRevLoad) { return false; }
	int iAgo = iNow - iCoopRevAt;
	if (iAgo >= 0 && iAgo < 30000) { return true; }
	bCoopRevLoad = false;
	Trace("COOP s50d: the load of the revive of the host took too long");
	return false;
}

// the location is there again: the host where he lay, his NPC are a new list of the same set, the officers come in anew
void CoopLand_RevLoaded()
{
	bCoopRevLoad = false;
	if (!TeleportCharacterToPosAy(pchar, fCoopRevX, fCoopRevY, fCoopRevZ, fCoopRevAy)) { Trace("COOP s50d: the host stays at the locator"); }
	DeleteAttribute(&CoopLandH, "Npc");
	CoopLandH.Npc.num = 0;
	iCoopNpcListAt = 0;
	iCoopNpcStateAt = 0;
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopLand_IsMember(i)) { continue; }
		if (CheckAttribute(&NSClients[i], "Coop.Dead")) { if (sti(NSClients[i].Coop.Dead) == CoopLand_Gen()) { continue; } }
		NSClients[i].Coop.Loaded = -1;
	}
	bCoopRevOD = false;
	iCoopRevTarget = -1;
	Log_Info("Вы снова в строю");
	Trace("COOP s50d: the host is up in " + pchar.location);
}
// s50e: the host gets up where he lies, the location stays: his body is made anew (the body of the death task of the game
// does not get up), the camera and the locator groups of the hero go to the new body as at the load of a location
bool CoopLand_HostUpHere(string sGrp, string sLct)
{
	string sLoc = pchar.location;
	Dead_DelLoginedCharacter(pchar);		// no corpse of the host to search any more
	ChangeCharacterAddressGroup(pchar, "none", "", "");		// s50k: the dead body leaves the location, its entity stays (as of the officers): no IsEntity test here
	ChangeCharacterAddressGroup(pchar, sLoc, sGrp, sLct);
	if (!IsEntity(pchar)) { Trace("COOP s50e: the host has no new body: the location is loaded again"); return false; }
	if (SendMessage(pchar, "ls", MSG_CHARACTER_EX_MSG, "IsDead") != 0) { Trace("COOP s50k: the body of the host is the dead one still: the location is loaded again"); return false; }
	TeleportCharacterToPosAy(pchar, fCoopRevX, fCoopRevY, fCoopRevZ, fCoopRevAy);
	AddCharacterLocatorGroup(pchar, "reload");
	AddCharacterLocatorGroup(pchar, "camdetector");
	AddCharacterLocatorGroup(pchar, "item");
	AddCharacterLocatorGroup(pchar, "randitem");
	AddCharacterLocatorGroup(pchar, "box");
	AddCharacterLocatorGroup(pchar, "teleport");
	SendMessage(&locCamera, "li", 30500, pchar);		// MSG_CAMERA_SETTARGET: the camera follows the new body
	locCameraFollow();
	LAi_SetPlayerType(pchar);
	CoopLand_MushAngles();
	NetLand_MushHand(pchar);
	Log_Info("Вы снова в строю");
	Trace("COOP s50e: the host is up where he lay in " + sLoc + " (a new body, the location stays)");
	return true;
}
// s50g: the death of the host goes to the players (as the death of a player, NSC_LAND_DEAD_R): his puppet falls by the death
// task and stays lying (the revive: its health is > 0 again, a new body)
void CoopLand_HostDeadTick()
{
	if (!LAi_IsDead(pchar)) { bCoopHostDeadSent = false; return; }
	if (bCoopHostDeadSent) { return; }
	bCoopHostDeadSent = true;
	int iVar = 5 + rand(1);
	if (SendMessage(pchar, "ls", MSG_CHARACTER_EX_MSG, "IsFightMode") != 0) { iVar = 1 + rand(3); }
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_LAND);
	NMAddByte(iSMsg, CH_LAND_DEAD_R);
	NMAddClientID(iSMsg, CH_HOST_ID);
	NMAddClientID(iSMsg, DST_INVALID);
	NMAddWord(iSMsg, 0);
	NMAddByte(iSMsg, iVar);
	CoopLand_SendOthers(DST_INVALID, iSMsg, true);
	NMDelete(iSMsg);
	Trace("COOP s50g: the players are told that the host is dead (death " + iVar + "), he fell at " + fCoopHostAX + ", " + fCoopHostAZ);
}
// s50h: why the menu does not offer to get a friend up (the test of 8:32: no line at all): every 3 s while a dead friend lies
// within 8 m of the host
int iCoopRevDiagAt = 0;
void CoopLand_RevDiag(int iNow)
{
	if (iNow - iCoopRevDiagAt < 3000 && iNow >= iCoopRevDiagAt) { return; }
	if (LAi_IsDead(pchar)) { return; }
	float fHX = 0.0;
	float fHY = 0.0;
	float fHZ = 0.0;
	GetCharacterPos(pchar, &fHX, &fHY, &fHZ);
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopLand_IsMember(i)) { continue; }
		if (!CheckAttribute(&NSClients[i], "Coop.Dead")) { continue; }
		if (sti(NSClients[i].Coop.Dead) != CoopLand_Gen()) { continue; }
		string sNick = NSClients[i].NickName;
		int iC = CoopLand_OffChr(i);
		if (iC < 0) { iCoopRevDiagAt = iNow; Trace("COOP s50h: revive check: " + sNick + " is dead, his officer is gone"); return; }
		ref ch = &Characters[iC];
		if (!IsEntity(ch)) { iCoopRevDiagAt = iNow; Trace("COOP s50h: revive check: " + sNick + " is dead, his officer has no body"); return; }
		float fD = CoopLand_BodyDist(ch, fHX, fHZ);		// s50j
		if (fD > 12.0) { continue; }
		iCoopRevDiagAt = iNow;
		int iCorpse = 0;
		if (CheckAttribute(ch, "CoopCorpse")) { iCorpse = 1; }
		int iOD = 0;
		if (CheckAttribute(&objLandInterface, "Commands.OutDoor.picNum")) { iOD = 1; }
		string sFell = "?";
		if (CheckAttribute(ch, "CoopDeadX")) { sFell = ch.CoopDeadX + ", " + ch.CoopDeadZ; }
		Trace("COOP s50j: revive check: " + sNick + " lies " + fD + " m away (the menu needs " + CH_REV_DIST + "), he fell at " + sFell + ", the host at " + fHX + ", " + fHZ + ", corpse " + iCorpse + ", potion <" + CoopLand_RevPotion(pchar) + ">, the door <" + chrWaitReloadLocator + ">, the door command " + iOD + ", target " + iCoopRevTarget + ", reload " + bCoopRevLoad);
		return;
	}
}
// s50i: a dead player stays dead in the next locations until the host or a friend gets him up (CoopLand_Revive)
bool CoopLand_DeadKept(int wID)
{
	if (!CheckAttribute(&NSClients[wID], "Coop.DeadKeep")) { return false; }
	if (sti(NSClients[wID].Coop.DeadKeep) == 0) { return false; }
	return true;
}

// the officer has loaded a new location (not dead here yet): the body of the old location is no corpse here (its health 0 went
// as 10000 of damage to the player at every tick); a dead player is told that he is still dead (2 s after the load: the host
// brings him to himself first), at most 3 times
void CoopLand_DeadKeepTick(int wID, ref ch, int iNow)
{
	int iGen = CoopLand_Gen();
	if (CheckAttribute(ch, "CoopCorpse"))
	{
		if (sti(ch.CoopCorpse) != iGen)
		{
			DeleteAttribute(ch, "CoopCorpse");
			float fBuf = CH_OFF_HPBUF;
			if (CheckAttribute(ch, "CoopHPSet")) { fBuf = stf(ch.CoopHPSet); }
			if (fBuf < 1.0) { fBuf = CH_OFF_HPBUF; }
			ch.chr_ai.hp = fBuf;
			Trace("COOP s50i: the officer " + ch.id + " is no corpse in the new location");
		}
	}
	if (!CoopLand_DeadKept(wID)) { return; }
	int iDKGen = -1;
	if (CheckAttribute(&NSClients[wID], "Coop.DKGen")) { iDKGen = sti(NSClients[wID].Coop.DKGen); }
	if (iDKGen != iGen)
	{
		NSClients[wID].Coop.DKGen = iGen;
		NSClients[wID].Coop.DKAt = iNow + 2000;
		NSClients[wID].Coop.DKN = 0;
		return;
	}
	if (iNow - sti(NSClients[wID].Coop.DKAt) < 0) { return; }
	int iN = sti(NSClients[wID].Coop.DKN);
	if (iN >= 3) { return; }
	iN++;
	NSClients[wID].Coop.DKN = iN;
	NSClients[wID].Coop.DKAt = iNow + 4000;
	CoopLand_SendAdm(wID, CH_LANDADM_STAYDEAD);
	Trace("COOP s50i: " + NSClients[wID].NickName + " is still dead in " + CoopLandH.Loc + ": his game is told (" + iN + ")");
}
// s50j: Location.dll answers nothing to a message for a dead character (only its exit from the location): GetCharacterPos of a
// body gives nothing (the distance was the one to the point 0 of the location). The places are kept while they live
void CoopLand_HostAliveTick()
{
	float fX = 0.0;
	float fY = 0.0;
	float fZ = 0.0;
	float fAy = 0.0;
	if (!GetCharacterPos(pchar, &fX, &fY, &fZ)) { return; }
	GetCharacterAy(pchar, &fAy);
	fCoopHostAX = fX;
	fCoopHostAY = fY;
	fCoopHostAZ = fZ;
	fCoopHostAAy = fAy;
	bCoopHostAOk = true;
}

// the officer falls (CoopLand_OffDead, before the death task): his place, else the last packet of his player
void CoopLand_DeadPosKeep(ref ch)
{
	float fX = 0.0;
	float fY = 0.0;
	float fZ = 0.0;
	float fAy = 0.0;
	if (GetCharacterPos(ch, &fX, &fY, &fZ)) { GetCharacterAy(ch, &fAy); }
	else
	{
		if (!CheckAttribute(ch, "CoopT.x"))
		{
			DeleteAttribute(ch, "CoopDeadX");
			Trace("COOP s50j: the place of the fall of " + ch.id + " is not known");
			return;
		}
		fX = stf(ch.CoopT.x);
		fY = stf(ch.CoopT.y);
		fZ = stf(ch.CoopT.z);
		fAy = stf(ch.CoopT.ay);
	}
	ch.CoopDeadX = fX;
	ch.CoopDeadY = fY;
	ch.CoopDeadZ = fZ;
	ch.CoopDeadAy = fAy;
	Trace("COOP s50j: the officer " + ch.id + " falls at " + fX + ", " + fZ + " (the host at " + fCoopHostAX + ", " + fCoopHostAZ + ")");
}

// the distance from the host (fHX, fHZ) to the officer: his body while it lives, the place where he fell when dead
float CoopLand_BodyDist(ref ch, float fHX, float fHZ)
{
	float fX = 0.0;
	float fY = 0.0;
	float fZ = 0.0;
	if (!GetCharacterPos(ch, &fX, &fY, &fZ))
	{
		if (CheckAttribute(ch, "CoopDeadX"))
		{
			fX = stf(ch.CoopDeadX);
			fZ = stf(ch.CoopDeadZ);
		}
		else
		{
			if (!CheckAttribute(ch, "CoopT.x")) { return 1000.0; }
			fX = stf(ch.CoopT.x);
			fZ = stf(ch.CoopT.z);
		}
	}
	return sqrt((fX - fHX) * (fX - fHX) + (fZ - fHZ) * (fZ - fHZ));
}

// the host stands at the body of a friend without a healing potion: he is told (every 15 s at most)
void CoopLand_RevHint(int iNow)
{
	if (iNow - iCoopRevHintAt < 15000 && iNow >= iCoopRevHintAt) { return; }
	int wN = CoopLand_RevNear();
	if (wN < 0) { return; }
	iCoopRevHintAt = iNow;
	Log_Info("Чтобы поднять " + NSClients[wN].NickName + ", нужно лечебное зелье");
	Trace("COOP s50j: the host stands at the body of " + NSClients[wN].NickName + " without a healing potion");
}
// s50k: the icon of the quick action (the place of the icon of a chest / of a thing on the ground): the healing potion while
// the menu offers to get a dead friend up. The engine reads ActiveActions.<name>.IconNum when the action is set
// (battle_interface.dll), so the attribute is made here and deleted at once (no stale icon after a load of the location)
void CoopLand_RevIcon(bool bOn)
{
	if (!IsEntity(&ILogAndActions)) { return; }
	string sAct = g_ActiveActionName;
	if (!bOn)
	{
		if (sAct == "CoopRevive") { Log_SetActiveAction("Nothing"); Trace("COOP s50k: the icon of the potion is hidden"); }
		return;
	}
	if (!CheckAttribute(&ILogAndActions, "type")) { return; }
	if (ILogAndActions.type != "land") { return; }
	if (sAct != "" && sAct != "Nothing") { if (sAct != "CoopRevive") { return; } }		// a chest / a thing / a door keeps its icon
	ILogAndActions.ActiveActions.CoopRevive.IconNum = 21;		// battle_interface\LandCommands.tga: the healing potion
	ILogAndActions.ActiveActions.CoopRevive.Text = "";
	Log_SetActiveAction("CoopRevive");
	DeleteAttribute(&ILogAndActions, "ActiveActions.CoopRevive");
	if (sAct != "CoopRevive") { Trace("COOP s50k: the icon of the potion is shown"); }
}

// s50k: the quick action of the icon of the potion (the handler of the game has no case of it): the friend of the menu gets up
void CoopLand_FastCmd()
{
	string sFc = GetEventData();
	if (sFc != "CoopRevive") { return; }
	Trace("COOP s50k: the quick action of the icon of the potion");
	CoopLand_RevAct("quick");
	CoopLand_RevIcon(false);
}
// ================================================================================================
// s50l: the fight of the host with a player ("Урон от своих") as the land duel of net\Land.c has it
// ================================================================================================
// the host has fired (Location_CharacterFire of the game, CoopLand_OnFire): his shot goes to the players now. It went at the
// start of the animation of the shot before: the damage came at the key, before the pistol / the musket was aimed
void CoopLand_HostShotFired()
{
	if (!CoopLand_IsOn() || !CoopHost_FF()) { return; }
	if (iCoopHReactLog < 80) { iCoopHReactLog++; Trace("COOP s50l: the host fires: his shot goes to the players now"); }
	CoopLand_HostBlowDo("Shot");
}

// what the host sees of the player at the touch of his blade (the fight state of the animation packets of the player): the view
// word of a duel (1 the block, 2 the dodge, 3 the feint, + 4 a break blow, + 64 the perk Sliding of the host). The game of the
// player counts a block / a dodge that either side saw
int CoopLand_HostSeen(int wID, string sType)
{
	int iCFS = -1;
	if (CheckAttribute(&NSClients[wID], "Coop.AnimFS")) { iCFS = sti(NSClients[wID].Coop.AnimFS); }
	int iV = 0;
	if (iCFS == 13 || iCFS == 14) { iV = 1; }
	if (iCFS == 16) { iV = 2; }
	if (iCFS == 5) { iV = 3; }
	if (sType == "break") { iV = iV + 4; }
	if (CheckCharacterPerk(pchar, "sliding")) { if (rand(100) < 20) { iV = iV + 64; } }
	return iV;
}

// the blow of the host goes into the dodge / the feint of the player as his packets show it: the host is thrown back at once
// (the attacker of a duel does it at the touch, NetLand_AttRes); the answer of the player does not show it a second time
bool CoopLand_HostPred(int wID, int iView)
{
	int iSeen = iView - (iView / 4) * 4;
	int iPred = -1;
	if (iSeen == 2) { iPred = CH_RES_PARRY; }
	if (iSeen == 3) { iPred = CH_RES_FEINT; }
	if (iPred < 0) { return false; }
	NSClients[wID].Coop.HPred = iPred;
	NSClients[wID].Coop.HPredAt = Net_GetTickCount();
	if (iPred == CH_RES_PARRY) { CoopLand_HostFightReact(10, 0, "hit_parry", CH_T_STAGGER); }
	else { CoopLand_HostFightReact(9, 0, "hit_feint", CH_T_STAGGER); }
	Trace("COOP s50l: the blow of the host goes into the " + CoopLand_ResName(iPred) + " of " + NSClients[wID].NickName + " on his screen: the host is thrown back now");
	return true;
}

// the player tells what became of a blow / a shot of the host (net\Land.c NetLand_ApplyHit -> NetLand_SendHitRes(CH_HOST_ID)),
// taken as NetLand_OnHitRes of the attacker of a duel: his dodge throws the host back (hit_parry), his feint gives the host
// hit_feint (the player strikes back on his side)
void CoopLand_HostHitRes(int wID, int iRes)
{
	if (!CoopLand_IsMember(wID)) { return; }
	int iNow = Net_GetTickCount();
	if (CheckAttribute(&NSClients[wID], "Coop.HResAt") && CheckAttribute(&NSClients[wID], "Coop.HResK"))
	{
		int iAgoR = iNow - sti(NSClients[wID].Coop.HResAt);
		if (sti(NSClients[wID].Coop.HResK) == iRes && iAgoR >= 0 && iAgoR < 150) { return; }		// the second copy
	}
	NSClients[wID].Coop.HResAt = iNow;
	NSClients[wID].Coop.HResK = iRes;
	// s50m: half a ping to him (the answer comes a ping after the blow); a hit that his game did not take is no clean hit
	if (CheckAttribute(&NSClients[wID], "Coop.HSentAt"))
	{
		int iRtt = iNow - sti(NSClients[wID].Coop.HSentAt);
		DeleteAttribute(&NSClients[wID], "Coop.HSentAt");
		if (iRtt >= 0 && iRtt < 1500)
		{
			int iHalf = iRtt / 2;
			if (CheckAttribute(&NSClients[wID], "Coop.HLat")) { iHalf = (sti(NSClients[wID].Coop.HLat) * 3 + iHalf) / 4; }
			NSClients[wID].Coop.HLat = iHalf;
		}
	}
	if (iRes != CH_RES_HIT) { DeleteAttribute(&NSClients[wID], "Coop.HRaceAt"); }
	int iPred = -1;
	if (CheckAttribute(&NSClients[wID], "Coop.HPredAt"))
	{
		int iPredAgo = iNow - sti(NSClients[wID].Coop.HPredAt);
		if (iPredAgo >= 0 && iPredAgo < 1500) { iPred = sti(NSClients[wID].Coop.HPred); }
	}
	DeleteAttribute(&NSClients[wID], "Coop.HPredAt");
	Trace("COOP s50l: the blow of the host on " + NSClients[wID].NickName + ": " + CoopLand_ResName(iRes) + " on his screen (the host has shown: " + CoopLand_ResName(iPred) + ")");
	if (LAi_IsDead(pchar)) { return; }
	if (iRes == CH_RES_PARRY && iPred != CH_RES_PARRY) { CoopLand_HostFightReact(10, 0, "hit_parry", CH_T_STAGGER); }
	if (iRes == CH_RES_FEINT && iPred != CH_RES_FEINT) { CoopLand_HostFightReact(9, 0, "hit_feint", CH_T_STAGGER); }
}

string CoopLand_ResName(int iRes)
{
	if (iRes == CH_RES_BLOCK) { return "block"; }
	if (iRes == CH_RES_PARRY) { return "dodge"; }
	if (iRes == CH_RES_MISS) { return "miss"; }
	if (iRes == CH_RES_HIT) { return "hit"; }
	if (iRes == CH_RES_FEINT) { return "feint"; }
	return "nothing";
}

// the result of a blow of a player on the host to that player (NSC_LAND_HITRES_R from the victim CH_HOST_ID, as the server of a
// duel relays it): his screen shows the block of the host (block_hit of the puppet) / throws his hero back by the dodge
void CoopLand_SendHostRes(int wAtt, int iRes)
{
	if (wAtt < 0 || wAtt >= COOP_MAXCLIENTS) { return; }
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_LAND);
	NMAddByte(iSMsg, CH_LAND_HITRES_R);
	NMAddClientID(iSMsg, CH_HOST_ID);
	NMAddByte(iSMsg, iRes);
	NetServer_SendMessage(wAtt, iSMsg, false);
	NetServer_SendMessage(wAtt, iSMsg, false);
	NMDelete(iSMsg);
}

// every frame on land: the last frame of the block / the dodge of the host
void CoopLand_HostDefTick(int iNow)
{
	if (!IsEntity(pchar)) { return; }
	if (LAi_IsDead(pchar)) { return; }
	int iPk = SendMessage(pchar, "ls", MSG_CHARACTER_EX_MSG, "GetFightState");
	if (iPk == 0) { return; }
	int iSt = iPk - (iPk / 256) * 256;
	if (iSt == 16) { iCoopHDdgAt = iNow; }
	if (iSt == 13 || iSt == 14) { iCoopHBlkAt = iNow; }
}

// the defence of the host for a blow of a player (NetLand_HeroDefence of a duel): 1 the block, 2 the dodge, 3 the feint. The
// blow comes half a ping after the touch on the screen of the player: a block / a dodge of the last CH_DEF_MS counts while the
// host does nothing else now (no swing, no reaction)
int CoopLand_HostDefence(int iNow)
{
	int iPk = SendMessage(pchar, "ls", MSG_CHARACTER_EX_MSG, "GetFightState");
	int iSt = iPk - (iPk / 256) * 256;
	if (iPk != 0)
	{
		if (iSt == 16) { return 2; }
		if (iSt == 5) { return 3; }
		if (iSt == 13 || iSt == 14) { return 1; }
		if (iSt != 0) { return 0; }
	}
	if (CoopLand_RecentMs(iCoopHDdgAt, iNow, CH_DEF_MS)) { return 2; }
	if (CoopLand_RecentMs(iCoopHBlkAt, iNow, CH_DEF_MS)) { return 1; }
	return 0;
}

bool CoopLand_RecentMs(int iAt, int iNow, int iMs)
{
	if (iAt == 0) { return false; }
	int iAgo = iNow - iAt;
	if (iAgo >= 0 && iAgo < iMs) { return true; }
	return false;
}

// a reaction of the host by the game's own fight state (NetLand_HeroFightReact of a duel): 8 a hit, 9 the counter blow of a
// feint, 10 thrown back by a dodge, 12 a shot, 14 a blow in the block, 15 the block broken. His swing / another reaction is
// broken first, a new hit in a hit reaction begins it again (one SetFightState before: some hits had no reaction). If the game
// does not take the state (CoopLand_HostReactChk), once more out of 0, then the animation by its name
void CoopLand_HostFightReact(int iState, int iSub, string sName, int iDur)
{
	if (!IsEntity(pchar)) { return; }
	if (LAi_IsDead(pchar)) { return; }
	if (SendMessage(pchar, "ls", MSG_CHARACTER_EX_MSG, "IsFightMode") == 0)
	{
		// the sword is not out: the game's own hit of a man without a weapon (no block, no throw back without it)
		if (iState == 14 || iState == 9 || iState == 10) { return; }
		SendMessage(pchar, "ls", MSG_CHARACTER_EX_MSG, "NoFightHit");
		return;
	}
	int iPk = SendMessage(pchar, "ls", MSG_CHARACTER_EX_MSG, "GetFightState");
	int iCur = iPk - (iPk / 256) * 256;
	if (iPk != 0 && iState != 14)
	{
		bool bBreak = false;
		if (iCur >= 1 && iCur <= 7) { bBreak = true; }
		if (iCur >= 8 && iCur <= 12 && iCur != iState) { bBreak = true; }
		if (iCur == 8 && iState == 8) { bBreak = true; }
		if (iCur >= 15) { bBreak = true; }
		if (bBreak) { SendMessage(pchar, "ls", MSG_CHARACTER_EX_MSG, "BreakFight"); }
	}
	// s50m: the fight controls wait from this very frame (the game shows the state a frame later)
	iCoopHStunUntil = Net_GetTickCount() + 150;
	iCoopHStunLvl = 2;
	if (iState == 14) { iCoopHStunLvl = 1; }
	CoopLand_HostLockTick(Net_GetTickCount());
	SendMessage(pchar, "lsll", MSG_CHARACTER_EX_MSG, "SetFightState", iState, iSub);
	iCoopHReactId++;
	PostEvent("CoopLand_HostReactChk", 70, "llllls", CoopLand_Gen(), iCoopHReactId, iState, iDur, 0, sName);
}

// 70 ms after a reaction was asked from the game: has it taken it? (NetLand_ReactCheck of a duel)
void CoopLand_HostReactChk()
{
	int iGen = GetEventData();
	int iId = GetEventData();
	int iState = GetEventData();
	int iDur = GetEventData();
	int iTry = GetEventData();
	string sName = GetEventData();
	if (iGen != CoopLand_Gen() || iId != iCoopHReactId) { return; }
	if (!IsEntity(pchar)) { return; }
	if (LAi_IsDead(pchar)) { return; }
	int iPk = SendMessage(pchar, "ls", MSG_CHARACTER_EX_MSG, "GetFightState");
	int iCur = iPk - (iPk / 256) * 256;
	if (iCur == iState)
	{
		if (iCoopHReactLog < 80) { iCoopHReactLog++; Trace("COOP s50l: the host takes the reaction state " + iState + " (try " + iTry + ")"); }
		return;
	}
	if (iTry == 0)
	{
		// the game went back to the block at once (the key is held), or did not leave the state it was in: once more out of 0
		if (iState != 14) { SendMessage(pchar, "ls", MSG_CHARACTER_EX_MSG, "BreakFight"); }
		else { SendMessage(pchar, "lsll", MSG_CHARACTER_EX_MSG, "SetFightState", 0, 0); }
		SendMessage(pchar, "lsll", MSG_CHARACTER_EX_MSG, "SetFightState", iState, 0);
		PostEvent("CoopLand_HostReactChk", 70, "llllls", iGen, iId, iState, iDur, 1, sName);
		return;
	}
	Trace("COOP s50l: the host did not take the reaction state " + iState + ", it is in " + iCur + ": " + sName + " is played by its name");
	SendMessage(pchar, "lsll", MSG_CHARACTER_EX_MSG, "SetFightState", 0, 0);
	int iLeft = iDur - 140;
	if (iLeft < 150) { iLeft = 150; }
	iCoopHStunUntil = Net_GetTickCount() + iLeft;		// s50m: the fight controls wait while the name plays
	iCoopHStunLvl = 2;
	if (iState == 14) { iCoopHStunLvl = 1; }
	CharacterPlayAction(pchar, sName);
	PostEvent("CoopLand_HostReactEnd", iLeft, "ll", iGen, iId);
}

void CoopLand_HostReactEnd()
{
	int iGen = GetEventData();
	int iId = GetEventData();
	if (iGen != CoopLand_Gen() || iId != iCoopHReactId) { return; }
	if (!IsEntity(pchar)) { return; }
	if (LAi_IsDead(pchar)) { return; }
	CharacterPlayAction(pchar, "");
}

// the blow of the player went into the feint of the host: he strikes back (attack_feintc of the number of his feint), as the
// hero of a duel (NetLand_HeroCounter); the counter blow is a blow of the host (CoopLand_HostBlowCheck)
void CoopLand_HostCounter()
{
	if (!IsEntity(pchar)) { return; }
	if (LAi_IsDead(pchar)) { return; }
	int iPk = SendMessage(pchar, "ls", MSG_CHARACTER_EX_MSG, "GetFightState");
	int iCur = iPk - (iPk / 256) * 256;
	if (iCur == 6) { return; }		// the game is in the counter blow already
	string sA = CoopLand_GetAnim(pchar, 0);
	int iVar = 1;
	int iLenA = strlen(sA);
	if (findSubStr(sA, "attack_feint_", 0) == 0 && iLenA > 13) { iVar = sti(strcut(sA, iLenA - 1, iLenA - 1)); }
	if (iVar < 1 || iVar > 4) { iVar = 1; }
	SendMessage(pchar, "lsll", MSG_CHARACTER_EX_MSG, "SetFightState", 6, iVar - 1);
	int iPk2 = SendMessage(pchar, "ls", MSG_CHARACTER_EX_MSG, "GetFightState");
	Trace("COOP s50l: the host strikes back from his feint: attack_feintc_" + iVar + ", state " + iCur + " -> " + (iPk2 - (iPk2 / 256) * 256));
}
// ================================================================================================
// s50m: the blows on the way at once, the reactions of the host
// ================================================================================================
// a blow of a player that comes right after a clean hit of the host on him went through his hit reaction: his game had not
// got the hit when he struck (each side decides the blows on itself). It was struck later than the hit of the host when it
// comes more than half a ping after it, and before CH_RACE_MS it is no new swing after the reaction. His game does the same
// with a blow of the host (net\Land.c NetLand_RaceMiss): of two blows on the way at once the first one hits. A block / a dodge
// / a feint / a miss answered for the hit has taken it back (CoopLand_HostHitRes); a counter blow of a feint is never one
bool CoopLand_HostRace(int wAtt, int iNow)
{
	if (!CheckAttribute(&NSClients[wAtt], "Coop.HRaceAt")) { return false; }
	int iAgo = iNow - sti(NSClients[wAtt].Coop.HRaceAt);
	int iLat = CoopLand_HostLat(wAtt);
	int iWin = CH_RACE_MS;
	if (iWin < iLat * 2 + 100) { iWin = iLat * 2 + 100; }
	if (iAgo <= iLat || iAgo >= iWin) { return false; }
	int iCFS = -1;
	if (CheckAttribute(&NSClients[wAtt], "Coop.AnimFS")) { iCFS = sti(NSClients[wAtt].Coop.AnimFS); }
	if (iCFS == 6) { return false; }		// the counter blow of his feint
	DeleteAttribute(&NSClients[wAtt], "Coop.HRaceAt");
	if (iCoopHRaceLog < 60) { iCoopHRaceLog++; Trace("COOP s50m: the blow of " + NSClients[wAtt].NickName + " comes " + iAgo + " ms after the clean hit of the host on him (half a ping " + iLat + "): it went through his hit reaction, a miss"); }
	return true;
}

// half a ping to a player: measured by the answers to the blows of the host (CoopLand_HostHitRes)
int CoopLand_HostLat(int wID)
{
	int iLat = CH_LAT_DEF;
	if (CheckAttribute(&NSClients[wID], "Coop.HLat")) { iLat = sti(NSClients[wID].Coop.HLat); }
	if (iLat < 5) { iLat = 5; }
	if (iLat > 300) { iLat = 300; }
	return iLat;
}

// the dll plays every hit reaction of the host while the friendly fire is on (NetDuel, as the hero of a duel has it: net\Land.c
// NetLand_AfterLoad). Single player skips half of the hit reactions of the player and a third of his blows in the block at
// random: a hit of a player had no reaction ("did not take the reaction state 8, it is in 0"), the host swung on. The flag lives
// in the dll (a load of the host does not clear it): it is told again every 3 s, and off at the end (CoopLand_HostFightOff)
void CoopLand_HostDuelTick(int iNow)
{
	bool bWant = CoopHost_FF();
	int iAgo = iNow - iCoopHDuelAt;
	if (bWant == bCoopHDuel)
	{
		if (iAgo >= 0 && iAgo < 3000) { return; }
	}
	CoopLand_HostDuelSet(bWant);
}

void CoopLand_HostDuelSet(bool bOn)
{
	iCoopHDuelAt = Net_GetTickCount();
	if (!IsEntity(pchar)) { return; }
	int iV = 0;
	if (bOn) { iV = 1; }
	int iAns = SendMessage(pchar, "lsl", MSG_CHARACTER_EX_MSG, "NetDuel", iV);
	if (bOn != bCoopHDuel) { Trace("COOP s50m: the dll plays every hit reaction of the host: " + bOn + " (it answers " + iAns + ")"); }
	bCoopHDuel = bOn;
}

// how much of the fight controls of the host must wait now (net\Land.c NetLand_StunLevel of a duel): 2 everything (a hit,
// thrown back, the block broken, his dodge), 1 the swings (a blow in the block: the block stays), 0 nothing. The game lets a
// swing / a block break a hit reaction of the player: the host struck through the hits of a player. Only with the friendly fire
int CoopLand_HostStunLvl(int iNow)
{
	if (!CoopHost_FF() || !CoopLand_IsOn()) { return 0; }
	if (!IsEntity(pchar)) { return 0; }
	if (LAi_IsDead(pchar)) { return 0; }
	int iLvl = 0;
	int iPk = SendMessage(pchar, "ls", MSG_CHARACTER_EX_MSG, "GetFightState");
	if (iPk != 0)
	{
		int iSt = iPk - (iPk / 256) * 256;
		if (iSt >= 8 && iSt <= 12) { iLvl = 2; }
		if (iSt == 15 || iSt == 16) { iLvl = 2; }
		if (iSt == 14) { iLvl = 1; }
	}
	int iLeft = iCoopHStunUntil - iNow;
	if (iCoopHStunUntil != 0 && iLeft > 0 && iLeft < 3000)
	{
		if (iCoopHStunLvl > iLvl) { iLvl = iCoopHStunLvl; }
	}
	return iLvl;
}

void CoopLand_HostLockTick(int iNow)
{
	CoopLand_HostLock(CoopLand_HostStunLvl(iNow), false);
}

// the fight controls of the host locked by the engine (net\Land.c NetLand_LockFight of a duel). ChrFire is not touched: the
// noclip of the admin locks it (CoopAdm_LockHero)
void CoopLand_HostLock(int iLvl, bool bForce)
{
	if (iLvl == iCoopHLockLvl && !bForce) { return; }
	bool bAtt = false;
	bool bBlk = false;
	if (iLvl >= 1) { bAtt = true; }
	if (iLvl >= 2) { bBlk = true; }
	LockControl("ChrAttackBase", bAtt);
	LockControl("ChrAltAttackBase", bAtt);
	LockControl("ChrAttackBreakBase", bAtt);
	LockControl("ChrAttackChoseBase", bAtt);
	LockControl("ChrAttackFast2", bAtt);
	LockControl("ChrAttackForce2", bAtt);
	LockControl("ChrAttackBreak", bAtt);
	LockControl("ChrAttackRound", bAtt);
	LockControl("ChrAttackFient", bAtt);
	LockControl("ChrParry", bAtt);
	LockControl("ChrBlock", bBlk);
	if (iCoopHReactLog < 80 && iLvl != iCoopHLockLvl) { iCoopHReactLog++; Trace("COOP s50m: the fight controls of the host locked " + iLvl + " (was " + iCoopHLockLvl + ")"); }
	iCoopHLockLvl = iLvl;
}

// the end of the coop land / of the coop (CoopLand_End, CoopLand_Begin, CoopHost_ToMenuEvent): the controls free, the single
// player rules of the hit reactions of the player again. Always told (the numbers of a load of the host may be old ones)
void CoopLand_HostFightOff()
{
	iCoopHStunUntil = 0;
	CoopLand_HostLock(0, true);
	CoopLand_HostDuelSet(false);
}
// ================================================================ s50n
// The swings of the host are counted at the source as net\Land.c NetLand_BlowTrack does it for the hero of a player: the same
// name of a blow longer than the blow is (learned from the blows of the host that played to their end; at the source there is
// no delay of the net: a small margin, the start goes on by the length) and a swing that the game applies (ChrFgtActApply, a
// second handler here) one more than counted. s49l counted a repeat 150 ms after a length learned also from the names of the
// officers, and on a new fight state: the puppets of the clients missed swings of the spam of the host
string CoopLand_HOwnKey(string sA)
{
	if (CheckAttribute(pchar, "model.animation")) { return "own_" + sA + "_" + pchar.model.animation; }
	return "own_" + sA;
}

int CoopLand_HOwnDur(string sK)
{
	if (CheckAttribute(&CoopAnimDur, sK)) { return sti(CoopAnimDur.(sK)); }
	return 0;
}

void CoopLand_HOwnLearn(string sK, int iMs)
{
	if (iMs < 200 || iMs > 2500) { return; }
	int iOld = CoopLand_HOwnDur(sK);
	int iNew = iMs;
	if (iOld > 0)
	{
		if (iMs > iOld) { iNew = iOld + (iMs - iOld) / 3; }
		else { iNew = iOld - (iOld - iMs) / 12; }
	}
	CoopAnimDur.(sK) = iNew;
}

bool CoopLand_HApplyKnown()
{
	if (iCoopHApplyStart + iCoopHApplyTouch >= 3) { return true; }
	return false;
}

bool CoopLand_HApplyAtStart()
{
	if (iCoopHApplyStart < 3) { return false; }
	if (iCoopHApplyStart > iCoopHApplyTouch * 3) { return true; }
	return false;
}

// the name after a blow: it has played to its end (a stand, the next blow), not cut (a hit, a block, a hop, a counter blow)
bool CoopLand_BlowEndNatural(string sNext)
{
	if (sNext == "") { return false; }
	if (findSubStr(sNext, "hit_", 0) == 0) { return false; }
	if (findSubStr(sNext, "Hit", 0) == 0) { return false; }
	if (findSubStr(sNext, "block", 0) == 0) { return false; }
	if (findSubStr(sNext, "parry_", 0) == 0) { return false; }
	if (findSubStr(sNext, "straif_", 0) == 0) { return false; }
	if (findSubStr(sNext, "ecoil", 0) >= 0) { return false; }
	if (findSubStr(sNext, "hot", 0) >= 0) { return false; }
	if (findSubStr(sNext, "eath", 0) >= 0) { return false; }
	if (findSubStr(sNext, "attack_feintc", 0) == 0) { return false; }
	return true;
}

// the game applies a swing (Loc_ai\LAi_fightparams.c LAi_ChrFightActionApply has the first handler): one of the host
void CoopLand_HostFgtAct()
{
	aref rFA = GetEventData();
	string sFT = GetEventData();
	if (!CheckAttribute(rFA, "index")) { return; }
	if (sti(rFA.index) != GetMainCharacterIndex()) { return; }
	if (!CoopLand_IsOn()) { return; }
	bool bBlowT = false;
	if (sFT == "fast") { bBlowT = true; }
	if (sFT == "force") { bBlowT = true; }
	if (sFT == "round") { bBlowT = true; }
	if (sFT == "break") { bBlowT = true; }
	if (sFT == "feint") { bBlowT = true; }
	if (sFT == "feintc") { bBlowT = true; }
	if (!bBlowT) { return; }
	iCoopHTchAt = Net_GetTickCount();
	if (iCoopHTchAt == 0) { iCoopHTchAt = 1; }
	iCoopHTchSmp = 0;
}

// a new name of a blow of the host (CoopLand_HostBlowCount): the game may have applied it right before its animation began
void CoopLand_HRunStart(string sPick, int iNow)
{
	iCoopHRun0 = iNow;
	iCoopHRunRep = 0;
	iCoopHRunTch = 0;
	if (iCoopHTchAt == 0) { return; }
	int iTA = iNow - iCoopHTchAt;
	if (iTA >= 0 && iTA < 150)
	{
		iCoopHRunTch = 1;
		if (iCoopHApplyStart < 1000) { iCoopHApplyStart++; }
		if (iCoopHApplyStart <= 3) { Trace("COOP s50n: the game applies the swing " + sPick + " of the host " + iTA + " ms before its animation (at its start)"); }
	}
	iCoopHTchAt = 0;
}

// a run of the same name of a blow of the host is over (sCoopHostBlowName is still its name): its length is learned when it
// has played to its end
void CoopLand_HRunEnd(string sNext, int iNow)
{
	if (sCoopHostBlowName == "") { return; }
	if (!CoopLand_BlowEndNatural(sNext)) { return; }
	string sK = CoopLand_HOwnKey(sCoopHostBlowName);
	int iAll = iNow - iCoopHRun0;
	int iLast = iNow - iCoopHostBlowAt;
	// swings counted by the length and the game has applied fewer (it applies every one): it was one long swing
	bool bOne = false;
	if (iCoopHRunRep > 0 && CoopLand_HApplyKnown())
	{
		if (iCoopHRunTch <= iCoopHRunRep) { bOne = true; }
	}
	if (bOne)
	{
		if (iAll >= 200 && iAll <= 2500)
		{
			if (iCoopBlowLog < 60) { iCoopBlowLog++; Trace("COOP s50n: the blow " + sCoopHostBlowName + " of the host lasts " + iAll + " ms (it was taken for " + CoopLand_HOwnDur(sK) + "): one swing"); }
			CoopAnimDur.(sK) = iAll;
		}
		return;
	}
	bool bLearn = false;
	if (iCoopHRunRep == 0) { bLearn = true; }
	if (CoopLand_HApplyKnown()) { bLearn = true; }
	if (bLearn) { CoopLand_HOwnLearn(sK, iLast); }
}

// the same name of a blow of the host still plays: has the game begun it again? "" = no, else why
string CoopLand_HRepeat(string sPick, int iNow)
{
	string sWhy = "";
	// a swing applied while the same name plays (three frames later: it is not the start of another name)
	if (iCoopHTchAt != 0 && iCoopHTchSmp >= 3)
	{
		int iTAt = iCoopHTchAt;
		if (iNow - iTAt >= 40 || iNow < iTAt)
		{
			iCoopHTchAt = 0;
			int iTAge = iTAt - iCoopHostBlowAt;
			if (iCoopHRunTch == 0 && iTAge >= 120)
			{
				if (iCoopHApplyTouch < 1000) { iCoopHApplyTouch++; }
				if (iCoopHApplyTouch <= 3) { Trace("COOP s50n: the game applies the swing " + sPick + " of the host " + iTAge + " ms after its animation began (at its touch)"); }
			}
			iCoopHRunTch++;
			if (iCoopHRunTch > iCoopHRunRep + 1)
			{
				iCoopHRunRep++;
				iCoopHostBlowAt = iNow;
				if (CoopLand_HApplyAtStart()) { iCoopHostBlowAt = iTAt; }
				sWhy = "(s50n: the game has applied it)";
			}
		}
	}
	if (sWhy != "") { return sWhy; }
	if (CoopLand_HApplyAtStart()) { return ""; }
	// longer than the blow is: it has begun again
	int iD = CoopLand_HOwnDur(CoopLand_HOwnKey(sPick));
	if (iD < 250) { return ""; }
	int iAge = iNow - iCoopHostBlowAt;
	if (iAge < iD + 250 + iD / 2) { return ""; }		// s91b: was iD + 60 + iD / 8: one swing of the host counted twice
	iCoopHRunRep++;
	iCoopHostBlowAt = iCoopHostBlowAt + iD;
	if (iNow - iCoopHostBlowAt > iD) { iCoopHostBlowAt = iNow; }
	sWhy = "(s50n: longer than its " + iD + " ms)";
	return sWhy;
}

// s50n: the number of the swing of a player (CH_LAND_ANIM; 0 = an old client): true when it is newer than the last one (a
// packet may come late). It is kept always (a new connection of the client counts from 1 again)
bool CoopLand_OffBlowNum(int wID, int iFB)
{
	if (iFB <= 0) { return false; }
	int iOldN = -1;
	if (CheckAttribute(&NSClients[wID], "Coop.BlowN")) { iOldN = sti(NSClients[wID].Coop.BlowN); }
	NSClients[wID].Coop.BlowN = iFB;
	if (iOldN < 0) { return false; }
	int iDN = iFB - iOldN;
	if (iDN < 0) { iDN = iDN + 250; }
	if (iDN >= 1 && iDN <= 120) { return true; }
	return false;
}

// s50x: the heal of the admin repairs the hull and the sails of the ship (battle_interface\utils.c, the holes go too);
// a fallen mast stays (single player puts it back at the shipyard only)
string CoopAdm_ShipRepair(ref ch)
{
	bool bMastR = CoopAdm_MastsDown(ch);		// s64: the fallen masts stand again (their sails get repaired too)
	if (bMastR) { DeleteAttribute(ch, "ship.masts"); }
	ProcessHullRepair(ch, 100.0);
	CoopAdm_SailsFull(ch);		// s67: all the holes (ProcessSailRepair left some: its percent and the damage of a sail differ)
	int iCrewR = GetCrewQuantity(ch);		// s64: the crew back to the optimum
	if (iCrewR < GetOptCrewQuantity(ch)) { SetCrewQuantity(ch, GetOptCrewQuantity(ch)); }
	if (bMastR) { CoopAdm_MastsResend(ch); }
	ch.ship.HP = GetCharacterShipHP(ch);
	ch.ship.SP = GetCharacterShipSP(ch);
	Trace("COOP s50x: admin heal: the ship of " + ch.id + " is repaired (hp " + ch.ship.HP + ", sails " + ch.ship.SP + ")");
	if (bMastR) { return ", корабль, паруса, мачты и команда восстановлены (у хоста мачты встанут после следующего выхода в море)"; }
	return ", корабль, паруса и команда восстановлены";
}

// ------------------------------------------------------------------------------------------------
// s52: the rain of the host to the players: the drops of the rain entity of now (weather\WhrRain.c FillRainData blends the
// weathers of the hour), the length of a drop, the flags 1 the sound (WeatherParams.Rain), 2 the rainbow, 4 the lightning
// ------------------------------------------------------------------------------------------------
void CoopRain_SendTo(int wID, bool bGar)
{
	int iD = 0;
	int iL = 0;
	int iFl = 0;
	if (isEntity(&Rain))
	{
		if (CheckAttribute(&Rain, "NumDrops")) { iD = makeint(stf(Rain.NumDrops)); }
		if (CheckAttribute(&Rain, "DropLength")) { iL = makeint(stf(Rain.DropLength) + 0.5); }
		if (CheckAttribute(&Rain, "Rainbow.Enable")) { if (sti(Rain.Rainbow.Enable)) { iFl = iFl + 2; } }
	}
	if (CheckAttribute(&WeatherParams, "Rain")) { if (sti(WeatherParams.Rain)) { iFl = iFl + 1; } }
	if (iCurWeatherNum >= 0)
	{
		if (CheckAttribute(&Weathers[iCurWeatherNum], "Lightning.Enable")) { if (sti(Weathers[iCurWeatherNum].Lightning.Enable)) { iFl = iFl + 4; } }
	}
	if (iD < 0) { iD = 0; }
	if (iD > 60000) { iD = 60000; }
	if (iL < 0) { iL = 0; }
	if (iL > 250) { iL = 250; }
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_COOP);
	NMAddByte(iSMsg, CH_NSC_COOP_RAIN);
	NMAddWord(iSMsg, iD);
	NMAddByte(iSMsg, iL);
	NMAddByte(iSMsg, iFl);
	NetServer_SendMessage(wID, iSMsg, bGar);
	NMDelete(iSMsg);
}

// the drops and the fog of a rain on a weather (as Whr_TimeUpdate does it), or none
void CoopRain_W(int iW, bool bOn)
{
	if (iW < 0 || iW >= MAX_WEATHERS) { return; }
	if (bOn)
	{
		Weathers[iW].Rain.NumDrops = 3500 + rand(1500);
		Weathers[iW].Rain.DropLength = 4 + rand(8);
		Weathers[iW].Rain.Color = argb(0,23,23,23);
		if (!CheckAttribute(&Weathers[iW], "Bak"))
		{
			Weathers[iW].Bak.Fog.Color = Weathers[iW].Fog.Color;
			Weathers[iW].Bak.Fog.Height = Weathers[iW].Fog.Height;
			Weathers[iW].Bak.Fog.Density = Weathers[iW].Fog.Density;
			Weathers[iW].Bak.Fog.SeaDensity = Weathers[iW].Fog.SeaDensity;
			Weathers[iW].Bak.Fog.IslandDensity = Weathers[iW].Fog.IslandDensity;
			Weathers[iW].Bak.Sun.Glow.Enable = Weathers[iW].Sun.Glow.Enable;
			Weathers[iW].Bak.Sun.Overflow.Enable = Weathers[iW].Sun.Overflow.Enable;
		}
		Weathers[iW].Fog.Color = argb(0,50,60,65);
		Weathers[iW].Fog.Height = 1000;
		Weathers[iW].Fog.Density = 0.003;
		Weathers[iW].Fog.SeaDensity = 0.0022;
		Weathers[iW].Fog.IslandDensity = 0.0015;
		Weathers[iW].Sun.Glow.Enable = false;
		Weathers[iW].Sun.Overflow.Enable = false;
		return;
	}
	Weathers[iW].Rain.NumDrops = 0;
	Weathers[iW].Lightning.Enable = false;
	if (CheckAttribute(&Weathers[iW], "Bak"))
	{
		Weathers[iW].Fog.Color = Weathers[iW].Bak.Fog.Color;
		Weathers[iW].Fog.Height = Weathers[iW].Bak.Fog.Height;
		Weathers[iW].Fog.Density = Weathers[iW].Bak.Fog.Density;
		Weathers[iW].Fog.SeaDensity = Weathers[iW].Bak.Fog.SeaDensity;
		Weathers[iW].Fog.IslandDensity = Weathers[iW].Bak.Fog.IslandDensity;
		Weathers[iW].Sun.Glow.Enable = Weathers[iW].Bak.Sun.Glow.Enable;
		Weathers[iW].Sun.Overflow.Enable = Weathers[iW].Bak.Sun.Overflow.Enable;
		DeleteAttribute(&Weathers[iW], "Bak");
	}
}

// /rain: the rain of the game starts now (its stages go on in Whr_TimeUpdate) or ends now
void CoopRain_Set(bool bOn)
{
	int i;
	int iH = makeint(GetHour());
	if (bOn)
	{
		WeatherParams.Rain.ThisDay = true;
		WeatherParams.Rain.StartTime = iH;
		WeatherParams.Rain.Duration = 60 + rand(120);
		SaveCurrentQuestDateParam("Rain.Duration");
		WeatherParams.Rain = true;
		WeatherParams.Rain.Sound = true;
	}
	else
	{
		WeatherParams.Rain = false;
		WeatherParams.Rain.ThisDay = false;
		WeatherParams.Rain.Sound = false;
		DeleteAttribute(&WeatherParams, "Rain.StartTime");
	}
	CoopRain_W(iCurWeatherNum, bOn);
	CoopRain_W(iBlendWeatherNum, bOn);
	FillWeatherData(iCurWeatherNum, iBlendWeatherNum);
	Weather.isDone = "";
	if (isEntity(&Rain))
	{
		FillRainData(iCurWeatherNum, iBlendWeatherNum);
		Rain.isDone = "";
	}
	bWeatherIsRain = bOn;
	bool bNight = false;
	if (iCurWeatherNum >= 0) { if (CheckAttribute(&Weathers[iCurWeatherNum], "Night")) { if (sti(Weathers[iCurWeatherNum].Night)) { bNight = true; } } }
	Whr_SetRainSound(bOn, bNight);
	for (i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopLand_InGen(i)) { continue; }
		CoopRain_SendTo(i, true);
	}
}

// ------------------------------------------------------------------------------------------------
// s64: the list of the NPC is full: a quest NPC (or a bot, or an NPC within 30 m of a player) takes the place of the calm NPC
// farthest from the players (a quest giver stood by the host unseen by the players: "QuestCitiz_Tortuga is not sent")
// ------------------------------------------------------------------------------------------------
bool CoopLand_NpcIsQuest(ref chQ)
{
	if (CheckAttribute(chQ, "CoopBot")) { return true; }
	if (findsubstr(chQ.id, "Quest", 0) >= 0) { return true; }
	return false;
}

int CoopLand_NpcNearSwap(int iChr, int iNum)
{
	float fNew = CoopLand_NpcNearPl(&Characters[iChr]);
	if (CoopLand_NpcIsQuest(&Characters[iChr])) { fNew = 0.0; }
	if (fNew > 900.0) { return -1; }
	int kS = CoopLand_NpcFarCalm(iNum);
	if (kS < 0) { return -1; }
	int iOS = CoopLand_NpcChr(kS);
	if (iOS < 0) { return -1; }
	if (CoopLand_NpcIsQuest(&Characters[iOS])) { return -1; }
	float fOld = CoopLand_NpcNearPl(&Characters[iOS]);
	if (fOld < fNew * 4.0 + 400.0) { return -1; }
	return kS;
}

// ------------------------------------------------------------------------------------------------
// s64: heal / kill of the admin at sea: the officer gets his health back, his own ship is repaired (the crew, the masts); the
// kill sinks his own ship (an immortal player is refused)
// ------------------------------------------------------------------------------------------------
void CoopAdm_SeaHK(int wID, string sCmd, string sNick)
{
	int iO = CoopLand_OffChr(wID);
	if (iO < 0) { InterfaceStates.CoopAdm.msg = sNick + ": нет офицера"; return; }
	int iOS = CoopSea_OwnChr(wID);
	if (sCmd == "heal")
	{
		LAi_SetCurHPMax(&Characters[iO]);
		string sSh = "";
		if (iOS >= 0) { sSh = CoopAdm_ShipRepair(&Characters[iOS]); }
		InterfaceStates.CoopAdm.msg = sNick + " вылечен" + sSh;
		Trace("COOP s64: admin: heal of " + sNick + " at sea, own ship " + iOS);
		return;
	}
	if (iOS < 0) { InterfaceStates.CoopAdm.msg = sNick + ": у него нет своего корабля (убить можно на суше)"; return; }
	if (CoopLand_IsGod(wID)) { InterfaceStates.CoopAdm.msg = sNick + " бессмертен: сначала снимите бессмертие"; return; }
	ref rK;
	makeref(rK, Characters[iOS]);
	if (LAi_IsImmortal(rK)) { LAi_SetImmortal(rK, false); }
	Ship_ApplyHullHitpoints(rK, stf(rK.Ship.HP) + 100.0, KILL_BY_SPY, -1);
	InterfaceStates.CoopAdm.msg = "Корабль " + sNick + " потоплен";
	Trace("COOP s64: admin: the ship of " + sNick + " is sunk");
}

bool CoopAdm_MastsDown(ref ch)
{
	if (!CheckAttribute(ch, "ship.masts")) { return false; }
	aref arM;
	makearef(arM, ch.ship.masts);
	int nM = GetAttributesNum(arM);
	for (int iM=0; iM<nM; iM++)
	{
		if (stf(GetAttributeValue(GetAttributeN(arM, iM))) >= 1.0) { return true; }
	}
	return false;
}

// the masts of a ship stand again: the players get the ship anew (the host sees them after his next sea: a ship of the game
// cannot be made again while it sails)
void CoopAdm_MastsResend(ref ch)
{
	if (!CoopSea_IsOn()) { return; }
	int iMR = sti(ch.index);
	if (iMR == sti(pchar.index)) { CoopSea_EscRegen(); }
	else
	{
		int jMR = CoopSea_SlotOf(iMR);
		if (jMR > 0) { CoopSea_Drop(jMR); }
	}
	Trace("COOP s64: the masts of " + ch.id + " stand again: the players get the ship anew");
}

// ------------------------------------------------------------------------------------------------
// s64: noclip of the host at sea: the ship (with the squadron, as "sail to" of the game: AI_MESSAGE_SAIL_2_LOCATOR) is put a
// step further every 50 ms while a key is held; W/S/A/D, Q/E turn, CapsLock/Ctrl the step
// ------------------------------------------------------------------------------------------------
#define CH_AI_SAIL_2_LOCATOR		51018
bool bCoopNcSea = false;
int iCoopNcSeaAt = 0;

void CoopAdm_LockShip(bool bLock)
{
	LockControl("Ship_TurnLeft", bLock);
	LockControl("Ship_TurnRight", bLock);
	LockControl("Ship_SailUp", bLock);
	LockControl("Ship_SailDown", bLock);
}

void CoopAdm_NoclipSea()
{
	if (!CoopSea_HostReady()) { InterfaceStates.CoopAdm.msg = "Ноуклип - на суше или в море (не на карте, не на палубе)"; return; }
	CoopAdm_FreecamOff();
	// s66: ship.dll p66 puts the ship of the host where pchar.CoopNcX / CoopNcY / CoopNcZ / CoopNcAy say (no physics: through
	// the islands, no waves); the squadron stays where it is (no "sail to" any more)
	fCoopNcX = stf(pchar.Ship.Pos.x);
	fCoopNcY = 0.0;
	if (CheckAttribute(pchar, "Ship.Pos.y")) { fCoopNcY = stf(pchar.Ship.Pos.y); }
	fCoopNcZ = stf(pchar.Ship.Pos.z);
	fCoopNcAy = 0.0;
	if (CheckAttribute(pchar, "Ship.Ang.y")) { fCoopNcAy = stf(pchar.Ship.Ang.y); }
	if (fCoopNcStep < 0.01) { fCoopNcStep = 0.15; }
	CoopAdm_NcKeys();
	bCoopNcFwd = false;
	bCoopNcBack = false;
	bCoopNcLeft = false;
	bCoopNcRight = false;
	bCoopNcUp = false;
	bCoopNcDown = false;
	bCoopNcTurnL = false;
	bCoopNcTurnR = false;
	bCoopNc = true;
	bCoopNcSea = true;
	iCoopNcSeaAt = 0;
	CoopAdm_LockShip(true);
	CoopAdm_NcSeaPut();
	SetEventHandler("Control Activation", "CoopAdm_NcCtrlOn", 0);
	SetEventHandler("Control Deactivation", "CoopAdm_NcCtrlOff", 0);
	SetEventHandler("frame", "CoopAdm_NcFrame", 0);
	InterfaceStates.CoopAdm.msg = "Ноуклип в море: W/S/A/D, Q/E поворот, Пробел вверх, Shift вниз, CapsLock/Ctrl шаг; корабль идёт сквозь острова, эскадра остаётся";
	Trace("COOP s66: noclip of the host at sea on at " + fCoopNcX + "," + fCoopNcY + "," + fCoopNcZ);
}

void CoopAdm_NcSeaPut()
{
	pchar.CoopNcX = fCoopNcX;
	pchar.CoopNcY = fCoopNcY;
	pchar.CoopNcZ = fCoopNcZ;
	pchar.CoopNcAy = fCoopNcAy;
}

void CoopAdm_NcSeaFrame()
{
	if (!CoopSea_HostReady()) { CoopAdm_NoclipOff(); return; }
	if (sti(InterfaceStates.Launched)) { CoopAdm_NcSeaPut(); CoopSea_NcTick(pchar, fCoopNcY, 0.0); return; }
	float fK = MakeFloat(GetDeltaTime()) * 0.06;		// s67: the steps are per frame of 60 fps (the players see the same height speed)
	if (fK > 6.0) { fK = 6.0; }
	if (bCoopNcTurnL) { fCoopNcAy = fCoopNcAy - 0.03 * fK; }
	if (bCoopNcTurnR) { fCoopNcAy = fCoopNcAy + 0.03 * fK; }
	float fSt = fCoopNcStep * 6.0 * fK;		// s66: a step a frame (0.9 m at the start, 30 m the most, as the net noclip at sea)
	float fSin = sin(fCoopNcAy);
	float fCs = cos(fCoopNcAy);
	if (bCoopNcFwd) { fCoopNcX = fCoopNcX + fSin * fSt; fCoopNcZ = fCoopNcZ + fCs * fSt; }
	if (bCoopNcBack) { fCoopNcX = fCoopNcX - fSin * fSt; fCoopNcZ = fCoopNcZ - fCs * fSt; }
	if (bCoopNcRight) { fCoopNcX = fCoopNcX + fCs * fSt; fCoopNcZ = fCoopNcZ - fSin * fSt; }
	if (bCoopNcLeft) { fCoopNcX = fCoopNcX - fCs * fSt; fCoopNcZ = fCoopNcZ + fSin * fSt; }
	float fVY = 0.0;
	if (bCoopNcUp) { fCoopNcY = fCoopNcY + fSt * 0.5; fVY = fVY + fCoopNcStep * 180.0; }
	if (bCoopNcDown) { fCoopNcY = fCoopNcY - fSt * 0.5; fVY = fVY - fCoopNcStep * 180.0; }
	CoopAdm_NcSeaPut();
	CoopSea_NcTick(pchar, fCoopNcY, fVY);		// s67: the height for the players
}

// ------------------------------------------------------------------------------------------------
// s66: the freecam of the host at sea: the free camera of single player (SeaFreeCamera, FREE_CAMERA patched in s27: the keys
// Nc* and x / y / z / ax / ay at a new gen) becomes the camera of SeaCameras; off: the ship camera again
// ------------------------------------------------------------------------------------------------
bool bCoopFcSea = false;

void CoopAdm_FreecamSea()
{
	if (!CoopSea_HostReady()) { InterfaceStates.CoopAdm.msg = "Фрикам - на суше или в море (не на карте, не на палубе)"; return; }
	if (!IsEntity(&SeaFreeCamera) || !IsEntity(&SeaCameras)) { InterfaceStates.CoopAdm.msg = "Фрикам: нет камеры моря"; return; }
	CoopAdm_NoclipOff();
	float fAy = 0.0;
	if (CheckAttribute(pchar, "Ship.Ang.y")) { fAy = stf(pchar.Ship.Ang.y); }
	float x = stf(pchar.Ship.Pos.x) - sin(fAy) * 40.0;
	float z = stf(pchar.Ship.Pos.z) - cos(fAy) * 40.0;
	CoopAdm_NcKeys();
	iNetFreecamGen++;
	SeaFreeCamera.x = x;
	SeaFreeCamera.y = 20.0;
	SeaFreeCamera.z = z;
	SeaFreeCamera.ax = 0.3;
	SeaFreeCamera.ay = fAy;
	SeaFreeCamera.gen = iNetFreecamGen;
	SeaCameras.Camera = "SeaFreeCamera";
	SendMessage(&SeaCameras, "lia", 55001, &SeaFreeCamera, pchar);		// AI_CAMERAS_SET_CAMERA
	bCoopFc = true;
	bCoopFcSea = true;
	CoopAdm_LockShip(true);
	SetEventHandler("frame", "CoopAdm_FcFrame", 0);
	InterfaceStates.CoopAdm.msg = "Фрикам в море: W/S/A/D, Пробел вверх, Shift вниз, мышь - взгляд";
	Trace("COOP s66: freecam of the host at sea on at " + x + "," + z);
}

void CoopAdm_FcSeaOff()
{
	bCoopFcSea = false;
	CoopAdm_LockShip(false);
	if (IsEntity(&SeaCameras))
	{
		if (SeaCameras.Camera == "SeaFreeCamera")
		{
			SeaCameras.Camera = "SeaShipCamera";
			SeaCameras_UpdateCamera();
		}
	}
	Trace("COOP s66: freecam of the host at sea off");
}

void CoopAdm_FcSeaFrame()
{
	if (!CoopSea_HostReady()) { CoopAdm_FreecamOff(); return; }
	if (SeaCameras.Camera != "SeaFreeCamera") { CoopAdm_FreecamOff(); }
}

// s67: the sails whole: the repair of the game, then the holes that are left go off the sails of the ship
void CoopAdm_SailsFull(ref ch)
{
	ProcessSailRepair(ch, 100.0);
	if (CheckAttribute(ch, "ship.sails"))
	{
		aref arR, arG, arS;
		makearef(arR, ch.ship.sails);
		int nG = GetAttributesNum(arR);
		int g, s, nS;
		for (g=0; g<nG; g++)
		{
			arG = GetAttributeN(arR, g);
			nS = GetAttributesNum(arG);
			for (s=0; s<nS; s++)
			{
				arS = GetAttributeN(arG, s);
				if (!CheckAttribute(arS, "hd")) { continue; }
				if (!CheckAttribute(arS, "hc")) { continue; }
				if (sti(arS.hc) <= 0) { continue; }
				DeleteOneSailHole(sti(ch.index), GetAttributeName(arS), GetAttributeName(arG), sti(arS.hd), sti(arS.hc));
			}
		}
		DeleteAttribute(ch, "ship.sails");
	}
	ch.ship.sp = CalculateShipSP(ch);
}

// ------------------------------------------------------------------------------------------------ s73: the world of an own location
// the NPC of the leader of an own location (his game makes them: net\LandNpc.c NetLand_NpcSendList) to the others there
void CoopSolo_RelayNpc(int wID, int iSub, int iMsg)
{
	if (CoopSolo_Lead(wID) != wID) { return; }
	int iGen = NMGetWord(iMsg);
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_LAND);
	int iCnt, iTotal, i;
	if (iSub == CH_LAND_NPCLIST)
	{
		iTotal = NMGetByte(iMsg);
		iCnt = NMGetByte(iMsg);
		NMAddByte(iSMsg, CH_LAND_NPCLIST_R);
		NMAddWord(iSMsg, iGen);
		NMAddByte(iSMsg, iTotal);
		NMAddByte(iSMsg, iCnt);
		for (i=0; i<iCnt; i++)
		{
			NMAddByte(iSMsg, NMGetByte(iMsg));
			NMAddString(iSMsg, NMGetString(iMsg), 24);
			NMAddString(iSMsg, NMGetString(iMsg), 16);
			NMAddString(iSMsg, NMGetString(iMsg), 8);
			NMAddString(iSMsg, NMGetString(iMsg), 20);
			NMAddFloat(iSMsg, NMGetFloat(iMsg));
			NMAddFloat(iSMsg, NMGetFloat(iMsg));
			NMAddFloat(iSMsg, NMGetFloat(iMsg));
			NMAddFloat(iSMsg, NMGetFloat(iMsg));
			NMAddFloat(iSMsg, NMGetFloat(iMsg));
		}
	}
	else
	{
		iCnt = NMGetByte(iMsg);
		NMAddByte(iSMsg, CH_LAND_NPCSTATE_R);
		NMAddWord(iSMsg, iGen);
		NMAddByte(iSMsg, iCnt);
		for (i=0; i<iCnt; i++)
		{
			NMAddByte(iSMsg, NMGetByte(iMsg));
			NMAddFloat(iSMsg, NMGetFloat(iMsg));
			NMAddFloat(iSMsg, NMGetFloat(iMsg));
			NMAddFloat(iSMsg, NMGetFloat(iMsg));
			NMAddFloat(iSMsg, NMGetFloat(iMsg));
			NMAddByte(iSMsg, NMGetByte(iMsg));
			NMAddByte(iSMsg, NMGetByte(iMsg));
			NMAddByte(iSMsg, NMGetByte(iMsg));
			NMAddString(iSMsg, NMGetString(iMsg), 20);
		}
	}
	CoopSolo_SendPeers(wID, iSMsg, false);
	NMDelete(iSMsg);
}

// a player has hit a copy of an NPC of the leader of his own location: the leader takes it (net\LandNpc.c NetLand_OnNpcDmgR)
void CoopSolo_NpcDmg(int wID, int iGen, int k, int iD, int iKind)
{
	int wL = CoopSolo_Lead(wID);
	if (wL < 0 || wL == wID) { return; }
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_LAND);
	NMAddByte(iSMsg, CH_LAND_NPCDMG_R);
	NMAddClientID(iSMsg, wID);
	NMAddWord(iSMsg, iGen);
	NMAddByte(iSMsg, k);
	NMAddWord(iSMsg, iD);
	NMAddByte(iSMsg, iKind);
	NetServer_SendMessage(wL, iSMsg, true);
	NMDelete(iSMsg);
}

// an NPC of the leader has hit another player there: the blow goes to him as the one of an NPC of the host
void CoopSolo_NpcHitP(int wID, int wVic, int iD, int iDB, int iView, int iKind)
{
	if (CoopSolo_Lead(wID) != wID) { return; }
	if (!CoopSolo_Peer(wID, wVic)) { return; }
	if (CheckAttribute(&NSClients[wVic], "Coop.SoloDead")) { return; }
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_LAND);
	NMAddByte(iSMsg, CH_LAND_NPCHIT_R);
	NMAddWord(iSMsg, iD);
	NMAddWord(iSMsg, iDB);
	NMAddWord(iSMsg, iView);
	NMAddByte(iSMsg, iKind);
	NetServer_SendMessage(wVic, iSMsg, true);
	NMDelete(iSMsg);
}
