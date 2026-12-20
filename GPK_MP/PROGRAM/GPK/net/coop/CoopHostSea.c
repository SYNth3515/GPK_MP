// ================================================================================================
// COOP s50 (stage 5a): the host at sea. Included by net\coop\CoopHost.c after CoopHostLand.c (a LoadSegment segment: no
// #include of the net headers, own CH_* names, no "default:" label).
// The players have no ship yet (stage 5b): they watch the sea of the host. The client builds the net sea of a game of the
// server (client\OnStart.c NetClient_OnStartGame: the weather, the island, the time) from CH_NSC_COOP_SEA, the ship of the host
// is the slot CH_HOST_ID, the other ships of his sea (the NPC, the companions) are the slots of the bots (CH_HOST_ID + 1 ..).
// Their places go as the server of a sea game sends them (NC_SHIP / NSC_SHIP_INFO: client\OnShip.c NetClient_OnShipInfo);
// the clock of those curves is iServerTime (the pong of the server answers with it too), here run by CoopSea_Frame.
// ================================================================================================
#define CH_NC_SHIP				6		// NC_SHIP
#define CH_NSC_SHIP_INFO		10		// NSC_SHIP_INFO
#define CH_NSC_STARTGAME_ENV	1		// NSC_STARTGAME_ENVIRONMENT
#define CH_NSC_COOP_SEA			16		// s50: string island 32, word gen, byte hour, byte minute, byte 1, the environment, the ship of the host
#define CH_NSC_COOP_SEASHIP		17		// s50: word gen, a ship
#define CH_NSC_COOP_SEADROP		18		// s50: word gen, byte slot
#define CH_NSC_COOP_SEAEND		19		// s50: word gen
#define CH_NSC_COOP_MAP			20		// s50p: float x, z, ay, byte hour, minute, day, month, word year
#define CH_NSC_COOP_MAPENC		21		// s50p: byte n, n x (string id, string model, float x, z, ay)
#define CH_SEA_SLOTS			50		// CH_HOST_ID + 0 .. 49 = 31 .. 80 (NET_MAXCLIENTS 82)
#define CH_SEA_INFO_MS			100
#define CH_SEA_SCAN_MS			500
#define CH_SEA_RESEND_MS		3000
#define CH_SEA_FAR				2500.0	// a ship farther from the host is not shown
#define CH_SEA_SUNK_MS			20000	// a sunk ship stays this long (s56: 20 s, it goes down as in single player)
#define CH_SEA_END_MS			9000	// the end is sent again this long

object CoopSeaH;		// On, Gen, T0, Isl
// s50f: no global arrays in a segment: a save keeps them and the load of the save (the main segment only) cannot skip an
// unknown array (the host crashed at the load). The slots are attributes: c<j> = the character of the slot CH_HOST_ID + j
// (-1 = none; j 0 = the host), s<j> = the time it sank
object CoopSeaS;
int iCoopSeaInfoAt = 0;
int iCoopSeaScanAt = 0;
int iCoopSeaReAt = 0;
int iCoopSeaEndReAt = 0;
int iCoopSeaEndUntil = 0;
int iCoopSeaEndGen = 0;
int iCoopSeaLog = 0;

bool CoopSea_IsOn()
{
	if (!CheckAttribute(&CoopSeaH, "On")) { return false; }
	return sti(CoopSeaH.On);
}

int CoopSea_Gen()
{
	if (!CheckAttribute(&CoopSeaH, "Gen")) { return 0; }
	return sti(CoopSeaH.Gen);
}

// a member who has been told the sea of now
bool CoopSea_InGen(int i)
{
	if (!CoopLand_IsMember(i)) { return false; }
	if (!CoopSea_IsOn()) { return false; }
	if (!CheckAttribute(&NSClients[i], "Coop.SeaGen")) { return false; }
	return sti(NSClients[i].Coop.SeaGen) == CoopSea_Gen();
}

// the host sails his ship (no map, no deck, no cabin, the sea is loaded)
bool CoopSea_HostReady()
{
	if (IsEntity(&worldMap)) { return false; }
	if (!bSeaActive || !bSeaLoaded) { return false; }
	if (bAbordageStarted || bCabinStarted || bDeckBoatStarted) { return false; }
	if (!CheckAttribute(pchar, "Ship.Pos.x")) { return false; }
	if (iNumShips <= 0) { return false; }
	return true;
}

// the ship of the net game for the ship of a character, -1 = none (the names of NetShips are the base names of the single player)
int CoopSea_NetType(int iChr)
{
	if (iChr < 0) { return -1; }
	ref ch = &Characters[iChr];
	if (!CheckAttribute(ch, "Ship.Type")) { return -1; }
	int iT = sti(ch.Ship.Type);
	if (iT < 0 || iT == SHIP_NOTUSED) { return -1; }
	if (!CheckAttribute(&RealShips[iT], "BaseName")) { return -1; }
	string sB = RealShips[iT].BaseName;
	if (sB == "Boat") { sB = "Tartane"; }
	if (sB == "Fort") { return -1; }
	for (int k=0; k<iNetShipsNum; k++)
	{
		if (NetShips[k].Name == sB) { return k; }
	}
	return -1;
}

bool CoopSea_Sunk(int iChr)
{
	ref ch = &Characters[iChr];
	if (LAi_IsDead(ch)) { return true; }
	if (!CheckAttribute(ch, "Ship.HP")) { return true; }
	if (stf(ch.Ship.HP) <= 0.0) { return true; }
	return false;
}

bool CoopSea_OnSea(int iChr)
{
	for (int i=0; i<iNumShips; i++)
	{
		if (Ships[i] == iChr) { return true; }
	}
	return false;
}

float CoopSea_Dist(int iChr)
{
	ref ch = &Characters[iChr];
	if (!CheckAttribute(ch, "Ship.Pos.x")) { return 100000.0; }
	float fDX = stf(ch.Ship.Pos.x) - stf(pchar.Ship.Pos.x);
	float fDZ = stf(ch.Ship.Pos.z) - stf(pchar.Ship.Pos.z);
	return sqrt(fDX * fDX + fDZ * fDZ);
}

int CoopSea_SlotOf(int iChr)
{
	for (int j=0; j<CH_SEA_SLOTS; j++)
	{
		if (CoopSea_Chr(j) == iChr) { return j; }
	}
	return -1;
}

// 0 = the host and his companions, 1 = an enemy, 2 = the others
int CoopSea_Rel(int iChr)
{
	if (iChr == sti(pchar.index)) { return 0; }
	if (IsCompanion(&Characters[iChr])) { return 0; }
	if (GetRelation(sti(pchar.index), iChr) == RELATION_ENEMY) { return 1; }
	if (GetRelation(sti(pchar.index), iChr) == RELATION_FRIEND) { return 0; }		// s56: a friend is green, as in single player
	return 2;
}

string CoopSea_Island()
{
	string sI = "";
	if (CheckAttribute(pchar, "location")) { sI = pchar.location; }
	if (sI == "") { return ""; }
	if (FindIsland(sI) < 0) { return ""; }
	return sI;
}

// ------------------------------------------------------------------------------------------------
// every frame (CoopHost_Frame)
// ------------------------------------------------------------------------------------------------
void CoopSea_Frame()
{
	int i;
	int iNow = Net_GetTickCount();
	if (!bSeaActive) { CoopEsc_Flush(); }		// s55
	if (!CoopSea_HostReady())
	{
		if (CoopSea_IsOn()) { CoopSea_End(); }
		CoopSea_EndResend(iNow);
		return;
	}
	if (!CoopSea_IsOn()) { CoopSea_Begin(); }
	// the clock of the ship curves on the clients (and of the pong of the server: NetServer_OnPing)
	iServerTime = 300 + iNow - sti(CoopSeaH.T0);
	if (iNow - iCoopSeaScanAt >= CH_SEA_SCAN_MS || iNow < iCoopSeaScanAt) { iCoopSeaScanAt = iNow; CoopSea_Scan(); CoopSea_BallsTick(iNow); CoopSea_GodTick(); CoopSea_NpcBoard(); }
	// s50i: the music of the host has changed (the battle): the sea goes again now (it has the music)
	string sMusNow = CoopSea_Music();
	string sMusWas = "";
	if (CheckAttribute(&CoopSeaH, "Mus")) { sMusWas = CoopSeaH.Mus; }
	if (sMusNow != sMusWas) { CoopSeaH.Mus = sMusNow; iCoopSeaReAt = iNow - CH_SEA_RESEND_MS; Trace("COOP s50i: the music of the host: " + sMusNow); }
	for (i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopLand_IsMember(i)) { continue; }
		if (CoopSea_InGen(i)) { continue; }
		CoopSea_SendStart(i);
	}
	// the sea again every 3 s (not guaranteed): the client takes a sea it has already as nothing new
	if (iNow - iCoopSeaReAt >= CH_SEA_RESEND_MS || iNow < iCoopSeaReAt)
	{
		iCoopSeaReAt = iNow;
		for (i=0; i<COOP_MAXCLIENTS; i++)
		{
			if (!CoopSea_InGen(i)) { continue; }
			CoopSea_StartMsg(i, false);
			CoopSea_WhrMsg(i);		// s62: the weather and the waves of the host
		}
	}
	if (iNow - iCoopSeaInfoAt >= CH_SEA_INFO_MS || iNow < iCoopSeaInfoAt) { iCoopSeaInfoAt = iNow; CoopSea_SendInfos(); }
	CoopSea_OwnFrame(iNow);		// s50s
	CoopSea_HudFrame(iNow);		// s50y
	CoopSea_MinesFrame(iNow);	// s60
	CoopSea_WhrFrame(iNow);		// s64
}

void CoopSea_Begin()
{
	int j;
	int iGen = CoopSea_Gen() + 1;
	if (iGen > 60000) { iGen = 1; }
	DeleteAttribute(&CoopSeaH, "");
	CoopSeaH.Gen = iGen;
	CoopSeaH.On = 1;
	CoopSeaH.T0 = Net_GetTickCount();
	CoopSeaH.Isl = CoopSea_Island();
	for (j=0; j<CH_SEA_SLOTS; j++) { CoopSea_SetChr(j, -1); CoopSea_SetSunk(j, 0); }
	CoopSea_SetChr(0, sti(pchar.index));
	iCoopSeaEndUntil = 0;
	iCoopSeaScanAt = 0;
	iCoopSeaReAt = Net_GetTickCount();
	iServerTime = 300;
	CoopSea_BallsOn();		// s50i
	CoopEsc_On(true);		// s55
	CoopSea_Scan();
	CoopSea_MinesBegin();		// s60
	CoopSea_HoldBegin();		// s61
	Trace("COOP s50: sea begins, gen " + iGen + ", island <" + CoopSeaH.Isl + ">, ship " + CoopSea_NetType(sti(pchar.index)));
}

void CoopSea_End()
{
	int i;
	CoopSeaH.On = 0;
	CoopSea_HoldEnd();		// s61
	CoopSea_BallsOff();		// s50i
	CoopEsc_On(false);		// s55
	iCoopSeaEndGen = CoopSea_Gen();
	iCoopSeaEndUntil = Net_GetTickCount() + CH_SEA_END_MS;
	iCoopSeaEndReAt = Net_GetTickCount();
	for (i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopLand_IsMember(i)) { continue; }
		if (!CheckAttribute(&NSClients[i], "Coop.SeaGen")) { continue; }
		DeleteAttribute(&NSClients[i], "Coop.SeaGen");
		CoopSea_EndMsg(i, true);
	}
	Trace("COOP s50: sea end, gen " + iCoopSeaEndGen);
}

// the end again for 9 s (not guaranteed): a lost one kept the client at a sea that is no more
void CoopSea_EndResend(int iNow)
{
	if (iCoopSeaEndUntil == 0) { return; }
	if (iNow > iCoopSeaEndUntil) { iCoopSeaEndUntil = 0; return; }
	if (iNow - iCoopSeaEndReAt < CH_SEA_RESEND_MS && iNow >= iCoopSeaEndReAt) { return; }
	iCoopSeaEndReAt = iNow;
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopLand_IsMember(i)) { continue; }
		CoopSea_EndMsg(i, false);
	}
}

void CoopSea_EndMsg(int wID, bool bGar)
{
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_COOP);
	NMAddByte(iSMsg, CH_NSC_COOP_SEAEND);
	NMAddWord(iSMsg, iCoopSeaEndGen);
	NetServer_SendMessage(wID, iSMsg, bGar);
	NMDelete(iSMsg);
}

// a player leaves: the sea is told him anew when he comes back
void CoopSea_Leave(int wID)
{
	if (wID >= 0 && wID < COOP_MAXCLIENTS) { DeleteAttribute(&NSClients[wID], "Coop.SeaGen"); }
}

// ------------------------------------------------------------------------------------------------
// the ships of the sea of the host
// ------------------------------------------------------------------------------------------------
void CoopSea_Scan()
{
	int i, j, iChr;
	int iNow = Net_GetTickCount();
	// s56: the ship of the host goes down: the players see it sink (it was a ship with no sails standing there)
	iChr = CoopSea_Chr(0);
	if (iChr >= 0)
	{
		if (CoopSea_Sunk(iChr))
		{
			if (CoopSea_SunkAt(0) == 0) { CoopSea_SetSunk(0, iNow); CoopSea_DeadMsg(0); }
		}
	}
	// the ships that have gone: off the sea, sunk some time ago, far away
	for (j=1; j<CH_SEA_SLOTS; j++)
	{
		iChr = CoopSea_Chr(j);
		if (iChr < 0) { continue; }
		bool bKeep = CoopSea_OnSea(iChr);
		if (bKeep)
		{
			if (CoopSea_Sunk(iChr))
			{
				if (CoopSea_SunkAt(j) == 0) { CoopSea_SetSunk(j, iNow); CoopSea_DeadMsg(j); }		// s56
				if (iNow - CoopSea_SunkAt(j) > CH_SEA_SUNK_MS) { bKeep = false; }
			}
		}
		if (bKeep) { if (CoopSea_Dist(iChr) > CH_SEA_FAR * 1.2) { bKeep = false; } }
		if (!bKeep) { CoopSea_Drop(j); }
	}
	// the new ones
	int iHostChr = sti(pchar.index);
	for (i=0; i<iNumShips; i++)
	{
		iChr = Ships[i];
		if (iChr < 0 || iChr == iHostChr) { continue; }
		if (CoopSea_SlotOf(iChr) >= 0) { continue; }
		// s66: a ship sunk already is not sent (after the boarding / a load it floated for the players a minute or two)
		if (CoopSea_Sunk(iChr)) { continue; }
		if (CoopSea_Dist(iChr) > CH_SEA_FAR) { continue; }
		if (CoopSea_NetType(iChr) < 0) { continue; }
		int jFree = -1;
		for (j=1; j<CH_SEA_SLOTS; j++)
		{
			if (CoopSea_Chr(j) < 0) { jFree = j; break; }
		}
		if (jFree < 0) { break; }
		CoopSea_SetChr(jFree, iChr);
		CoopSea_SetSunk(jFree, 0);
		CoopSea_ShipToAll(jFree);
		if (iCoopSeaLog < 80)
		{
			iCoopSeaLog++;
			Trace("COOP s50: sea ship " + Characters[iChr].id + " (" + RealShips[sti(Characters[iChr].Ship.Type)].BaseName + ") is slot " + (CH_HOST_ID + jFree) + ", rel " + CoopSea_Rel(iChr));
		}
	}
	CoopSea_RelScan();		// s61
}

void CoopSea_Drop(int j)
{
	int iChr = CoopSea_Chr(j);
	CoopSea_SetChr(j, -1);
	CoopSea_SetSunk(j, 0);
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_COOP);
	NMAddByte(iSMsg, CH_NSC_COOP_SEADROP);
	NMAddWord(iSMsg, CoopSea_Gen());
	NMAddByte(iSMsg, CH_HOST_ID + j);
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopSea_InGen(i)) { continue; }
		NetServer_SendMessage(i, iSMsg, true);
	}
	NMDelete(iSMsg);
	if (iCoopSeaLog < 80) { iCoopSeaLog++; Trace("COOP s50: sea slot " + (CH_HOST_ID + j) + " goes (character " + iChr + ")"); }
}

// the ship of the slot CH_HOST_ID + j (client\OnClient.c NetClient_Load has the same fields, net\coop\CoopClient.c reads them)
void CoopSea_AddShip(int iSMsg, int j)
{
	int iChr = CoopSea_Chr(j);
	ref ch = &Characters[iChr];
	int iT = sti(ch.Ship.Type);
	string sNick = "";
	if (j == 0) { sNick = GetFullName(pchar); }
	else { if (CheckAttribute(ch, "Ship.Name")) { sNick = ch.Ship.Name; } }
	float fMaxHP = 1000.0;
	if (CheckAttribute(&RealShips[iT], "HP")) { fMaxHP = stf(RealShips[iT].HP); }
	int iHull = 1;
	if (CheckAttribute(&RealShips[iT], "ship.upgrades.hull")) { iHull = sti(RealShips[iT].ship.upgrades.hull); }
	if (iHull < 1 || iHull > 3) { iHull = 1; }
	// s50f: the material and the colour of the sails go in the same byte: hull + 4 * (sails - 1) + 16 * (colour + 1)
	int iSails = 1;
	if (CheckAttribute(&RealShips[iT], "ship.upgrades.sails")) { iSails = sti(RealShips[iT].ship.upgrades.sails); }
	if (iSails < 1 || iSails > 3) { iSails = 1; }
	int iSCol = -1;
	if (CheckAttribute(&RealShips[iT], "SailsColorIdx")) { iSCol = sti(RealShips[iT].SailsColorIdx); }
	if (iSCol < 0 || iSCol > 8) { iSCol = -1; }
	iHull = iHull + 4 * (iSails - 1) + 16 * (iSCol + 1);
	int iCrew = 0;
	if (CheckAttribute(ch, "Ship.Crew.Quantity")) { iCrew = sti(ch.Ship.Crew.Quantity); }
	if (iCrew < 0) { iCrew = 0; }
	if (iCrew > 65000) { iCrew = 65000; }
	NMAddByte(iSMsg, CH_HOST_ID + j);
	NMAddString(iSMsg, sNick, 24);
	NMAddWord(iSMsg, CoopSea_NetType(iChr));
	NMAddFloat(iSMsg, fMaxHP);
	NMAddByte(iSMsg, iHull);
	NMAddWord(iSMsg, iCrew);
	NMAddFloat(iSMsg, stf(ch.Ship.Pos.x));
	NMAddFloat(iSMsg, stf(ch.Ship.Pos.z));
	NMAddFloat(iSMsg, stf(ch.Ship.Ang.y));
	NMAddByte(iSMsg, CoopSea_Rel(iChr));
	// s50h: the speed of the sails of single player (battle_interface\BattleInterface.c GetRSRollSpeed: the skill, the crew, the
	// morale): net.dll of the client asks it (evntGetSRollSpeed) and rolled them at x1 (faster than here)
	float fRoll = GetRSRollSpeed(ch);
	if (fRoll <= 0.0) { fRoll = 1.0; }
	int iRoll = makeint(fRoll * 50.0 + 0.5);
	if (iRoll < 1) { iRoll = 1; }
	if (iRoll > 255) { iRoll = 255; }
	NMAddByte(iSMsg, iRoll);
	// s50x: the sails now (hundredths): the client makes the ship with them (they unfurled from 0 there)
	float fSailNow = 1.0;
	if (CheckAttribute(ch, "Ship.SailState")) { fSailNow = stf(ch.Ship.SailState); }
	if (IsEntity(ch)) { fSailNow = Ship_GetSailState(ch); }
	if (CheckAttribute(ch, "CoopSail")) { fSailNow = stf(ch.CoopSail); }		// s62: the ship of a player (after the cabin the message gave 1.0)
	int iSailNow = makeint(fSailNow * 100.0 + 0.5);
	if (iSailNow < 0) { iSailNow = 0; }
	if (iSailNow > 100) { iSailNow = 100; }
	NMAddByte(iSMsg, iSailNow);
}

void CoopSea_ShipMsg(int wID, int j, bool bGar)
{
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_COOP);
	NMAddByte(iSMsg, CH_NSC_COOP_SEASHIP);
	NMAddWord(iSMsg, CoopSea_Gen());
	CoopSea_AddShip(iSMsg, j);
	NetServer_SendMessage(wID, iSMsg, bGar);
	NMDelete(iSMsg);
}

void CoopSea_ShipToAll(int j)
{
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopSea_InGen(i)) { continue; }
		CoopSea_ShipMsg(i, j, true);
	}
}

// the sea: the island, the clock, the environment as NSC_STARTGAME_ENVIRONMENT lays it (the weather, the wind, the balls,
// no fort, the time; client\OnStart.c NetClient_OnStartGame reads it), the ship of the host
void CoopSea_StartMsg(int wID, bool bGar)
{
	int iHour = 12;
	int iMin = 0;
	if (CheckAttribute(&worldMap, "date.hour")) { iHour = sti(worldMap.date.hour); }
	if (CheckAttribute(&worldMap, "date.min")) { iMin = sti(worldMap.date.min); }
	string sWhr = "";
	if (iCurWeatherNum >= 0) { if (CheckAttribute(&Weathers[iCurWeatherNum], "id")) { sWhr = Weathers[iCurWeatherNum].id; } }
	float fWA = 0.0;
	float fWS = 5.0;
	if (CheckAttribute(&Weather, "Wind.Angle")) { fWA = stf(Weather.Wind.Angle); }
	if (CheckAttribute(&Weather, "Wind.Speed")) { fWS = stf(Weather.Wind.Speed); }
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_COOP);
	NMAddByte(iSMsg, CH_NSC_COOP_SEA);
	NMAddString(iSMsg, CoopSeaH.Isl, 32);
	NMAddWord(iSMsg, CoopSea_Gen());
	NMAddByte(iSMsg, iHour);
	NMAddByte(iSMsg, iMin);
	NMAddFloat(iSMsg, CoopSea_MaxH());		// s50h
	NMAddString(iSMsg, CoopSea_Music(), 32);		// s50i
	NMAddByte(iSMsg, CH_NSC_STARTGAME_ENV);
	NMAddString(iSMsg, sWhr, 64);
	NMAddFloat(iSMsg, fWA);
	NMAddFloat(iSMsg, fWS);
	NMAddFloat(iSMsg, 1.0);
	NMAddByte(iSMsg, 0);
	NMAddDword(iSMsg, iServerTime);
	NMAddDword(iSMsg, 0);
	CoopSea_AddShip(iSMsg, 0);
	NetServer_SendMessage(wID, iSMsg, bGar);
	NMDelete(iSMsg);
}

void CoopSea_SendStart(int wID)
{
	NSClients[wID].Coop.SeaGen = CoopSea_Gen();
	NSClients[wID].Coop.MineAt = Net_GetTickCount() + 2500;		// s60: the mines of the sea when his sea is made
	CoopSea_StartMsg(wID, true);
	CoopSea_WhrMsg(wID);		// s64: the weather and the waves at once and 3 times more (after the boarding the sea was wild)
	NSClients[wID].Coop.WhrN = 3;
	NSClients[wID].Coop.WhrAt = Net_GetTickCount() + 700;
	int iN = 0;
	for (int j=1; j<CH_SEA_SLOTS; j++)
	{
		if (CoopSea_Chr(j) < 0) { continue; }
		CoopSea_ShipMsg(wID, j, true);
		iN++;
	}
	Trace("COOP s50: " + NSClients[wID].NickName + " watches the sea of the host (" + iN + " ships more)");
}

// the places of the ships (client\OnShip.c NetClient_OnShipInfo reads the same fields)
void CoopSea_SendInfos()
{
	int i, j;
	bool bAny = false;
	for (i=0; i<COOP_MAXCLIENTS; i++) { if (CoopSea_InGen(i)) { bAny = true; break; } }
	if (!bAny) { return; }
	for (j=0; j<CH_SEA_SLOTS; j++)
	{
		if (CoopSea_Chr(j) < 0) { continue; }
		ref ch = &Characters[CoopSea_Chr(j)];
		if (!CheckAttribute(ch, "Ship.Pos.x")) { continue; }
		int iSMsg = CoopSea_InfoMsg(j);
		for (i=0; i<COOP_MAXCLIENTS; i++)
		{
			if (!CoopSea_InGen(i)) { continue; }
			NetServer_SendMessage(i, iSMsg, false);
		}
		NMDelete(iSMsg);
	}
}

int CoopSea_InfoMsg(int j)
{
	int iChr = CoopSea_Chr(j);
	ref ch = &Characters[iChr];
	float fSail = 1.0;
	if (CheckAttribute(ch, "Ship.SailState")) { fSail = stf(ch.Ship.SailState); }
	if (IsEntity(ch)) { fSail = Ship_GetSailState(ch); }		// s50c: single player keeps the state in the ship, not in an attribute
	if (CheckAttribute(ch, "CoopSail")) { fSail = stf(ch.CoopSail); }		// s62: the ship of a player (p65 sets the sails by CoopSail)
	if (fSail < 0.0) { fSail = 0.0; }
	if (fSail > 1.0) { fSail = 1.0; }
	int iHP = 0;
	if (CheckAttribute(ch, "Ship.HP")) { iHP = makeint(stf(ch.Ship.HP)); }
	if (iHP < 0) { iHP = 0; }
	if (iHP > 65000) { iHP = 65000; }
	int iCrew = 0;
	if (CheckAttribute(ch, "Ship.Crew.Quantity")) { iCrew = sti(ch.Ship.Crew.Quantity); }
	if (iCrew < 0) { iCrew = 0; }
	if (iCrew > 65000) { iCrew = 65000; }
	int iSP = 100;
	if (CheckAttribute(ch, "Ship.SP")) { iSP = makeint(stf(ch.Ship.SP)); }
	if (iSP < 0) { iSP = 0; }
	if (iSP > 100) { iSP = 100; }
	float fAy = 0.0;
	if (CheckAttribute(ch, "Ship.Ang.y")) { fAy = stf(ch.Ship.Ang.y); }
	float fSX = 0.0;
	float fSY = 0.0;
	float fSZ = 0.0;
	if (CheckAttribute(ch, "Ship.Speed.x")) { fSX = stf(ch.Ship.Speed.x); }
	if (CheckAttribute(ch, "Ship.Speed.y")) { fSY = stf(ch.Ship.Speed.y); }
	if (CheckAttribute(ch, "Ship.Speed.z")) { fSZ = stf(ch.Ship.Speed.z); }
	int iState = 0;
	if (CoopSea_Sunk(iChr)) { iState = 2; }
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_SHIP);
	NMAddByte(iSMsg, CH_NSC_SHIP_INFO);
	NMAddClientID(iSMsg, CH_HOST_ID + j);
	NMAddDword(iSMsg, iServerTime);
	NMAddByte(iSMsg, makeint(200.0 * fSail));		// s50f: in hundredths x2 (client\OnShip.c reads it so in the coop sea)
	NMAddFloat(iSMsg, stf(ch.Ship.Pos.x));
	NMAddFloat(iSMsg, fAy);
	NMAddFloat(iSMsg, stf(ch.Ship.Pos.z));
	NMAddFloat(iSMsg, fSX);
	NMAddFloat(iSMsg, fSY);
	NMAddFloat(iSMsg, fSZ);
	NMAddWord(iSMsg, iHP);
	NMAddWord(iSMsg, iCrew);
	NMAddWord(iSMsg, 0);		// the balls
	NMAddWord(iSMsg, 0);		// the hits, the misses, the damage
	NMAddWord(iSMsg, 0);
	NMAddFloat(iSMsg, 0.0);
	NMAddByte(iSMsg, 0);		// the repair
	NMAddWord(iSMsg, 0);
	NMAddWord(iSMsg, 0);
	NMAddByte(iSMsg, iSP);
	NMAddWord(iSMsg, 0);		// the score
	NMAddWord(iSMsg, 0);
	NMAddByte(iSMsg, iState);
	NMAddWord(iSMsg, 0);		// the cannons
	return iSMsg;
}
// s50f: the slots of the coop sea (CoopSeaS)
int CoopSea_Chr(int j)
{
	string sA = "c" + j;
	if (!CheckAttribute(&CoopSeaS, sA)) { return -1; }
	return sti(CoopSeaS.(sA));
}

void CoopSea_SetChr(int j, int iChr)
{
	string sA = "c" + j;
	CoopSeaS.(sA) = iChr;
}

int CoopSea_SunkAt(int j)
{
	string sA = "s" + j;
	if (!CheckAttribute(&CoopSeaS, sA)) { return 0; }
	return sti(CoopSeaS.(sA));
}

void CoopSea_SetSunk(int j, int iAt)
{
	string sA = "s" + j;
	CoopSeaS.(sA) = iAt;
}
// s50h: the height of the waves of the sea here (weather\WhrSea.c: by the island near, the storm), the client has the same
float CoopSea_MaxH()
{
	float fH = 200.0;
	if (CheckAttribute(&Sea, "MaxSeaHeight")) { fH = stf(Sea.MaxSeaHeight); }
	if (fH < 0.1) { fH = 0.1; }
	return fH;
}
// ================================================================================================
// s50i: the music of the host (sound.c of single player keeps its name in musicName) and his cannons
// ================================================================================================
string CoopSea_Music()
{
	string sM = musicName;
	if (findSubStr(sM, "music_", 0) != 0) { return ""; }
	if (strlen(sM) > 30) { return ""; }
	return sM;
}

#define CH_NC_BALL				4		// NC_BALL
#define CH_NSC_BALL_ADD			0
#define CH_NSC_BALL_DEL			1
#define CH_NSC_BALL_WATER		2
#define CH_NSC_BALL_HULL		4
#define CH_SEA_BALLS			96		// the balls in flight that the players know
#define CH_SEA_BALL_MS			15000	// a ball that has hit nothing goes this long after the shot

// the balls in flight: b<k>.id (the number of the ball on the clients), .chr (the shooter), .t (NetGoods: 0 balls, 1 grapes,
// 2 knippels, 3 bombs), .at (the time of the shot); no b<k> = a free place
object CoopSeaBl;
int iCoopBallId = 0;
int iCoopBallK = 0;

void CoopSea_BallsOn()
{
	DeleteAttribute(&CoopSeaBl, "");
	SetEventHandler("CannFire", "CoopSea_OnFire", 0);
	SetEventHandler("Ball_WaterHit", "CoopSea_OnSplash", 0);
	SetEventHandler("Shp_HullHit", "CoopSea_OnHull", 0);
	SetEventHandler("Ball_IslandHit", "CoopSea_OnBallGone", 0);
	SetEventHandler("Ball_FortHit", "CoopSea_OnFortHit", 0);		// s62: the players see the hit
	SetEventHandler("Shp_BortReloaded", "CoopSea_OnBort", 0);		// s50v
}

void CoopSea_BallsOff()
{
	DelEventHandler("CannFire", "CoopSea_OnFire");
	DelEventHandler("Ball_WaterHit", "CoopSea_OnSplash");
	DelEventHandler("Shp_HullHit", "CoopSea_OnHull");
	DelEventHandler("Ball_IslandHit", "CoopSea_OnBallGone");
	DelEventHandler("Ball_FortHit", "CoopSea_OnFortHit");
	DelEventHandler("Shp_BortReloaded", "CoopSea_OnBort");		// s50v
	DeleteAttribute(&CoopSeaBl, "");
}

void CoopSea_BallSend(int iSMsg)
{
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopSea_InGen(i)) { continue; }
		NetServer_SendMessage(i, iSMsg, false);
	}
}

float CoopSea_BAbs(float f)
{
	if (f < 0.0) { return 0.0 - f; }
	return f;
}

void CoopSea_BallDel(int k)
{
	string sK = "b" + k;
	if (!CheckAttribute(&CoopSeaBl, sK)) { return; }
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_BALL);
	NMAddByte(iSMsg, CH_NSC_BALL_DEL);
	NMAddWord(iSMsg, sti(CoopSeaBl.(sK).id));
	CoopSea_BallSend(iSMsg);
	NMDelete(iSMsg);
	DeleteAttribute(&CoopSeaBl, sK);
}

// the oldest ball in flight of the shooter (single player tells the shooter of a splash, not the ball), -1 none
int CoopSea_BallOf(int iChr)
{
	int kBest = -1;
	int iBestAt = 0;
	for (int k=0; k<CH_SEA_BALLS; k++)
	{
		string sK = "b" + k;
		if (!CheckAttribute(&CoopSeaBl, sK)) { continue; }
		if (sti(CoopSeaBl.(sK).chr) != iChr) { continue; }
		int iAt = sti(CoopSeaBl.(sK).at);
		if (kBest < 0 || iAt - iBestAt < 0) { kBest = k; iBestAt = iAt; }
	}
	return kBest;
}

// a shot of single player (sea_ai\AICannon.c Cannon_FireCannon): the players see the ball fly
void CoopSea_OnFire()
{
	aref aC = GetEventData();
	float fX = GetEventData();
	float fY = GetEventData();
	float fZ = GetEventData();
	float fV = GetEventData();
	float fDir = GetEventData();
	float fAng = GetEventData();
	if (!CoopSea_IsOn()) { return; }
	if (!CheckAttribute(aC, "index")) { return; }
	int iChr = sti(aC.index);
	if (CoopSea_SlotOf(iChr) < 0 && CoopSea_Dist(iChr) > CH_SEA_FAR) { return; }
	// the spread of single player (sea_ai\AIBalls.c Ball_AddBall) is in AIBalls when its handler has run first
	bool bSP = false;
	if (CheckAttribute(&AIBalls, "x") && CheckAttribute(&AIBalls, "y") && CheckAttribute(&AIBalls, "z") && CheckAttribute(&AIBalls, "Dir"))
	{
		float fDX = CoopSea_BAbs(stf(AIBalls.x) - fX) + CoopSea_BAbs(stf(AIBalls.y) - fY) + CoopSea_BAbs(stf(AIBalls.z) - fZ);
		if (fDX < 0.03) { bSP = true; }
	}
	if (bSP)
	{
		fDir = stf(AIBalls.Dir);
		fV = stf(AIBalls.SpdV0);
		fAng = stf(AIBalls.Ang);
	}
	else
	{
		fDir = fDir + Degree2Radian(15.0) * 0.6 * (frnd() - 0.5);
		fAng = fAng + Degree2Radian(5.0) * 0.6 * (frnd() - 0.5);
	}
	int iT = 0;
	if (CheckAttribute(aC, "Ship.Cannons.Charge.Type"))
	{
		string sG = Goods[sti(aC.Ship.Cannons.Charge.Type)].Name;
		if (sG == "Grapes") { iT = 1; }
		if (sG == "Knippels") { iT = 2; }
		if (sG == "Bombs") { iT = 3; }
	}
	int k = iCoopBallK;
	iCoopBallK++;
	if (iCoopBallK >= CH_SEA_BALLS) { iCoopBallK = 0; }
	CoopSea_BallDel(k);		// the place of a ball that has flown too long
	int iId = iCoopBallId;
	iCoopBallId++;
	if (iCoopBallId > 60000) { iCoopBallId = 0; }
	string sK = "b" + k;
	CoopSeaBl.(sK).id = iId;
	CoopSeaBl.(sK).chr = iChr;
	CoopSeaBl.(sK).t = iT;
	CoopSeaBl.(sK).at = Net_GetTickCount();
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_BALL);
	NMAddByte(iSMsg, CH_NSC_BALL_ADD);
	NMAddWord(iSMsg, iId);
	NMAddDword(iSMsg, iServerTime);
	NMAddByte(iSMsg, iT);
	NMAddFloat(iSMsg, fX);
	NMAddFloat(iSMsg, fY);
	NMAddFloat(iSMsg, fZ);
	NMAddFloat(iSMsg, fV);
	NMAddFloat(iSMsg, fDir);
	NMAddFloat(iSMsg, fAng);
	NMAddByte(iSMsg, CoopSea_NetCannon(aC));		// s50o: the cannon of the net game with the same shot sound (client\OnBall.c)
	CoopSea_BallSend(iSMsg);
	NMDelete(iSMsg);
	if (iCoopSeaLog < 60) { iCoopSeaLog++; Trace("COOP s50i: the ball " + iId + " of " + aC.id + " (type " + iT + ", the spread of the game " + bSP + ")"); }
}

void CoopSea_OnSplash()
{
	int iChr = GetEventData();
	float x = GetEventData();
	float y = GetEventData();
	float z = GetEventData();
	if (!CoopSea_IsOn()) { return; }
	int k = CoopSea_BallOf(iChr);
	if (k < 0) { return; }
	string sK = "b" + k;
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_BALL);
	NMAddByte(iSMsg, CH_NSC_BALL_WATER);
	NMAddWord(iSMsg, sti(CoopSeaBl.(sK).id));
	NMAddFloat(iSMsg, x);
	NMAddFloat(iSMsg, y);
	NMAddFloat(iSMsg, z);
	CoopSea_BallSend(iSMsg);
	NMDelete(iSMsg);
	DeleteAttribute(&CoopSeaBl, sK);
}

void CoopSea_OnHull()
{
	aref rShipObj = GetEventData();
	int iBallChr = GetEventData();
	int iOurChr = GetEventData();
	float x = GetEventData();
	float y = GetEventData();
	float z = GetEventData();
	if (!CoopSea_IsOn()) { return; }
	int k = CoopSea_BallOf(iBallChr);
	if (k < 0) { return; }
	int jO = CoopSea_SlotOf(iOurChr);
	if (jO < 0) { CoopSea_BallDel(k); return; }
	int jB = CoopSea_SlotOf(iBallChr);
	int wB = 254;		// DST_INVALID
	if (jB >= 0) { wB = CH_HOST_ID + jB; }
	string sK = "b" + k;
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_BALL);
	NMAddByte(iSMsg, CH_NSC_BALL_HULL);
	NMAddWord(iSMsg, sti(CoopSeaBl.(sK).id));
	NMAddClientID(iSMsg, CH_HOST_ID + jO);
	NMAddClientID(iSMsg, wB);
	NMAddByte(iSMsg, sti(CoopSeaBl.(sK).t));
	NMAddFloat(iSMsg, x);
	NMAddFloat(iSMsg, y);
	NMAddFloat(iSMsg, z);
	NMAddByte(iSMsg, 0);		// no heavy explosion
	NMAddByte(iSMsg, 0);		// no fire
	CoopSea_BallSend(iSMsg);
	NMDelete(iSMsg);
	DeleteAttribute(&CoopSeaBl, sK);
}

void CoopSea_OnBallGone()
{
	int iChr = GetEventData();
	if (!CoopSea_IsOn()) { return; }
	int k = CoopSea_BallOf(iChr);
	if (k >= 0) { CoopSea_BallDel(k); }
}

// a ball that has hit nothing (it flew over the sea out of sight) goes on the clients
void CoopSea_BallsTick(int iNow)
{
	for (int k=0; k<CH_SEA_BALLS; k++)
	{
		string sK = "b" + k;
		if (!CheckAttribute(&CoopSeaBl, sK)) { continue; }
		int iAgo = iNow - sti(CoopSeaBl.(sK).at);
		if (iAgo > CH_SEA_BALL_MS || iAgo < 0) { CoopSea_BallDel(k); }
	}
}

// s50o: the net cannon (common\Cannons.c) whose shot sound is the one of the single player cannon of the shooter, 255 none
int CoopSea_NetCannon(aref aC)
{
	if (!CheckAttribute(aC, "Ship.Cannons.Type")) { return 255; }
	int iT = sti(aC.Ship.Cannons.Type);
	if (iT < 0 || iT >= 12) { return 255; }
	if (!CheckAttribute(&Cannon[iT], "Sound")) { return 255; }
	string sSnd = Cannon[iT].Sound;
	int iCal = 0;
	if (CheckAttribute(&Cannon[iT], "caliber")) { iCal = sti(Cannon[iT].caliber); }
	int iN = Net_GetCannonsNum();
	int iByCal = 255;
	for (int i=0; i<iN; i++)
	{
		ref rN = Net_GetCannonByIndex(i);
		if (!CheckAttribute(rN, "Sound")) { continue; }
		if (rN.Sound == sSnd) { return i; }
		if (iByCal == 255)
		{
			if (sti(rN.caliber) == iCal) { iByCal = i; }
		}
	}
	return iByCal;
}

// ------------------------------------------------------------------------------------------------
// s50p: the host on the world map: the players watch it (net\coop\CoopClient.c NetClient_CoopMap*). His ship 5 times a
// second, the ship encounters twice a second (the map tells them by worldMap.encounter.cur, as worldmap_globals.c does)
// ------------------------------------------------------------------------------------------------
int iCoopMapAt = 0;
int iCoopMapEncAt = 0;
int iCoopMapLog = 0;

void CoopMap_Send(int iSMsg)
{
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopLand_IsMember(i)) { continue; }
		NetServer_SendMessage(i, iSMsg, false);
	}
}

void CoopMap_Frame()
{
	if (!IsEntity(&worldMap)) { return; }
	int iNow = Net_GetTickCount();
	if (iNow - iCoopMapAt < 50 && iNow >= iCoopMapAt) { return; }		// s50x: 50 ms (was 200)
	iCoopMapAt = iNow;
	worldMap.playerShipUpdate = "";		// the map writes playerShipX / Z / AY now
	float fX = 0.0;
	float fZ = 0.0;
	float fAy = 0.0;
	if (CheckAttribute(&worldMap, "playerShipX")) { fX = stf(worldMap.playerShipX); }
	if (CheckAttribute(&worldMap, "playerShipZ")) { fZ = stf(worldMap.playerShipZ); }
	if (CheckAttribute(&worldMap, "playerShipAY")) { fAy = stf(worldMap.playerShipAY); }
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_COOP);
	NMAddByte(iSMsg, CH_NSC_COOP_MAP);
	NMAddFloat(iSMsg, fX);
	NMAddFloat(iSMsg, fZ);
	NMAddFloat(iSMsg, fAy);
	NMAddByte(iSMsg, CoopMap_Date("hour", 12));
	NMAddByte(iSMsg, CoopMap_Date("min", 0));
	NMAddByte(iSMsg, CoopMap_Date("day", 1));
	NMAddByte(iSMsg, CoopMap_Date("month", 1));
	NMAddWord(iSMsg, CoopMap_Date("year", 1665));
	CoopMap_Send(iSMsg);
	NMDelete(iSMsg);
	if (iCoopMapLog < 3) { iCoopMapLog++; Trace("COOP s50p: the host on the map at " + fX + ", " + fZ + " (" + fAy + ")"); }
	if (iNow - iCoopMapEncAt >= 250 || iNow < iCoopMapEncAt) { iCoopMapEncAt = iNow; CoopMap_SendEnc(); }
}

int CoopMap_Date(string sF, int iDef)
{
	string sA = "date." + sF;
	if (!CheckAttribute(&worldMap, sA)) { return iDef; }
	return sti(worldMap.(sA));
}

void CoopMap_SendEnc()
{
	int i, k;
	int iNum = 0;
	if (CheckAttribute(&worldMap, "encounter.num")) { iNum = sti(worldMap.encounter.num); }
	// s66: the nearest 16 to the host (the first 16 of the list were sent: the merchants near the host were not always in it)
	float fHX = 0.0;
	float fHZ = 0.0;
	if (CheckAttribute(&worldMap, "playerShipX")) { fHX = stf(worldMap.playerShipX); }
	if (CheckAttribute(&worldMap, "playerShipZ")) { fHZ = stf(worldMap.playerShipZ); }
	object oA;
	int iAll = 0;
	string sK, sA;
	float fDX, fDZ;
	for (i=0; i<iNum; i++)
	{
		worldMap.encounter.cur = i;
		if (sti(worldMap.encounter.cur) != i) { continue; }
		if (!CheckAttribute(&worldMap, "encounter.id")) { continue; }
		string sId = worldMap.encounter.id;
		if (sId == "") { continue; }
		string sM = "ship";
		string sP = "encounters." + sId + ".encdata.worldMapShip";
		if (CheckAttribute(&worldMap, sP)) { sM = worldMap.(sP); }
		sA = "a" + iAll;
		oA.(sA).id = sId;
		oA.(sA).m = sM;
		oA.(sA).x = stf(worldMap.encounter.x);
		oA.(sA).z = stf(worldMap.encounter.z);
		oA.(sA).ay = stf(worldMap.encounter.ay);
		fDX = stf(worldMap.encounter.x) - fHX;
		fDZ = stf(worldMap.encounter.z) - fHZ;
		oA.(sA).d = fDX * fDX + fDZ * fDZ;
		iAll++;
	}
	int iCnt = iAll;
	if (iCnt > 16) { iCnt = 16; }
	object oE;
	int iBest;
	float fBest;
	for (k=0; k<iCnt; k++)
	{
		iBest = -1;
		fBest = 0.0;
		for (i=0; i<iAll; i++)
		{
			sA = "a" + i;
			if (CheckAttribute(&oA, sA + ".used")) { continue; }
			if (iBest < 0 || stf(oA.(sA).d) < fBest) { iBest = i; fBest = stf(oA.(sA).d); }
		}
		if (iBest < 0) { iCnt = k; break; }
		sA = "a" + iBest;
		oA.(sA).used = 1;
		sK = "e" + k;
		oE.(sK).id = oA.(sA).id;
		oE.(sK).m = oA.(sA).m;
		oE.(sK).x = oA.(sA).x;
		oE.(sK).z = oA.(sA).z;
		oE.(sK).ay = oA.(sA).ay;
	}
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_COOP);
	NMAddByte(iSMsg, CH_NSC_COOP_MAPENC);
	NMAddByte(iSMsg, iCnt);
	for (i=0; i<iCnt; i++)
	{
		sK = "e" + i;
		NMAddString(iSMsg, oE.(sK).id, 24);
		NMAddString(iSMsg, oE.(sK).m, 24);
		NMAddFloat(iSMsg, stf(oE.(sK).x));
		NMAddFloat(iSMsg, stf(oE.(sK).z));
		NMAddFloat(iSMsg, stf(oE.(sK).ay));
	}
	// s67: the storms of his map: their number and the longest time left (the client makes as many, at places of its own)
	int iSt = 0;
	if (CheckAttribute(&worldMap, "storm.num")) { iSt = sti(worldMap.storm.num); }
	float fStT = 0.0;
	for (i=0; i<iSt; i++)
	{
		worldMap.storm.cur = i;
		if (CheckAttribute(&worldMap, "storm.time")) { if (stf(worldMap.storm.time) > fStT) { fStT = stf(worldMap.storm.time); } }
	}
	if (iSt > 4) { iSt = 4; }
	NMAddByte(iSMsg, iSt);
	NMAddFloat(iSMsg, fStT);
	CoopMap_Send(iSMsg);
	NMDelete(iSMsg);
}

// ------------------------------------------------------------------------------------------------
// s50q: an officer fires the cannons of the host from his deck camera (client\OnShip.c "Ship_Fire": NC_SHIP NSC_SHIP_FIRE,
// byte deck 1, his camera place and look). The deck fire of single player (Ship_DoFire with the camera inside) takes them
// instead of the camera of the host: sea_ai.dll p62 reads SeaCameras.Crosshair.CoopAim / CoopP* / CoopD* for this message.
// The bort is the one he looks at, it has to be loaded (the reload of the host is the same for all of them)
// ------------------------------------------------------------------------------------------------
#define CH_NSC_SHIP_FIRE		9		// NSC_SHIP_FIRE
#define CH_AI_CANNON_FIRE		51002	// AI_MESSAGE_CANNON_FIRE
int iCoopFireLog = 0;

void CoopSea_OnShip(int wID, int iMsg)
{
	int iSub = NMGetByte(iMsg);
	if (CoopSea_OwnCtl(wID, iSub, iMsg)) { return; }		// s50s: the officer sails his own ship
	if (iSub == 13) { CoopSea_OnCharge(wID, NMGetString(iMsg)); return; }		// s50x: NSC_SHIP_CHANGE_CHARGE
	if (iSub == 8) { CoopSea_OnSailSet(wID, NMGetByte(iMsg)); return; }		// s50y: NSC_SHIP_SETSAILSTATE (the menu of the interface)
	if (iSub != CH_NSC_SHIP_FIRE) { return; }		// the sails / the helm of the host are his own
	int iDeck = NMGetByte(iMsg);
	if (iDeck == 0)
	{
		// s50r: the ship camera of the officer: the fire of single player with the camera outside (the loaded borts fire at the enemies in their sectors)
		if (!CoopSea_IsOn()) { return; }
		if (!CoopLand_IsMember(wID)) { return; }
		if (!bSeaActive) { return; }
		CoopSea_CliShot(sti(pchar.index));		// s64
		SendMessage(&AISea, "lal", CH_AI_CANNON_FIRE, pchar, 1);
		if (iCoopFireLog < 40) { iCoopFireLog++; Trace("COOP s50r: the officer " + wID + " fires the cannons of the host from the ship camera"); }
		return;
	}
	CoopSea_DeckFire(wID, pchar, iMsg);		// s50z2: the same for his own ship (CoopSea_OwnCtl)
}

// the deck camera of the officer (its place and look) aims the cannons of the ship ch
void CoopSea_DeckFire(int wID, ref ch, int iMsg)
{
	float fPX = NMGetFloat(iMsg);
	float fPY = NMGetFloat(iMsg);
	float fPZ = NMGetFloat(iMsg);
	float fDX = NMGetFloat(iMsg);
	float fDY = NMGetFloat(iMsg);
	float fDZ = NMGetFloat(iMsg);
	if (!CoopSea_IsOn()) { return; }
	if (!CoopLand_IsMember(wID)) { return; }
	if (!bSeaActive) { return; }
	if (!CheckAttribute(ch, "Ship.Pos.x")) { return; }
	float fSX = fPX - stf(ch.Ship.Pos.x);
	float fSZ = fPZ - stf(ch.Ship.Pos.z);
	if (fSX * fSX + fSZ * fSZ > 10000.0)
	{
		if (iCoopFireLog < 40) { iCoopFireLog++; Trace("COOP s50q: the shot of the officer " + wID + " is far from the ship " + ch.id + " (" + fSX + ", " + fSZ + ")"); }
		return;
	}
	float fL = sqrt(fDX * fDX + fDY * fDY + fDZ * fDZ);
	if (fL < 0.01) { return; }
	fDX = fDX / fL;
	fDY = fDY / fL;
	fDZ = fDZ / fL;
	CoopSea_CliShot(sti(ch.index));		// s64
	SeaCameras.Crosshair.CoopAim = 1;
	SeaCameras.Crosshair.CoopPX = fPX;
	SeaCameras.Crosshair.CoopPY = fPY;
	SeaCameras.Crosshair.CoopPZ = fPZ;
	SeaCameras.Crosshair.CoopDX = fDX;
	SeaCameras.Crosshair.CoopDY = fDY;
	SeaCameras.Crosshair.CoopDZ = fDZ;
	SendMessage(&AISea, "lal", CH_AI_CANNON_FIRE, ch, 0);
	DeleteAttribute(&SeaCameras, "Crosshair.CoopAim");
	if (iCoopFireLog < 40) { iCoopFireLog++; Trace("COOP s50q: the officer " + wID + " fires the cannons of " + ch.id + " from " + fPX + ", " + fPY + ", " + fPZ + " along " + fDX + ", " + fDY + ", " + fDZ); }
}

// ------------------------------------------------------------------------------------------------
// s50s (stage 5b): an officer whose character is the captain of a companion ship of the host (single player: the host gives him a
// ship as to any officer) sails it. His helm, his sails and his fire go to that ship: the course is held by the AI task "move"
// to a point ahead, the sails by AI_MESSAGE_SHIP_SET_SAIL_STATE (0 = the task "drift"), the fire is the fire of single player
// with the camera outside (the loaded borts fire at the enemies in their sectors). NSC_COOP_SEAOWN tells the client his slot.
// Coop.Helm -1 left / 0 / 1 right, Coop.Sail 0 / 1 / 2 (the sail state 0, 0.5, 1), Coop.SeaOwn the slot told (255 none)
// ------------------------------------------------------------------------------------------------
#define CH_NSC_COOP_SEAOWN		22
#define CH_NSC_SHIP_TL_ON		2
#define CH_NSC_SHIP_TL_OFF		3
#define CH_NSC_SHIP_TR_ON		4
#define CH_NSC_SHIP_TR_OFF		5
#define CH_NSC_SHIP_SAILUP		6
#define CH_NSC_SHIP_SAILDOWN	7
#define CH_SEA_OWN_MS			250
int iCoopOwnAt = 0;
int iCoopOwnReAt = 0;
int iCoopOwnLog = 0;

// the character of the officer if he commands a ship of this sea now, else -1
int CoopSea_OwnChr(int wID)
{
	int iOff = CoopLand_OffChr(wID);
	if (iOff < 0) { return -1; }
	if (iOff == sti(pchar.index)) { return -1; }
	if (!CoopSea_OnSea(iOff)) { return -1; }
	if (CoopSea_Sunk(iOff)) { return -1; }
	if (!CheckAttribute(&Characters[iOff], "Ship.Pos.x")) { return -1; }
	return iOff;
}

int CoopSea_OwnSlot(int wID)
{
	int iC = CoopSea_OwnChr(wID);
	if (iC < 0) { return 255; }
	int j = CoopSea_SlotOf(iC);
	if (j <= 0) { return 255; }
	return CH_HOST_ID + j;
}

// a control of the officer for his own ship (true = taken)
bool CoopSea_OwnCtl(int wID, int iSub, int iMsg)
{
	if (!CoopSea_IsOn()) { return false; }
	if (!bSeaActive) { return false; }
	int iC = CoopSea_OwnChr(wID);
	if (iC < 0) { return false; }
	int iSail = 2;
	if (CheckAttribute(&NSClients[wID], "Coop.Sail")) { iSail = sti(NSClients[wID].Coop.Sail); }
	switch (iSub)
	{
		case CH_NSC_SHIP_TL_ON:		NSClients[wID].Coop.Helm = -1;		CoopSea_OwnSteer(wID, iC);	return true;	break;
		case CH_NSC_SHIP_TR_ON:		NSClients[wID].Coop.Helm = 1;		CoopSea_OwnSteer(wID, iC);	return true;	break;
		case CH_NSC_SHIP_TL_OFF:	if (CheckAttribute(&NSClients[wID], "Coop.Helm")) { if (sti(NSClients[wID].Coop.Helm) < 0) { NSClients[wID].Coop.Helm = 0; } }	CoopSea_OwnSteer(wID, iC);	return true;	break;
		case CH_NSC_SHIP_TR_OFF:	if (CheckAttribute(&NSClients[wID], "Coop.Helm")) { if (sti(NSClients[wID].Coop.Helm) > 0) { NSClients[wID].Coop.Helm = 0; } }	CoopSea_OwnSteer(wID, iC);	return true;	break;
		case CH_NSC_SHIP_SAILUP:	iSail = iSail + 1; if (iSail > 2) { iSail = 2; } NSClients[wID].Coop.Sail = iSail; CoopSea_OwnSteer(wID, iC); return true;	break;		// s59: up = more sail (as the server of the net game: +0.5)
		case CH_NSC_SHIP_SAILDOWN:	iSail = iSail - 1; if (iSail < 0) { iSail = 0; } NSClients[wID].Coop.Sail = iSail; CoopSea_OwnSteer(wID, iC); return true;	break;
		case 37:	CoopSea_OwnPerk(wID, iC, NMGetByte(iMsg));	return true;	break;		// s62: NSC_SHIP_PERK_USE (an active perk of single player for his ship)
		case 19:	CoopSea_OwnBoard(wID, iC, NMGetClientID(iMsg));	return true;	break;		// s62: NSC_SHIP_BOARD_REQUEST (the boarding from his ship)
		case CH_NSC_SHIP_FIRE:
			if (NMGetByte(iMsg) == 1)		// s50z2: from his deck: where he looks
			{
				CoopSea_DeckFire(wID, &Characters[iC], iMsg);
				return true;
			}
			CoopSea_CliShot(iC);		// s64
			SendMessage(&AISea, "lal", CH_AI_CANNON_FIRE, &Characters[iC], 1);
			if (iCoopOwnLog < 60) { iCoopOwnLog++; Trace("COOP s50s: the officer " + wID + " fires the cannons of his ship " + Characters[iC].id); }
			return true;
		break;
	}
	return false;
}

// the course and the sails of his ship
void CoopSea_OwnSteer(int wID, int iC)
{
	ref ch = &Characters[iC];
	float fAy = 0.0;
	if (CheckAttribute(ch, "Ship.Ang.y")) { fAy = stf(ch.Ship.Ang.y); }
	int iHelm = 0;
	if (CheckAttribute(&NSClients[wID], "Coop.Helm")) { iHelm = sti(NSClients[wID].Coop.Helm); }
	int iSail = 2;
	if (CheckAttribute(&NSClients[wID], "Coop.Sail")) { iSail = sti(NSClients[wID].Coop.Sail); }
	// s61: ship.dll p65 sails a ship with CoopHelm as the ship of the player of single player (the keys: the helm -1 / 0 / 1, the
	// sails 0 / 0.5 / 1), the AI does not steer it any more (it turned it slowly to a point and turned it aside of the others)
	if (iSail < 0) { iSail = 0; }
	if (iSail > 2) { iSail = 2; }
	ch.CoopHelm = iHelm;
	ch.CoopSail = 0.5 * makefloat(iSail);
}

void CoopSea_OwnMsg(int wID, int wS, bool bGar)
{
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_COOP);
	NMAddByte(iSMsg, CH_NSC_COOP_SEAOWN);
	NMAddWord(iSMsg, CoopSea_Gen());
	NMAddByte(iSMsg, wS);
	NetServer_SendMessage(wID, iSMsg, bGar);
	NMDelete(iSMsg);
}

void CoopSea_OwnFrame(int iNow)
{
	if (iNow - iCoopOwnAt < CH_SEA_OWN_MS && iNow >= iCoopOwnAt) { return; }
	iCoopOwnAt = iNow;
	bool bRe = false;
	if (iNow - iCoopOwnReAt >= CH_SEA_RESEND_MS || iNow < iCoopOwnReAt) { iCoopOwnReAt = iNow; bRe = true; }
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopSea_InGen(i)) { continue; }
		int wS = CoopSea_OwnSlot(i);
		int wWas = 255;
		if (CheckAttribute(&NSClients[i], "Coop.SeaOwn")) { wWas = sti(NSClients[i].Coop.SeaOwn); }
		if (wS != wWas)
		{
			NSClients[i].Coop.SeaOwn = wS;
			DeleteAttribute(&NSClients[i], "Coop.Helm");
			DeleteAttribute(&NSClients[i], "Coop.Sail");
			DeleteAttribute(&NSClients[i], "Coop.Course");
			DeleteAttribute(&NSClients[i], "Coop.BoardT");		// s62
			CoopSea_OwnMsg(i, wS, true);
			Trace("COOP s50s: " + NSClients[i].NickName + " commands the sea slot " + wS + " (255 none)");
		}
		else
		{
			if (bRe) { CoopSea_OwnMsg(i, wS, false); }
		}
		if (wS == 255) { CoopSea_BoardSend(i, -1); continue; }
		int iC = CoopSea_OwnChr(i);
		CoopSea_BoardSend(i, CoopSea_BoardFind(iC));		// s62
		if (iC >= 0)
		{
			// s59: he steers it from the start (the AI of single player sailed it as a companion till his first control and
			// turned it / set its sails between): the course and the sails it has now
			if (!CheckAttribute(&NSClients[i], "Coop.Sail"))
			{
				NSClients[i].Coop.Sail = CoopSea_OwnSailNow(iC);
				Ship_SetTaskDefend(0, iC, sti(pchar.index));		// s61: the task of a companion ("sail to" moves it with the host)
				Trace("COOP s59: the ship of " + NSClients[i].NickName + " is his from now (sails " + NSClients[i].Coop.Sail + ")");
			}
			CoopSea_OwnSteer(i, iC);
		}
	}
	CoopSea_HoldFrame(iNow);		// s61
}

// ------------------------------------------------------------------------------------------------
// s50v: a bort is loaded (sea_ai\AIShip.c Ship_OnBortReloaded, the second handler of SHIP_BORT_RELOADED): the officers who
// watch this ship (the one of the host, or their own ship of 5b) hear it (client: NetClient_CoopSeaBort)
// ------------------------------------------------------------------------------------------------
#define CH_NSC_COOP_SEABORT		24

void CoopSea_OnBort()
{
	aref aCh = GetEventData();
	string sBort = GetEventData();
	if (!CoopSea_IsOn()) { return; }
	if (!bSeaActive) { return; }
	if (bAbordageStarted) { return; }
	int iB = -1;
	if (sBort == "cannonl") { iB = 0; }
	if (sBort == "cannonr") { iB = 1; }
	if (iB < 0) { return; }
	if (!CheckAttribute(aCh, "index")) { return; }
	int iC = sti(aCh.index);
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopSea_InGen(i)) { continue; }
		int iMine = CoopSea_OwnChr(i);
		bool bTo = false;
		if (iMine >= 0) { if (iMine == iC) { bTo = true; } }
		else { if (iC == nMainCharacterIndex) { bTo = true; } }
		if (!bTo) { continue; }
		int iSMsg = NMCreate();
		NMAddByte(iSMsg, CH_NC_COOP);
		NMAddByte(iSMsg, CH_NSC_COOP_SEABORT);
		NMAddWord(iSMsg, CoopSea_Gen());
		NMAddByte(iSMsg, iB);
		NetServer_SendMessage(i, iSMsg, true);
		NMDelete(iSMsg);
	}
}

// ------------------------------------------------------------------------------------------------
// s50x: a player changes the charge (client\OnShip.c hk_charge1..4: NC_SHIP NSC_SHIP_CHANGE_CHARGE, string): the ship he
// commands (s50s), else the ship of the host (as single player, battle_interface\BattleInterface.c BI_ProcessControlPress)
// ------------------------------------------------------------------------------------------------
void CoopSea_OnCharge(int wID, string sCh)
{
	if (!CoopSea_IsOn()) { return; }
	if (!CoopLand_IsMember(wID)) { return; }
	if (!bSeaActive) { return; }
	if (bAbordageStarted) { return; }
	int iG = -1;
	string sName = "";
	if (sCh == "Balls") { iG = GOOD_BALLS; sName = "ядра"; }
	if (sCh == "Grapes") { iG = GOOD_GRAPES; sName = "картечь"; }
	if (sCh == "Knippels") { iG = GOOD_KNIPPELS; sName = "книппели"; }
	if (sCh == "Bombs") { iG = GOOD_BOMBS; sName = "бомбы"; }
	if (iG < 0) { return; }
	int iC = CoopSea_OwnChr(wID);
	ref ch;
	if (iC >= 0) { makeref(ch, Characters[iC]); }
	else { ch = GetMainCharacter(); }
	if (!IsEntity(ch)) { return; }
	Ship_ChangeCharge(ch, iG);
	string sNick = NSClients[wID].NickName;
	if (iC < 0) { Log_Info("Кооп: " + sNick + " заряжает пушки: " + sName); }
	NetServer_SayTo(wID, "Заряд: " + sName + " (перезарядка)");
	Trace("COOP s50x: the officer " + wID + " charges " + sCh + " on the ship of " + ch.id);
}

// ------------------------------------------------------------------------------------------------
// s50y: the sea interface of the officers (client: NetClient_CoopSeaHud): the borts (the distance, the charge, the damage), the
// charge and the ammunition of the ship each one watches (his own ship of 5b, else the ship of the host), every 150 ms
// ------------------------------------------------------------------------------------------------
#define CH_NSC_COOP_SEAHUD		25
int iCoopSeaHudAt = 0;

#define CH_NSC_COOP_SPYINFO		28		// s54
int iCoopSpyAt = 0;
int iCoopSpyDateAt = 0;
int iCoopSpyJ = 0;

// s54: the spyglass of the players: the captains of the ships of the sea (4 slots every 0.5 s), the date and the time of the host
// (every 2 s, the sea HUD of the client showed its own date only)
void CoopSea_SpyFrame(int iNow)
{
	if (iNow - iCoopSpyAt < 500 && iNow >= iCoopSpyAt) { return; }
	iCoopSpyAt = iNow;
	if (!bSeaActive) { return; }
	int i, j, k, n, iSMsg;
	bool bAny = false;
	for (i=0; i<COOP_MAXCLIENTS; i++) { if (CoopSea_InGen(i)) { bAny = true; break; } }
	if (!bAny) { return; }
	if (iNow - iCoopSpyDateAt >= 2000 || iNow < iCoopSpyDateAt)
	{
		iCoopSpyDateAt = iNow;
		iSMsg = NMCreate();
		NMAddByte(iSMsg, CH_NC_COOP);
		NMAddByte(iSMsg, CH_NSC_COOP_SPYINFO);
		NMAddWord(iSMsg, CoopSea_Gen());
		NMAddByte(iSMsg, 255);
		NMAddString(iSMsg, GetQuestBookData(), 60);
		for (i=0; i<COOP_MAXCLIENTS; i++)
		{
			if (!CoopSea_InGen(i)) { continue; }
			NetServer_SendMessage(i, iSMsg, false);
		}
		NMDelete(iSMsg);
		CoopSea_FortSpy();		// s56
	}
	n = 0;
	for (k=0; k<CH_SEA_SLOTS; k++)
	{
		j = iCoopSpyJ;
		iCoopSpyJ++;
		if (iCoopSpyJ >= CH_SEA_SLOTS) { iCoopSpyJ = 0; }
		if (CoopSea_Chr(j) < 0) { continue; }
		iSMsg = CoopSea_SpyMsg(j);
		for (i=0; i<COOP_MAXCLIENTS; i++)
		{
			if (!CoopSea_InGen(i)) { continue; }
			NetServer_SendMessage(i, iSMsg, false);
		}
		NMDelete(iSMsg);
		n++;
		if (n >= 4) { break; }
	}
}

// the caliber line of the spyglass of single player (battle_interface\ispyglass.c SetSpyGlassData)
string CoopSea_SpyCal(ref ch)
{
	if (!CheckAttribute(ch, "Ship.Cannons.Type")) { return ""; }
	int iT = sti(ch.Ship.Cannons.Type);
	if (iT == CANNON_TYPE_NONECANNON) { return ""; }
	if (GetCannonQuantity(ch) <= 0) { return ""; }
	ref rCn = GetCannonByType(iT);
	if (!CheckAttribute(rCn, "caliber")) { return ""; }
	string sN = " Пушки ";
	if (CheckAttribute(rCn, "type")) { if (sti(rCn.type) == CANNON_NAME_CULVERINE) { sN = " Кулеврины "; } }
	return sN + sti(rCn.caliber) + "ф";
}

int CoopSea_SpyMsg(int j)
{
	int iChr = CoopSea_Chr(j);
	ref ch = &Characters[iChr];
	string sShip = "";
	if (CheckAttribute(ch, "Ship.Name")) { sShip = ch.Ship.Name; }
	string sFace = "";
	if (CheckAttribute(ch, "CoopFaceTex")) { sFace = ch.CoopFaceTex; }
	else { if (CheckAttribute(ch, "FaceId")) { sFace = "interfaces\portraits\256\face_" + ch.FaceId + ".tga"; } }
	int iCh = -1;
	if (CheckAttribute(ch, "Ship.Cannons.Charge.Type"))
	{
		switch (sti(ch.Ship.Cannons.Charge.Type))
		{
			case GOOD_BALLS: iCh = 0; break;
			case GOOD_GRAPES: iCh = 3; break;
			case GOOD_KNIPPELS: iCh = 2; break;
			case GOOD_BOMBS: iCh = 1; break;
		}
	}
	if (iCh < 0) { iCh = 0; }
	int iCrew = 0;
	if (CheckAttribute(ch, "Ship.Crew.Quantity")) { iCrew = sti(ch.Ship.Crew.Quantity); }
	if (iCrew < 0) { iCrew = 0; }
	if (iCrew > 65000) { iCrew = 65000; }
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_COOP);
	NMAddByte(iSMsg, CH_NSC_COOP_SPYINFO);
	NMAddWord(iSMsg, CoopSea_Gen());
	NMAddByte(iSMsg, CH_HOST_ID + j);
	NMAddString(iSMsg, sShip, 32);
	NMAddString(iSMsg, GetFullName(ch), 48);
	NMAddString(iSMsg, sFace, 64);
	NMAddByte(iSMsg, GetCharacterSkill(ch, SKILL_DEFENCE));
	NMAddByte(iSMsg, GetCharacterSkill(ch, SKILL_CANNONS));
	NMAddByte(iSMsg, GetCharacterSkill(ch, SKILL_ACCURACY));
	NMAddByte(iSMsg, GetCharacterSkill(ch, SKILL_SAILING));
	NMAddByte(iSMsg, GetCharacterSkill(ch, SKILL_REPAIR));
	NMAddByte(iSMsg, GetCharacterSkill(ch, SKILL_GRAPPLING));
	NMAddString(iSMsg, CoopSea_SpyCal(ch), 24);
	NMAddByte(iSMsg, iCh);
	NMAddWord(iSMsg, iCrew);
	NMAddWord(iSMsg, GetIntactCannonQuantity(ch));
	NMAddWord(iSMsg, GetCannonQuantity(ch));
	int iMush = 0;
	if (CheckCharacterPerk(ch, "MusketsShoot")) { iMush = 1; }
	NMAddByte(iSMsg, iMush);		// s61
	return iSMsg;
}

void CoopSea_HudFrame(int iNow)
{
	CoopSea_SpyFrame(iNow);		// s54
	if (iNow - iCoopSeaHudAt < 150 && iNow >= iCoopSeaHudAt) { return; }
	iCoopSeaHudAt = iNow;
	if (!bSeaActive) { return; }
	if (bAbordageStarted) { return; }
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopSea_InGen(i)) { continue; }
		int iC = CoopSea_OwnChr(i);
		int wS = CH_HOST_ID;
		if (iC >= 0)
		{
			wS = CoopSea_OwnSlot(i);
			if (wS == 255) { iC = -1; wS = CH_HOST_ID; }
		}
		if (iC < 0) { iC = sti(pchar.index); }
		CoopSea_HudMsg(i, wS, iC);
	}
}

void CoopSea_HudMsg(int wID, int wS, int iC)
{
	ref ch = &Characters[iC];
	int iCh = 0;
	if (CheckAttribute(ch, "Ship.Cannons.Charge.Type")) { iCh = sti(ch.Ship.Cannons.Charge.Type); }
	if (iCh < 0 || iCh > 255) { iCh = 0; }
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_COOP);
	NMAddByte(iSMsg, CH_NSC_COOP_SEAHUD);
	NMAddWord(iSMsg, CoopSea_Gen());
	NMAddByte(iSMsg, wS);
	NMAddByte(iSMsg, iCh);
	CoopSea_HudBort(iSMsg, ch, "cannonl");
	CoopSea_HudBort(iSMsg, ch, "cannonr");
	CoopSea_HudBort(iSMsg, ch, "cannonf");
	CoopSea_HudBort(iSMsg, ch, "cannonb");
	NMAddWord(iSMsg, CoopSea_HudGood(ch, GOOD_BALLS));
	NMAddWord(iSMsg, CoopSea_HudGood(ch, GOOD_GRAPES));
	NMAddWord(iSMsg, CoopSea_HudGood(ch, GOOD_KNIPPELS));
	NMAddWord(iSMsg, CoopSea_HudGood(ch, GOOD_BOMBS));
	// s51: the wind (the one of single player changes all the time)
	float fWS = 0.0;
	float fWA = 0.0;
	if (CheckAttribute(&Weather, "Wind.Speed")) { fWS = stf(Weather.Wind.Speed); }
	if (CheckAttribute(&Weather, "Wind.Angle")) { fWA = stf(Weather.Wind.Angle); }
	if (fWS < 0.0) { fWS = 0.0; }
	if (fWS > 600.0) { fWS = 600.0; }
	while (fWA < 0.0) { fWA = fWA + PIm2; }
	while (fWA >= PIm2) { fWA = fWA - PIm2; }
	NMAddWord(iSMsg, makeint(fWS * 100.0));
	NMAddWord(iSMsg, makeint(fWA * 10000.0));
	NMAddByte(iSMsg, CoopSea_PerkFlags(iC));		// s62: the active perks of his own ship ready now
	NMAddByte(iSMsg, CoopSea_BortMask(ch));		// s63: the borts with cannons (the crosshair hides elsewhere)
	NetServer_SendMessage(wID, iSMsg, false);
	NMDelete(iSMsg);
}

// sea_ai.dll writes the borts of a ship of single player into its character
void CoopSea_HudBort(int iSMsg, ref ch, string sB)
{
	float fD = 0.0;
	float fC = 1.0;
	float fM = 0.0;
	if (CheckAttribute(ch, "Ship.Cannons.Borts." + sB + ".MaxFireDistance")) { fD = stf(ch.Ship.Cannons.Borts.(sB).MaxFireDistance); }
	if (CheckAttribute(ch, "Ship.Cannons.Borts." + sB + ".ChargeRatio")) { fC = stf(ch.Ship.Cannons.Borts.(sB).ChargeRatio); }
	if (CheckAttribute(ch, "Ship.Cannons.Borts." + sB + ".DamageRatio")) { fM = stf(ch.Ship.Cannons.Borts.(sB).DamageRatio); }
	if (fD < 0.0) { fD = 0.0; }
	if (fD > 65000.0) { fD = 65000.0; }
	if (fC < 0.0) { fC = 0.0; }
	if (fC > 1.0) { fC = 1.0; }
	if (fM < 0.0) { fM = 0.0; }
	if (fM > 1.0) { fM = 1.0; }
	// s53: a bort without cannons (the front and the back of a tartane) is shown empty, as the net server does it
	// (net\server\OnShip.c): the missing ChargeRatio of single player read as 1.0 drew loaded cannons there
	if (CoopSea_BortCannons(ch, sB) <= 0) { fC = 0.0; }
	NMAddWord(iSMsg, makeint(fD));
	NMAddByte(iSMsg, makeint(fC * 255.0));
	NMAddByte(iSMsg, makeint(fM * 255.0));
}

// s53: the cannons of the bort sB (cannonl, cannonr, cannonf, cannonb) of the ship of ch, the broken ones too
int CoopSea_BortCannons(ref ch, string sB)
{
	if (!CheckAttribute(ch, "Ship.Type")) { return 0; }
	int iT = sti(ch.Ship.Type);
	if (iT < 0 || iT >= REAL_SHIPS_QUANTITY) { return 0; }
	if (CheckAttribute(ch, "Ship.Cannons.Type")) { if (sti(ch.Ship.Cannons.Type) == CANNON_TYPE_NONECANNON) { return 0; } }
	string sQ = "lcannon";
	if (sB == "cannonr") { sQ = "rcannon"; }
	if (sB == "cannonf") { sQ = "fcannon"; }
	if (sB == "cannonb") { sQ = "bcannon"; }
	if (!CheckAttribute(&RealShips[iT], sQ)) { return 0; }
	return sti(RealShips[iT].(sQ));
}

int CoopSea_HudGood(ref ch, int iG)
{
	int q = GetCargoGoods(ch, iG);
	if (q < 0) { q = 0; }
	if (q > 65000) { q = 65000; }
	return q;
}

// the sails of his own ship from the menu of the interface (0 / 1 / 2 as CoopSea_OwnCtl)
void CoopSea_OnSailSet(int wID, int iS)
{
	if (!CoopSea_IsOn()) { return; }
	if (!bSeaActive) { return; }
	int iC = CoopSea_OwnChr(wID);
	if (iC < 0) { return; }
	if (iS < 0) { iS = 0; }
	if (iS > 2) { iS = 2; }
	NSClients[wID].Coop.Sail = iS;
	CoopSea_OwnSteer(wID, iC);
}

// ================================================================================================
// s55: the boat rescue (the perk ShipEscape): the host or a coop officer whose ship dies goes to the nearest live ship of the
// squadron (a coop officer or an NPC companion), its captain goes to the passengers and gets the dying ship
// (sea_ai\AIShip.c ShipDead asks by "CoopSea_ShipDeadEvent"; the ships change as at the exchange of single player:
// SeaAI_SwapShipsAttributes + AI_MESSAGE_SWAP_SHIPS). The brander of the host (the command of the battle interface) and of the
// officers (F2, the ship page): the first order arms it for 30 s, the second blows the ship up like the brander of the net
// game. The mine of an officer: SetMineFree of single player (interface\ship.c) from his ship or the ship of the host.
// ================================================================================================
#define CH_ESC_BRANDER_MS		30000
#define CH_ESC_BRANDER_POWDER	50
object CoopEscB;		// b<character> = the time of the first order of the brander
object CoopEscP;		// y<character> = the captain who got a dying ship (his ship type goes when the sea is over)

void CoopEsc_On(bool bOn)
{
	DelEventHandler("CoopSea_ShipDeadEvent", "CoopSea_ShipDeadEv");
	DelEventHandler("CoopSea_HostBranderEvent", "CoopSea_HostBranderEv");
	DelEventHandler("CoopSea_EscAfter", "CoopSea_EscAfter");
	DelEventHandler("CoopSea_EscRegen", "CoopSea_EscRegen");
	DelEventHandler("CoopSea_OffSunk", "CoopSea_OffSunk");		// s63
	DelEventHandler("CoopSea_PerkNote", "CoopSea_PerkNote");
	DelEventHandler("CoopSea_TpEnd", "CoopSea_TpEnd");		// s66
	DelEventHandler("CoopSea_MastEvent", "CoopSea_MastEv");		// s67
	DelEventHandler("CoopSea_BrBoardEvent", "CoopSea_BrBoardEv");
	DelEventHandler("CoopSea_BrBoomEnd", "CoopSea_BrBoomEnd");
	bCoopEscOn = bOn;
	bCoopEscBusy = false;
	iCoopEscDead = -1;
	DeleteAttribute(&CoopEscB, "");
	CoopSea_NcClearAll();		// s66: no ship stays without its physics (ship.dll p66)
	if (!bOn) { return; }
	SetEventHandler("CoopSea_ShipDeadEvent", "CoopSea_ShipDeadEv", 0);
	SetEventHandler("CoopSea_HostBranderEvent", "CoopSea_HostBranderEv", 0);
	SetEventHandler("CoopSea_EscAfter", "CoopSea_EscAfter", 0);
	SetEventHandler("CoopSea_EscRegen", "CoopSea_EscRegen", 0);
	SetEventHandler("CoopSea_OffSunk", "CoopSea_OffSunk", 0);		// s63
	SetEventHandler("CoopSea_PerkNote", "CoopSea_PerkNote", 0);
	SetEventHandler("CoopSea_TpEnd", "CoopSea_TpEnd", 0);		// s66
	SetEventHandler("CoopSea_MastEvent", "CoopSea_MastEv", 0);		// s67: sea_ai\AIShip.c Ship_MastDamage
	SetEventHandler("CoopSea_BrBoardEvent", "CoopSea_BrBoardEv", 0);		// s67: sea_ai\AIShip.c Ship_CoopBrBoard
	SetEventHandler("CoopSea_BrBoomEnd", "CoopSea_BrBoomEnd", 0);
}

// the player whose coop officer this character is, -1
int CoopEsc_WidOf(int iChr)
{
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopLand_IsMember(i)) { continue; }
		if (CoopPg_Off(i) == iChr) { return i; }
	}
	return -1;
}

void CoopEsc_Say(int wID, string sText)
{
	if (wID < 0) { Log_Info(sText); return; }
	CoopHost_CmdAnswer(wID, sText);
}

void CoopEsc_SayAll(string sText)
{
	Log_Info(sText);
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopLand_IsMember(i)) { continue; }
		NetServer_SayTo(i, sText);
	}
}

bool CoopEsc_HasPerk(ref ch, string sPerk)
{
	if (CheckCharacterPerk(ch, sPerk)) { return true; }
	return CheckOfficersPerk(ch, sPerk);
}

// the nearest live ship of the squadron for the captain iX (not the host, not a companion of a quest), -1
int CoopEsc_Target(int iX)
{
	ref rX, rC;
	makeref(rX, Characters[iX]);
	if (!CheckAttribute(rX, "Ship.Pos.x")) { return -1; }
	int iBest = -1;
	float fBest = 100000000.0;
	int i, iC;
	float fDX, fDZ, fD;
	for (i=1; i<COMPANION_MAX; i++)
	{
		iC = GetCompanionIndex(pchar, i);
		if (iC < 0) { continue; }
		if (iC == iX) { continue; }
		if (iC == sti(pchar.index)) { continue; }
		makeref(rC, Characters[iC]);
		if (!CoopEsc_Free(rC)) { continue; }		// s56
		if (!CoopSea_OnSea(iC)) { continue; }
		if (CoopSea_Sunk(iC)) { continue; }
		if (!CheckAttribute(rC, "Ship.Pos.x")) { continue; }
		fDX = stf(rC.Ship.Pos.x) - stf(rX.Ship.Pos.x);
		fDZ = stf(rC.Ship.Pos.z) - stf(rX.Ship.Pos.z);
		fD = fDX * fDX + fDZ * fDZ;
		if (fD < fBest) { fBest = fD; iBest = iC; }
	}
	return iBest;
}

// sea_ai\AIShip.c ShipDead: the ship of iX dies now
void CoopSea_ShipDeadEv()
{
	int iX = GetEventData();
	if (!bSeaActive) { return; }
	if (bAbordageStarted) { return; }
	ref rX, rY;
	makeref(rX, Characters[iX]);
	bool bHost = false;
	if (iX == sti(pchar.index)) { bHost = true; }
	int wX = -1;
	if (!bHost)
	{
		wX = CoopEsc_WidOf(iX);
		if (wX < 0) { return; }		// not a coop officer: single player goes on
		if (!IsCompanion(rX)) { return; }
	}
	if (!CoopEsc_HasPerk(rX, "ShipEscape"))
	{
		if (!bHost) { PostEvent("CoopSea_OffSunk", 100, "ll", iX, wX); }		// s63
		return;
	}
	int iY = CoopEsc_Target(iX);
	if (iY < 0)
	{
		Trace("COOP s55: the ship of " + rX.id + " dies, no ship of the squadron for the boat");
		if (!bHost) { PostEvent("CoopSea_OffSunk", 100, "ll", iX, wX); }		// s63
		return;
	}
	makeref(rY, Characters[iY]);
	string sOldShip = "";
	if (CheckAttribute(rX, "Ship.Name")) { sOldShip = rX.Ship.Name; }
	int jX = CoopSea_SlotOf(iX);
	int jY = CoopSea_SlotOf(iY);
	// the captain of the ship that takes him goes to the passengers (the dying ship is not one of the squadron then)
	// s67: no noclip / teleport goes over to the other ship (the host got the ship of a player: it flew into the island)
	if (bHost) { if (bCoopNc && bCoopNcSea) { CoopAdm_NoclipOff(); } }
	CoopSea_NcDel(rX);
	CoopSea_NcDel(rY);
	RemoveCharacterCompanion(pchar, rY);
	AddPassenger(pchar, rY, false);
	SeaAI_SwapShipsAttributes(rX, rY, true);
	SeaAI_SwapShipAfterAbordage(rX, rY);
	iCoopEscDead = iY;
	string sYA = "y" + iY;
	CoopEscP.(sYA) = 1;
	string sNewShip = "";
	if (CheckAttribute(rX, "Ship.Name")) { sNewShip = rX.Ship.Name; }
	Trace("COOP s55: " + rX.id + " goes by boat from <" + sOldShip + "> to <" + sNewShip + "> of " + rY.id + " (slots " + jX + " / " + jY + "), host " + bHost);
	CoopEsc_SayAll(GetFullName(rX) + " спасся на шлюпке и принял корабль '" + sNewShip + "'. " + GetFullName(rY) + " переведён в пассажиры.");
	if (bHost)
	{
		// the ship of the host is the slot 0 of the players: a new sea for them (CoopSea_Frame begins it)
		PostEvent("CoopSea_EscRegen", 50);
	}
	else
	{
		// the slots follow the ships: the old one of X sinks with Y, the one of Y goes on with X
		if (jX > 0) { CoopSea_SetChr(jX, iY); }
		if (jY > 0) { CoopSea_SetChr(jY, iX); }
	}
	PostEvent("CoopSea_EscAfter", 100, "l", iY);
}

// the passenger has gone down with no ship: he lives (ShipDead has put his hit points to 0)
void CoopSea_EscAfter()
{
	int iY = GetEventData();
	ref rY;
	makeref(rY, Characters[iY]);
	LAi_SetCurHP(rY, LAi_GetCharacterMaxHP(rY));
	Trace("COOP s55: the passenger " + rY.id + " lives on");
}

void CoopSea_EscRegen()
{
	if (!CoopSea_IsOn()) { return; }
	CoopSea_BallsOff();
	CoopSeaH.On = 0;
	Trace("COOP s55: the host has a new ship: the sea goes again for the players");
}

// the sea is over: the passengers who got a dying ship have no ship
void CoopEsc_Flush()
{
	aref arE;
	makearef(arE, CoopEscP);
	int n = GetAttributesNum(arE);
	if (n <= 0) { return; }
	int i, iY;
	string sA;
	ref rY;
	for (i=0; i<n; i++)
	{
		sA = GetAttributeName(GetAttributeN(arE, i));
		iY = sti(strcut(sA, 1, strlen(sA) - 1));
		if (iY < 0 || iY >= TOTAL_CHARACTERS) { continue; }
		makeref(rY, Characters[iY]);
		if (IsCompanion(rY)) { continue; }
		if (iY == sti(pchar.index)) { continue; }
		rY.Ship.Type = SHIP_NOTUSED;
		DeleteAttribute(rY, "Ship.Sink");
		Trace("COOP s55: " + rY.id + " has no ship now");
	}
	DeleteAttribute(&CoopEscP, "");
}

// ------------------------------------------------------------------------------------------------ the brander
// the order of the battle interface of the host (battle_interface\BattleInterface.c BI_Brander)
void CoopSea_HostBranderEv()
{
	if (!CoopSea_HostReady()) { return; }
	CoopEsc_Brander(sti(pchar.index), -1);
}

// F2 of an officer: the brander of his own ship (a companion of the host)
void CoopEsc_OffBrander(int wID)
{
	if (!CoopSea_HostReady()) { CoopEsc_Say(wID, "Брандер: только в море"); return; }
	int iC = CoopSea_OwnChr(wID);
	if (iC < 0) { CoopEsc_Say(wID, "Брандер: нужен свой корабль (компаньон хоста)"); return; }
	ref rC;
	makeref(rC, Characters[iC]);
	if (!CoopEsc_HasPerk(rC, "Brander")) { CoopEsc_Say(wID, "Брандер: у вашего офицера нет умения 'Брандер'"); return; }
	if (!CoopEsc_Free(rC)) { CoopEsc_Say(wID, "Брандер: этот корабль взорвать нельзя"); return; }
	CoopEsc_Brander(iC, wID);
}

void CoopEsc_Brander(int iX, int wID)
{
	ref rX;
	makeref(rX, Characters[iX]);
	if (CoopSea_Sunk(iX)) { return; }
	int iNow = Net_GetTickCount();
	string sA = "b" + iX;
	int iAt = 0;
	if (CheckAttribute(&CoopEscB, sA)) { iAt = sti(CoopEscB.(sA)); }
	int iPowder = GetCargoGoods(rX, GOOD_POWDER);
	bool bFirst = false;
	if (iAt == 0) { bFirst = true; }
	if (iNow - iAt > CH_ESC_BRANDER_MS) { bFirst = true; }
	if (iNow < iAt) { bFirst = true; }
	if (bFirst)
	{
		if (iPowder < CH_ESC_BRANDER_POWDER) { CoopEsc_Say(wID, "Брандер: не хватает пороха, в трюме " + iPowder + ", нужно " + CH_ESC_BRANDER_POWDER); return; }
		CoopEscB.(sA) = iNow;
		rX.CoopBrArmed = 1;		// s67: a boarding of this ship blows it up now (CoopEsc_BoardBoom)
		string sW = "Брандер: прикажите ещё раз в течение " + (CH_ESC_BRANDER_MS / 1000) + " секунд, чтобы взорвать корабль '" + rX.Ship.Name + "' (абордаж этого корабля тоже его взорвет).";
		bool bWarnEsc = false;		// s64: the players have the boat by default: the warning only for the host
		if (iX == sti(pchar.index))
		{
			if (!CoopEsc_HasPerk(rX, "ShipEscape")) { bWarnEsc = true; }
			if (CoopEsc_Target(iX) < 0) { bWarnEsc = true; }
		}
		if (bWarnEsc)
		{
			sW = sW + " Внимание: нет спасения на шлюпке на другой корабль эскадры";
			if (iX == sti(pchar.index)) { sW = sW + " - гибель корабля хоста = конец игры"; }
			sW = sW + ".";
		}
		CoopEsc_Say(wID, sW);
		Trace("COOP s55: the brander of " + rX.id + " is armed (powder " + iPowder + ")");
		return;
	}
	DeleteAttribute(&CoopEscB, sA);
	DeleteAttribute(rX, "CoopBrArmed");		// s67
	if (iPowder < CH_ESC_BRANDER_POWDER) { CoopEsc_Say(wID, "Брандер: не хватает пороха, в трюме " + iPowder + ", нужно " + CH_ESC_BRANDER_POWDER); return; }
	CoopEsc_Boom(iX, iPowder);
}

// the blast like the brander of the net game (net\server\OnLoad.c NetServer_BranderBoom): the ships around, then the own one
void CoopEsc_Boom(int iX, int iPowder)
{
	ref rX, rV;
	makeref(rX, Characters[iX]);
	float fMax = 1000.0 + makefloat(iPowder) * 4.0;
	float fR = 1.9 * (45.0 + (7.0 - makefloat(GetCharacterShipClass(rX))) * 15.0);
	float bx = stf(rX.Ship.Pos.x);
	float bz = stf(rX.Ship.Pos.z);
	int i, iV;
	int iHit = 0;
	float fDX, fDZ, fD, fB;
	for (i=0; i<iNumShips; i++)
	{
		iV = Ships[i];
		if (iV < 0) { continue; }
		if (iV == iX) { continue; }
		bool bOwnV = false;		// s64: the host and the companions get it too when the friendly fire is on
		if (iV == sti(pchar.index)) { bOwnV = true; }
		makeref(rV, Characters[iV]);
		if (IsCompanion(rV)) { bOwnV = true; }
		// s66: the ships of the own side get it too (no friendly fire check): all the ships around
		if (CoopSea_Sunk(iV)) { continue; }
		if (!CheckAttribute(rV, "Ship.Pos.x")) { continue; }
		fDX = stf(rV.Ship.Pos.x) - bx;
		fDZ = stf(rV.Ship.Pos.z) - bz;
		fD = sqrt(fDX * fDX + fDZ * fDZ);
		if (fD > fR) { continue; }
		if (fD < 10.0) { fD = 10.0; }
		fB = (fR - fD) / (fR - 10.0);
		// as the mine of single player (sea_ai\AISeaGoods.c MakeMineBoom): a ship not at war gets hostile
		if (!bOwnV && GetNationRelation2MainCharacter(sti(rV.nation)) != RELATION_ENEMY)
		{
			if (!CheckAttribute(rV, "Coastal_Captain"))
			{
				Ship_NationAgressive(rV, rV);
				DoQuestCheckDelay("NationUpdate", 0.7);
			}
		}
		Ship_ApplyCrewHitpoints(rV, makefloat(GetCrewQuantity(rV)) * 0.6 * fB);
		Ship_ApplyHullHitpoints(rV, fMax * fB, KILL_BY_BALL, iX);
		iHit++;
	}
	string sShip = rX.Ship.Name;
	Trace("COOP s55: the brander of " + rX.id + " goes off: powder " + iPowder + ", damage " + fMax + ", radius " + fR + ", ships hit " + iHit);
	CoopEsc_SayAll("Брандер: корабль '" + sShip + "' взорван (" + GetFullName(rX) + "), задето кораблей: " + iHit);
	RemoveCharacterGoods(rX, GOOD_POWDER, iPowder);
	SetCrewQuantity(rX, 0);
	rX.CoopBoom = 1;		// s56: the players see it blow up (CoopSea_DeadMsg)
	Ship_Detonate(rX, false, true);		// ShipDead: the boat rescue of the captain, if he can
}

// ------------------------------------------------------------------------------------------------ the mine of an officer
// the ship of his F2 page (net\coop\CoopHost.c CoopPg_Ship): his own one, else the one of the host
int CoopEsc_PgShip(int iOff)
{
	ref off;
	makeref(off, Characters[iOff]);
	if (IsCompanion(off))
	{
		if (CheckAttribute(off, "Ship.Type")) { if (sti(off.Ship.Type) != SHIP_NOTUSED) { return iOff; } }
	}
	return sti(pchar.index);
}

void CoopEsc_OffMine(int wID)
{
	if (!CoopSea_HostReady()) { CoopEsc_Say(wID, "Мину можно сбросить только в море"); return; }
	int iOff = CoopPg_Off(wID);
	if (iOff < 0) { CoopEsc_Say(wID, "У хоста ещё нет вашего офицера"); return; }
	int iS = CoopEsc_PgShip(iOff);
	ref ch;
	makeref(ch, Characters[iS]);
	if (CoopSea_Sunk(iS)) { return; }
	if (!CoopEsc_Free(ch)) { CoopEsc_Say(wID, "С этого корабля мину сбросить нельзя"); return; }
	int iP = GetCargoGoods(ch, GOOD_POWDER);
	if (iP < MINE_POWDER) { CoopEsc_Say(wID, "Не хватает пороха для мины: в трюме " + iP + ", нужно " + MINE_POWDER); return; }
	SetMineFree(ch, 1);
	CoopEsc_Say(wID, "Мина сброшена с корабля '" + ch.Ship.Name + "', пороха осталось " + GetCargoGoods(ch, GOOD_POWDER));
	Log_Info("Кооп: " + NSClients[wID].NickName + " сбросил мину с корабля '" + ch.Ship.Name + "'");
	Trace("COOP s55: the mine of " + wID + " from " + ch.id);
	CoopPg_Request(wID, 2, "");
}

// ================================================================================================
// s56: the sinking of the ships of the coop sea for the players (NSC_SHIP_DEAD as the server of the net game sends it), the
// fort of the island in their spyglass, the officers of the players count as free (they are "not removable" only for the
// leadership of the host, net\coop\CoopHost.c CoopHost_StaleOfficers)
// ================================================================================================
#define CH_NSC_SHIP_DEAD		1		// NSC_SHIP_DEAD
#define CH_SHIP_NOKILLER		254		// DST_INVALID of a client id byte
#define CH_SPY_FORT				254		// NSC_COOP_SPYINFO slot of the fort

bool CoopEsc_Free(ref ch)
{
	if (CheckAttribute(ch, "CoopOfficer")) { return true; }
	return GetRemovable(ch);
}

void CoopSea_DeadMsg(int j)
{
	int iChr = CoopSea_Chr(j);
	if (iChr < 0) { return; }
	ref ch = &Characters[iChr];
	int iDet = 0;
	if (CheckAttribute(ch, "CoopBoom")) { iDet = 1; DeleteAttribute(ch, "CoopBoom"); }
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_SHIP);
	NMAddByte(iSMsg, CH_NSC_SHIP_DEAD);
	NMAddClientID(iSMsg, CH_HOST_ID + j);
	NMAddByte(iSMsg, 255);		// a kill status with no line in the chat (client\OnShip.c NetClient_AnnounceKill)
	NMAddClientID(iSMsg, CH_SHIP_NOKILLER);
	NMAddByte(iSMsg, iDet);
	NMAddFloat(iSMsg, 0.017 * (frnd() * 2.0 - 1.0));
	NMAddFloat(iSMsg, 0.35);
	NMAddFloat(iSMsg, 0.017 * (frnd() * 2.0 - 1.0));
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopSea_InGen(i)) { continue; }
		NetServer_SendMessage(i, iSMsg, true);
	}
	NMDelete(iSMsg);
	Trace("COOP s56: the ship of slot " + (CH_HOST_ID + j) + " (" + ch.id + ") goes down for the players, blown up " + iDet);
}

// the fort nearest to the host as single player shows it in the spyglass (battle_interface\ispyglass.c), every 2 s
void CoopSea_FortSpy()
{
	string sI = CoopSea_Island();
	if (sI == "") { return; }
	int iI = FindIsland(sI);
	if (iI < 0) { return; }
	if (!CheckAttribute(pchar, "Ship.Pos.x")) { return; }
	aref arR, arL;
	makearef(arR, Islands[iI].reload);
	int n = GetAttributesNum(arR);
	int k, iFo;
	int iBest = -1;
	float fBest = 100000000.0;
	float fX, fZ, fD;
	float fBX = 0.0;
	float fBZ = 0.0;
	for (k=0; k<n; k++)
	{
		arL = GetAttributeN(arR, k);
		if (!CheckAttribute(arL, "fort.model")) { continue; }
		if (arL.fort.model == "") { continue; }
		if (!CheckAttribute(arL, "x")) { continue; }
		if (!CheckAttribute(arL, "name")) { continue; }
		iFo = Fort_FindCharacter(sI, "reload", arL.name);
		if (iFo < 0) { continue; }
		fX = stf(arL.x);
		fZ = stf(arL.z);
		fD = (fX - stf(pchar.Ship.Pos.x)) * (fX - stf(pchar.Ship.Pos.x)) + (fZ - stf(pchar.Ship.Pos.z)) * (fZ - stf(pchar.Ship.Pos.z));
		if (fD < fBest) { fBest = fD; iBest = iFo; fBX = fX; fBZ = fZ; }
	}
	if (iBest < 0) { return; }
	ref rFo = &Characters[iBest];
	string sName = "";
	if (CheckAttribute(rFo, "Ship.Name")) { sName = rFo.Ship.Name; }
	int iMax = 0;
	if (CheckAttribute(rFo, "Fort.Cannons.Quantity")) { iMax = sti(rFo.Fort.Cannons.Quantity); }
	int iCan = iMax;
	if (iMax > 0) { iCan = Fort_GetCannonsQuantity(rFo); }
	if (iCan < 0) { iCan = 0; }
	int iHull = 100;
	if (CheckAttribute(rFo, "Ship.HP") && CheckAttribute(rFo, "Fort.HP"))
	{
		if (stf(rFo.Fort.HP) > 0.0) { iHull = makeint(stf(rFo.Ship.HP) / stf(rFo.Fort.HP) * 100.0); }
	}
	if (iHull < 0) { iHull = 0; }
	if (iHull > 100) { iHull = 100; }
	int iCrew = GetCrewQuantity(rFo);
	if (iCrew < 0) { iCrew = 0; }
	if (iCrew > 65000) { iCrew = 65000; }
	string sFace = "";
	if (CheckAttribute(rFo, "FaceId")) { sFace = "interfaces\portraits\256\face_" + rFo.FaceId + ".tga"; }
	int iCh = 0;
	if (CheckAttribute(rFo, "Ship.Cannons.Charge.Type"))
	{
		switch (sti(rFo.Ship.Cannons.Charge.Type))
		{
			case GOOD_GRAPES: iCh = 3; break;
			case GOOD_KNIPPELS: iCh = 2; break;
			case GOOD_BOMBS: iCh = 1; break;
		}
	}
	// s61: the place of the fort is its cannons (the reload point is in the water before it)
	float fBY = 25.0;
	float fRX = 80.0;
	float fRY = 20.0;
	float fRZ = 80.0;
	if (CoopSea_FortBox(sI))
	{
		fBX = stf(CoopFortBox.x);
		fBZ = stf(CoopFortBox.z);
		fBY = stf(CoopFortBox.y);
		fRX = stf(CoopFortBox.rx);
		fRY = stf(CoopFortBox.ry);
		fRZ = stf(CoopFortBox.rz);
	}
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_COOP);
	NMAddByte(iSMsg, CH_NSC_COOP_SPYINFO);
	NMAddWord(iSMsg, CoopSea_Gen());
	NMAddByte(iSMsg, CH_SPY_FORT);
	NMAddString(iSMsg, sName, 48);
	NMAddFloat(iSMsg, fBX);
	NMAddFloat(iSMsg, fBZ);
	NMAddWord(iSMsg, iCan);
	NMAddWord(iSMsg, iMax);
	NMAddWord(iSMsg, iCrew);
	NMAddByte(iSMsg, iHull);
	NMAddString(iSMsg, GetFullName(rFo), 48);
	NMAddString(iSMsg, sFace, 64);
	NMAddByte(iSMsg, GetCharacterSkill(rFo, SKILL_DEFENCE));
	NMAddByte(iSMsg, GetCharacterSkill(rFo, SKILL_CANNONS));
	NMAddByte(iSMsg, GetCharacterSkill(rFo, SKILL_ACCURACY));
	NMAddByte(iSMsg, GetCharacterSkill(rFo, SKILL_SAILING));
	NMAddByte(iSMsg, GetCharacterSkill(rFo, SKILL_REPAIR));
	NMAddByte(iSMsg, GetCharacterSkill(rFo, SKILL_GRAPPLING));
	NMAddByte(iSMsg, iCh);
	NMAddByte(iSMsg, CoopSea_Rel(iBest));
	NMAddFloat(iSMsg, fBY);		// s61
	NMAddFloat(iSMsg, fRX);
	NMAddFloat(iSMsg, fRY);
	NMAddFloat(iSMsg, fRZ);
	for (k=0; k<COOP_MAXCLIENTS; k++)
	{
		if (!CoopSea_InGen(k)) { continue; }
		NetServer_SendMessage(k, iSMsg, false);
	}
	NMDelete(iSMsg);
	if (iCoopSeaLog < 80)
	{
		iCoopSeaLog++;
		Trace("COOP s56: the fort " + rFo.id + " <" + sName + "> at " + fBX + ", " + fBZ + " for the spyglass, cannons " + iCan + "/" + iMax + ", rel " + CoopSea_Rel(iBest));
	}
}

// s59: the sails of the ship of the character iC now: 0 none, 1 half, 2 full (Coop.Sail)
int CoopSea_OwnSailNow(int iC)
{
	ref ch = &Characters[iC];
	float fSl = 1.0;
	if (CheckAttribute(ch, "Ship.SailState")) { fSl = stf(ch.Ship.SailState); }
	if (IsEntity(ch)) { fSl = Ship_GetSailState(ch); }
	if (fSl < 0.25) { return 0; }
	if (fSl < 0.75) { return 1; }
	return 2;
}

// ================================================================================================
// s60: the mines of the coop sea for the players (the barrels of the net game: client\OnLoad.c NetClient_OnShipMineAdd).
// The host drops them as single player (sea_ai\AISeaGoods.c SetMineFree / AISeaGoods_AddGood: the script gives the
// engine Good, Pos.x, Pos.z, CharIndex); a new set of those attributes with the good "powder.." is a new mine. The engine
// eats it on the host (the damage stays single player); the players get the boom when a ship comes into the radius of the
// mines of the net game (server\OnLoad.c NetServer_MinesTick), the dropper only after 10 s.
// CoopSeaM: Key = the last attributes seen, u<k> / x<k> / z<k> / c<k> (the dropper) / b<k> (the time) of the slot k.
// ================================================================================================
#define CH_NSC_SHIP_MINE_ADD	28		// NSC_SHIP_MINE_ADD
#define CH_NSC_SHIP_MINE_DEL	29		// NSC_SHIP_MINE_DEL
#define CH_NSC_SHIP_MINE_BOOM	30		// NSC_SHIP_MINE_BOOM
#define CH_MINE_MAX				32		// NET_MINE_MAX of the client
#define CH_MINE_LIFE_MS			600000	// AISeaGoods.Time 600 of SetMineFree
#define CH_MINE_ARM_MS			10000
#define CH_MINE_TICK_MS			150

object CoopSeaM;
int iCoopMineAt = 0;

string CoopSea_GoodKey()
{
	if (!CheckAttribute(&AISeaGoods, "Good")) { return ""; }
	if (!CheckAttribute(&AISeaGoods, "Pos.x")) { return ""; }
	if (!CheckAttribute(&AISeaGoods, "Pos.z")) { return ""; }
	string sG = AISeaGoods.Good;
	string sX = AISeaGoods.Pos.x;
	string sZ = AISeaGoods.Pos.z;
	string sC = "";
	if (CheckAttribute(&AISeaGoods, "CharIndex")) { sC = AISeaGoods.CharIndex; }
	return sG + "|" + sX + "|" + sZ + "|" + sC;
}

void CoopSea_MinesBegin()
{
	DeleteAttribute(&CoopSeaM, "");
	CoopSeaM.Key = CoopSea_GoodKey();		// what was set before this sea is no new mine
	iCoopMineAt = 0;
}

void CoopSea_MinesFrame(int iNow)
{
	string sK = CoopSea_GoodKey();
	string sWas = "";
	if (CheckAttribute(&CoopSeaM, "Key")) { sWas = CoopSeaM.Key; }
	if (sK != sWas)
	{
		CoopSeaM.Key = sK;
		if (sK != "")
		{
			string sG = AISeaGoods.Good;
			if (findsubstr(sG, "powder", 0) == 0) { CoopSea_MineAdd(iNow); }
		}
	}
	if (iNow - iCoopMineAt < CH_MINE_TICK_MS && iNow >= iCoopMineAt) { return; }
	iCoopMineAt = iNow;
	CoopSea_MinesTick(iNow);
	CoopSea_MinesLate(iNow);
}

void CoopSea_MineAdd(int iNow)
{
	int k;
	int iK = -1;
	for (k=0; k<CH_MINE_MAX; k++)
	{
		if (!CheckAttribute(&CoopSeaM, "u" + k)) { iK = k; break; }
	}
	if (iK < 0) { Trace("COOP s60: no free slot for a mine"); return; }
	int iC = -1;
	if (CheckAttribute(&AISeaGoods, "CharIndex")) { iC = sti(AISeaGoods.CharIndex); }
	string sU = "u" + iK;
	string sX = "x" + iK;
	string sZ = "z" + iK;
	string sC = "c" + iK;
	string sB = "b" + iK;
	CoopSeaM.(sU) = 1;
	CoopSeaM.(sX) = stf(AISeaGoods.Pos.x);
	CoopSeaM.(sZ) = stf(AISeaGoods.Pos.z);
	CoopSeaM.(sC) = iC;
	CoopSeaM.(sB) = iNow;
	CoopSea_MineMsg(CH_NSC_SHIP_MINE_ADD, iK, -1);
	Trace("COOP s60: a mine in slot " + iK + " from the character " + iC + " at " + CoopSeaM.(sX) + ", " + CoopSeaM.(sZ));
}

int CoopSea_MineOwner(int iC)
{
	if (iC < 0) { return CH_SHIP_NOKILLER; }
	int j = CoopSea_SlotOf(iC);
	if (j < 0) { return CH_SHIP_NOKILLER; }
	return CH_HOST_ID + j;
}

// wID < 0: to every player at this sea
void CoopSea_MineMsg(int iCode, int iK, int wID)
{
	string sX = "x" + iK;
	string sZ = "z" + iK;
	string sC = "c" + iK;
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_SHIP);
	NMAddByte(iSMsg, iCode);
	NMAddByte(iSMsg, iK);
	NMAddFloat(iSMsg, stf(CoopSeaM.(sX)));
	NMAddFloat(iSMsg, stf(CoopSeaM.(sZ)));
	NMAddClientID(iSMsg, CoopSea_MineOwner(sti(CoopSeaM.(sC))));
	if (wID >= 0)
	{
		NetServer_SendMessage(wID, iSMsg, true);
	}
	else
	{
		for (int i=0; i<COOP_MAXCLIENTS; i++)
		{
			if (!CoopSea_InGen(i)) { continue; }
			NetServer_SendMessage(i, iSMsg, true);
		}
	}
	NMDelete(iSMsg);
}

void CoopSea_MineFree(int iK)
{
	string sU = "u" + iK;
	DeleteAttribute(&CoopSeaM, sU);
}

void CoopSea_MinesTick(int iNow)
{
	int k, i, iChr;
	float fR, dx, dz;
	string sU, sX, sZ, sC, sB;
	ref ch;
	for (k=0; k<CH_MINE_MAX; k++)
	{
		sU = "u" + k;
		if (!CheckAttribute(&CoopSeaM, sU)) { continue; }
		sX = "x" + k;
		sZ = "z" + k;
		sC = "c" + k;
		sB = "b" + k;
		if (iNow - sti(CoopSeaM.(sB)) > CH_MINE_LIFE_MS || iNow < sti(CoopSeaM.(sB)))
		{
			CoopSea_MineMsg(CH_NSC_SHIP_MINE_DEL, k, -1);
			CoopSea_MineFree(k);
			continue;
		}
		for (i=0; i<iNumShips; i++)
		{
			iChr = Ships[i];
			if (iChr < 0) { continue; }
			if (iChr == sti(CoopSeaM.(sC)) && iNow - sti(CoopSeaM.(sB)) < CH_MINE_ARM_MS) { continue; }
			if (CoopSea_Sunk(iChr)) { continue; }
			makeref(ch, Characters[iChr]);
			if (LAi_IsDead(ch)) { continue; }
			if (!CheckAttribute(ch, "Ship.Pos.x")) { continue; }
			fR = 8.0 + (7.0 - GetCharacterShipClass(ch)) * 3.0;
			dx = stf(ch.Ship.Pos.x) - stf(CoopSeaM.(sX));
			dz = stf(ch.Ship.Pos.z) - stf(CoopSeaM.(sZ));
			if (dx * dx + dz * dz > fR * fR) { continue; }
			CoopSea_MineMsg(CH_NSC_SHIP_MINE_BOOM, k, -1);
			CoopSea_MineFree(k);
			Trace("COOP s60: the mine of slot " + k + " goes off at " + ch.id);
			break;
		}
	}
}

// a player who came to this sea gets its mines when his sea is made
void CoopSea_MinesLate(int iNow)
{
	int i, k;
	for (i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CheckAttribute(&NSClients[i], "Coop.MineAt")) { continue; }
		if (!CoopSea_InGen(i)) { DeleteAttribute(&NSClients[i], "Coop.MineAt"); continue; }
		if (iNow < sti(NSClients[i].Coop.MineAt)) { continue; }
		DeleteAttribute(&NSClients[i], "Coop.MineAt");
		for (k=0; k<CH_MINE_MAX; k++)
		{
			if (!CheckAttribute(&CoopSeaM, "u" + k)) { continue; }
			CoopSea_MineMsg(CH_NSC_SHIP_MINE_ADD, k, i);
		}
	}
}

// ================================================================================================
// s61: the ships of the coop officers are sailed by their players only (ship.dll p65: CoopHelm / CoopSail, the AI can not set
// the helm or the sails of such a ship). At the start of the sea a ship of a coop officer waits CH_SEA_HOLD_MS for its player
// (no helm, no sails); a ship with no player after that, or whose player has gone, is given back to the AI (a companion).
// ================================================================================================
#define CH_NSC_COOP_SEAREL		29		// word gen, byte slot, byte rel (CoopSea_Rel)
#define CH_SEA_HOLD_MS			30000

void CoopSea_HoldBegin()
{
	int i, iC;
	int n = 0;
	ref ch;
	CoopSeaH.HoldTill = Net_GetTickCount() + CH_SEA_HOLD_MS;
	for (i=0; i<iNumShips; i++)
	{
		iC = Ships[i];
		if (iC < 0) { continue; }
		if (iC == sti(pchar.index)) { continue; }
		makeref(ch, Characters[iC]);
		if (!CheckAttribute(ch, "CoopOfficer")) { continue; }
		if (!IsCompanion(ch)) { continue; }
		ch.CoopHelm = 0;
		ch.CoopSail = 0.0;
		n++;
	}
	if (n > 0) { Trace("COOP s61: " + n + " ships of the coop officers wait for their players"); }
}

void CoopSea_HoldRelease(ref ch, string sWhy)
{
	DeleteAttribute(ch, "CoopHelm");
	DeleteAttribute(ch, "CoopSail");
	CoopSea_ChgUnfix(ch);		// s66
	if (bSeaActive) { if (CheckAttribute(ch, "index")) { Ship_SetTaskDefend(0, sti(ch.index), sti(pchar.index)); } }
	Trace("COOP s61: the ship of " + ch.id + " is an AI ship again (" + sWhy + ")");
}

void CoopSea_HoldFrame(int iNow)
{
	int i, k, iC;
	bool bOwn;
	ref ch;
	int iTill = 0;
	if (CheckAttribute(&CoopSeaH, "HoldTill")) { iTill = sti(CoopSeaH.HoldTill); }
	for (i=0; i<iNumShips; i++)
	{
		iC = Ships[i];
		if (iC < 0) { continue; }
		makeref(ch, Characters[iC]);
		if (!CheckAttribute(ch, "CoopHelm")) { continue; }
		bOwn = false;
		for (k=0; k<COOP_MAXCLIENTS; k++)
		{
			if (!CoopSea_InGen(k)) { continue; }
			if (CoopSea_OwnChr(k) == iC) { bOwn = true; break; }
		}
		if (bOwn) { CoopSea_ChgFix(ch); continue; }		// s66
		if (iNow < iTill) { ch.CoopHelm = 0; continue; }
		CoopSea_HoldRelease(ch, "no player");
	}
}

// the end of the sea: no ship keeps the attributes (the companions of the host, the ships of this sea)
void CoopSea_HoldEnd()
{
	int i, iC;
	ref ch;
	for (i=0; i<COMPANION_MAX; i++)
	{
		iC = GetCompanionIndex(pchar, i);
		if (iC < 0) { continue; }
		makeref(ch, Characters[iC]);
		DeleteAttribute(ch, "CoopHelm");
		DeleteAttribute(ch, "CoopSail");
		CoopSea_ChgUnfix(ch);		// s66
	}
	for (i=0; i<iNumShips; i++)
	{
		iC = Ships[i];
		if (iC < 0) { continue; }
		makeref(ch, Characters[iC]);
		DeleteAttribute(ch, "CoopHelm");
		DeleteAttribute(ch, "CoopSail");
		CoopSea_ChgUnfix(ch);		// s66
	}
	DeleteAttribute(&CoopSeaH, "HoldTill");
}

// the host sails to (the menu "sail to"): the ships of the players go with him (AI_MESSAGE_SAIL_2_* moves the ships of his group,
// not the ones with the task drift / move)
void CoopSea_OwnSailTo()
{
	if (!CoopSea_IsOn()) { return; }
	int i, iC;
	for (i=0; i<iNumShips; i++)
	{
		iC = Ships[i];
		if (iC < 0) { continue; }
		if (!CheckAttribute(&Characters[iC], "CoopHelm")) { continue; }
		Ship_SetTaskDefend(0, iC, sti(pchar.index));
		Trace("COOP s61: the ship of " + Characters[iC].id + " sails to with the host");
	}
}

// ------------------------------------------------------------------------------------------------ the relations that change
void CoopSea_RelScan()
{
	int j, iChr, iRel;
	string sR;
	for (j=1; j<CH_SEA_SLOTS; j++)
	{
		iChr = CoopSea_Chr(j);
		sR = "r" + j;
		if (iChr < 0) { DeleteAttribute(&CoopSeaS, sR); continue; }
		iRel = CoopSea_Rel(iChr);
		if (!CheckAttribute(&CoopSeaS, sR)) { CoopSeaS.(sR) = iRel; continue; }
		if (sti(CoopSeaS.(sR)) == iRel) { continue; }
		CoopSeaS.(sR) = iRel;
		CoopSea_RelMsg(j, iRel);
	}
}

void CoopSea_RelMsg(int j, int iRel)
{
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_COOP);
	NMAddByte(iSMsg, CH_NSC_COOP_SEAREL);
	NMAddWord(iSMsg, CoopSea_Gen());
	NMAddByte(iSMsg, CH_HOST_ID + j);
	NMAddByte(iSMsg, iRel);
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopSea_InGen(i)) { continue; }
		NetServer_SendMessage(i, iSMsg, true);
	}
	NMDelete(iSMsg);
	Trace("COOP s61: the relation of the sea slot " + (CH_HOST_ID + j) + " is " + iRel + " now");
}

// ------------------------------------------------------------------------------------------------ the forts of single player
// the middle and the half sizes of the cannons of the fort model of the island (Versions\_tools\fort_cannons.py: the labels of
// <island>_fort1_locators.gm; ry = the top of the cannons over the middle)
object CoopFortBox;

void CoopSea_FB(float x, float y, float z, float rx, float ry, float rz)
{
	CoopFortBox.x = x;
	CoopFortBox.y = y;
	CoopFortBox.z = z;
	CoopFortBox.rx = rx;
	CoopFortBox.ry = ry;
	CoopFortBox.rz = rz;
}

bool CoopSea_FortBox(string sI)
{
	switch (sI)
	{
		case "Barbados":	CoopSea_FB(-908.6, 24.2, -1640.0, 35.8, 13.6, 39.1); return true; break;
		case "Jamaica":	CoopSea_FB(2260.2, 48.0, -1450.1, 476.2, 35.7, 716.9); return true; break;
		case "PuertoRico":	CoopSea_FB(1536.2, 78.7, 1371.7, 78.4, 51.4, 69.9); return true; break;
		case "Cuba1":	CoopSea_FB(905.8, 34.9, -820.0, 64.7, 23.0, 66.9); return true; break;
		case "Cuba2":	CoopSea_FB(-610.5, 30.3, 740.5, 35.4, 15.6, 41.7); return true; break;
		case "Curacao":	CoopSea_FB(806.0, 70.7, -1828.2, 89.1, 37.1, 116.3); return true; break;
		case "Tortuga":	CoopSea_FB(905.7, 57.4, -1220.6, 63.5, 10.7, 33.9); return true; break;
		case "SentMartin":	CoopSea_FB(-975.3, 47.9, -979.4, 78.3, 26.1, 294.3); return true; break;
		case "Trinidad":	CoopSea_FB(-2530.7, 61.5, -2063.9, 170.2, 32.4, 85.1); return true; break;
		case "Nevis":	CoopSea_FB(-1067.2, 30.7, -645.8, 59.9, 9.7, 37.2); return true; break;
		case "Antigua":	CoopSea_FB(-1630.5, 71.9, 996.8, 159.6, 25.7, 88.3); return true; break;
		case "Guadeloupe":	CoopSea_FB(-2612.7, 71.6, -2435.2, 142.0, 38.9, 123.1); return true; break;
		case "Martinique":	CoopSea_FB(-305.9, 68.9, -282.8, 58.3, 34.9, 193.8); return true; break;
		case "Hispaniola1":	CoopSea_FB(-1275.4, 64.3, -2967.4, 111.4, 32.7, 120.8); return true; break;
		case "Hispaniola2":	CoopSea_FB(1595.9, 56.6, -1674.8, 80.5, 23.8, 80.8); return true; break;
		case "PortoBello":	CoopSea_FB(692.4, 66.9, -379.5, 117.4, 18.8, 40.6); return true; break;
		case "Cartahena":	CoopSea_FB(-7.6, 43.6, -517.9, 49.8, 3.9, 30.5); return true; break;
		case "Maracaibo":	CoopSea_FB(-819.4, 54.3, -700.2, 53.1, 18.7, 104.5); return true; break;
		case "Caracas":	CoopSea_FB(77.0, 42.2, 523.8, 82.3, 24.2, 82.9); return true; break;
		case "Cumana":	CoopSea_FB(-1278.3, 53.3, 1031.7, 36.1, 14.7, 42.4); return true; break;
		case "SantaCatalina":	CoopSea_FB(38.6, 36.2, -57.3, 60.9, 24.2, 90.5); return true; break;
		case "Beliz":	CoopSea_FB(-1710.4, 49.6, -2240.2, 37.7, 14.7, 43.0); return true; break;
	}
	return false;
}

// ================================================================================================
// s62: the own ship of a coop officer: the active perks of single player (battle_interface\BattleInterface.c BI_LaunchCommand
// for a ship of the squadron: ActivateCharacterPerk + Ship_Turn180 / ActivateSpecRepair), the boarding from his ship (the
// rules of sea_ai\AIShip.c Ship_CheckMainCharacter; the boarding of the host starts: Sea_AbordageLoad), the weather of the sea
// of the host for the players (NSC_COOP_SEAWHR), the hits of the fort for them (NC_BALL NSC_BALL_HIT_FORT)
// ================================================================================================
#define CH_NSC_COOP_SEAWHR		30
#define CH_NSC_SHIP_BOARD_STATE	20
#define CH_NSC_BALL_HIT_FORT	6
int iCoopPerkLog = 0;
int iCoopBoardLog = 0;
int iCoopFortHitLog = 0;

string CoopSea_PerkName(int iP)
{
	if (iP == 0) { return "ImmediateReload"; }
	if (iP == 1) { return "Turn180"; }
	if (iP == 2) { return "LightRepair"; }
	if (iP == 3) { return "InstantRepair"; }
	if (iP == 4) { return "Brander"; }		// s63
	return "";
}

// as the menu of single player shows them (BI_SetPossibleCommands); the officer has the perks of his profile (CoopHost.c)
bool CoopSea_PerkCan(ref ch, int iP)
{
	string sP = CoopSea_PerkName(iP);
	if (sP == "") { return false; }
	if (iP == 4)		// s63: the brander (net\coop\CoopHostSea.c CoopEsc_OffBrander)
	{
		if (!CoopEsc_HasPerk(ch, "Brander")) { return false; }
		return CoopEsc_Free(ch);
	}
	if (!CheckAttribute(ch, "perks.list." + sP)) { return false; }
	if (!CheckAttribute(ch, "Ship.HP")) { return false; }
	if (iP == 3) { return CheckInstantRepairCondition(ch); }
	if (CheckOfficersPerk(ch, sP)) { return false; }
	if (!GetOfficersPerkUsing(ch, sP)) { return false; }
	if (iP == 2)
	{
		if (GetHullPercent(ch) >= 10.0 && GetSailPercent(ch) >= 10.0) { return false; }
	}
	return true;
}

// the bits 1 ImmediateReload, 2 Turn180, 4 LightRepair, 8 InstantRepair (NET_APERK_* of the net game); the ship of the host: none
int CoopSea_PerkFlags(int iC)
{
	if (iC < 0) { return 0; }
	if (iC == sti(pchar.index)) { return 0; }
	ref ch = &Characters[iC];
	int iFlg = 0;
	if (CoopSea_PerkCan(ch, 0)) { iFlg = iFlg + 1; }
	if (CoopSea_PerkCan(ch, 1)) { iFlg = iFlg + 2; }
	if (CoopSea_PerkCan(ch, 2)) { iFlg = iFlg + 4; }
	if (CoopSea_PerkCan(ch, 3)) { iFlg = iFlg + 8; }
	if (CoopSea_PerkCan(ch, 4)) { iFlg = iFlg + 16; }		// s63: the brander
	return iFlg;
}

void CoopSea_OwnPerk(int wID, int iC, int iP)
{
	if (!CoopSea_IsOn()) { return; }
	if (!bSeaActive || bAbordageStarted) { return; }
	ref ch = &Characters[iC];
	string sP = CoopSea_PerkName(iP);
	if (!CoopSea_PerkCan(ch, iP))
	{
		if (iCoopPerkLog < 40) { iCoopPerkLog++; Trace("COOP s62: the perk " + iP + " <" + sP + "> of the ship of " + ch.id + " can not be used now"); }
		return;
	}
	if (iP == 4) { CoopEsc_OffBrander(wID); return; }		// s63: the second order within 30 s blows the ship up
	ActivateCharacterPerk(ch, sP);
	CoopSea_PerkSay(wID, sP);		// s63
	if (iP == 1) { Ship_Turn180(ch); }
	if (iP == 2) { ActivateSpecRepair(ch, 0); }
	if (iP == 3) { ActivateSpecRepair(ch, 1); }
	if (iCoopPerkLog < 40) { iCoopPerkLog++; Trace("COOP s62: the officer " + wID + " uses the perk <" + sP + "> of his ship " + ch.id); }
}

// the enemy ship his own ship can board now (sea_ai\AIShip.c Ship_CheckMainCharacter for the ship of the player), -1 none
int CoopSea_BoardFind(int iC)
{
	if (iC < 0) { return -1; }
	if (!bSeaActive || bAbordageStarted || bSeaReloadStarted) { return -1; }
	ref ch = &Characters[iC];
	if (!CheckAttribute(ch, "Ship.Pos.x") || !CheckAttribute(ch, "Ship.BoxSize.x") || !CheckAttribute(ch, "Ship.Ang.y")) { return -1; }
	float fGr = 0.0;
	if (CheckAttribute(ch, "TmpSkill.Grappling")) { fGr = stf(ch.TmpSkill.Grappling); }
	float fPerk = 1.0;
	if (CheckAttribute(ch, "TmpPerks.LongRangeGrappling") && CheckAttribute(ch, "TmpPerks.GrapplingProfessional")) { fPerk = Ship_CalcGrapplingPerk(ch); }
	bool bPro = false;
	if (CheckAttribute(ch, "TmpPerks.GrapplingProfessional")) { bPro = sti(ch.TmpPerks.GrapplingProfessional); }
	float fMaxD = Ship_CalcMaxAbordageDistance(fGr, fPerk);
	float fMaxA = Ship_CalcMaxAbordageAngle(fGr);
	float fMaxS = Ship_CalcMaxAbordageSpeed(fGr);
	float fX = stf(ch.Ship.Pos.x);
	float fZ = stf(ch.Ship.Pos.z);
	float fAy = stf(ch.Ship.Ang.y);
	float fV = 0.0;
	if (CheckAttribute(ch, "Ship.Speed.z")) { fV = stf(ch.Ship.Speed.z); }
	float fVX = fV * sin(fAy);
	float fVZ = fV * cos(fAy);
	float fBox = stf(ch.Ship.BoxSize.x) / 2.0;
	int iBest = -1;
	float fBest = 100000.0;
	int j, iT;
	ref rT;
	float fTX, fTZ, fD, fTAy, fTV, fRX, fRZ, fRel, fAng, fAD;
	bool bAngOk;
	for (j=0; j<CH_SEA_SLOTS; j++)
	{
		iT = CoopSea_Chr(j);
		if (iT < 0) { continue; }
		if (iT == iC) { continue; }
		if (iT == sti(pchar.index)) { continue; }
		rT = &Characters[iT];
		if (LAi_IsDead(rT)) { continue; }
		if (CoopSea_Sunk(iT)) { continue; }
		if (CoopSea_Rel(iT) != 1) { continue; }
		if (!Character_IsAbordageEnable(rT)) { continue; }
		if (!CheckAttribute(rT, "Ship.Pos.x") || !CheckAttribute(rT, "Ship.BoxSize.x") || !CheckAttribute(rT, "Ship.Ang.y")) { continue; }
		fTX = stf(rT.Ship.Pos.x) - fX;
		fTZ = stf(rT.Ship.Pos.z) - fZ;
		fD = sqrt(fTX * fTX + fTZ * fTZ);
		if (fD >= fBest) { continue; }
		fAD = fD - stf(rT.Ship.BoxSize.x) / 2.0 - fBox;
		if (fAD >= fMaxD) { continue; }
		fTAy = stf(rT.Ship.Ang.y);
		fTV = 0.0;
		if (CheckAttribute(rT, "Ship.Speed.z")) { fTV = stf(rT.Ship.Speed.z); }
		fRX = fVX - fTV * sin(fTAy);
		fRZ = fVZ - fTV * cos(fTAy);
		fRel = sqrt(fRX * fRX + fRZ * fRZ);
		fAng = cos(fAy - fTAy);
		bAngOk = false;
		if (CoopSea_BAbs(fAng) > fMaxA && fRel < fMaxS) { bAngOk = true; }
		if (!bPro && !bAngOk) { continue; }
		iBest = iT;
		fBest = fD;
	}
	return iBest;
}

// NSC_SHIP_BOARD_STATE of the net game (client\OnShip.c NetClient_OnShipBoardState: the action "Board" and the command)
void CoopSea_BoardSend(int wID, int iT)
{
	int iWas = -1;
	if (CheckAttribute(&NSClients[wID], "Coop.BoardT")) { iWas = sti(NSClients[wID].Coop.BoardT); }
	if (iWas == iT) { return; }
	NSClients[wID].Coop.BoardT = iT;
	int j = -1;
	if (iT >= 0) { j = CoopSea_SlotOf(iT); }
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_SHIP);
	NMAddByte(iSMsg, CH_NSC_SHIP_BOARD_STATE);
	if (j >= 0)
	{
		NMAddByte(iSMsg, 1);
		NMAddClientID(iSMsg, CH_HOST_ID + j);
	}
	else
	{
		NMAddByte(iSMsg, 0);
		NMAddClientID(iSMsg, CH_HOST_ID);
	}
	NetServer_SendMessage(wID, iSMsg, true);
	NMDelete(iSMsg);
	if (iCoopBoardLog < 40) { iCoopBoardLog++; Trace("COOP s62: the ship of the officer " + wID + " can board the character " + iT + " (slot " + j + ")"); }
}

// the boarding asked by the player from his ship: the boarding of the host (single player: his crew, the deck, the cabin)
void CoopSea_OwnBoard(int wID, int iC, int wT)
{
	if (!CoopSea_IsOn()) { return; }
	int iT = CoopSea_BoardFind(iC);
	if (iT < 0)
	{
		if (iCoopBoardLog < 40) { iCoopBoardLog++; Trace("COOP s62: the officer " + wID + " asks the boarding of " + wT + ": no ship in reach now"); }
		return;
	}
	if (sti(InterfaceStates.Launched))
	{
		if (iCoopBoardLog < 40) { iCoopBoardLog++; Trace("COOP s62: the boarding of the officer " + wID + " waits: an interface of the host is open"); }
		Log_SetStringToLog(NSClients[wID].NickName + ": абордаж!");
		return;
	}
	Trace("COOP s62: the officer " + wID + " boards " + Characters[iT].id + " from his ship " + Characters[iC].id + ": the boarding of the host");
	Log_SetStringToLog(NSClients[wID].NickName + ": абордаж!");
	iAbordageShipEnemyCharacter = iT;
	Sea_AbordageLoad(SHIP_ABORDAGE, true);
}

// the weather and the waves of the sea of the host (client: NetClient_CoopSeaWhr)
float CoopSea_SeaF(string sA)
{
	if (!CheckAttribute(&Sea, "Sea2." + sA)) { return -1.0; }
	return stf(Sea.Sea2.(sA));
}

string CoopSea_SeaS(string sA)
{
	if (!CheckAttribute(&Sea, "Sea2." + sA)) { return ""; }
	string s = Sea.Sea2.(sA);
	return s;
}

void CoopSea_WhrMsg(int wID)
{
	string sW = "";
	if (iCurWeatherNum >= 0 && iCurWeatherNum < iTotalNumWeathers)
	{
		if (CheckAttribute(&Weathers[iCurWeatherNum], "id")) { sW = Weathers[iCurWeatherNum].id; }
	}
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_COOP);
	NMAddByte(iSMsg, CH_NSC_COOP_SEAWHR);
	NMAddWord(iSMsg, CoopSea_Gen());
	NMAddString(iSMsg, sW, 24);
	NMAddFloat(iSMsg, CoopSea_MaxH());
	NMAddFloat(iSMsg, CoopSea_SeaF("Amp1"));
	NMAddFloat(iSMsg, CoopSea_SeaF("AnimSpeed1"));
	NMAddFloat(iSMsg, CoopSea_SeaF("Scale1"));
	NMAddFloat(iSMsg, CoopSea_SeaF("Amp2"));
	NMAddFloat(iSMsg, CoopSea_SeaF("AnimSpeed2"));
	NMAddFloat(iSMsg, CoopSea_SeaF("Scale2"));
	NMAddFloat(iSMsg, CoopSea_SeaF("PosShift"));
	NMAddFloat(iSMsg, CoopSea_SeaF("BumpScale"));
	NMAddString(iSMsg, CoopSea_SeaS("MoveSpeed1"), 32);
	NMAddString(iSMsg, CoopSea_SeaS("MoveSpeed2"), 32);
	NetServer_SendMessage(wID, iSMsg, false);
	NMDelete(iSMsg);
}

// a ball has hit the fort (sea_ai\AIBalls.c Ball_FortHit; the damage stays single player: AIFort, Fort_CannonDamage)
void CoopSea_OnFortHit()
{
	int iChr = GetEventData();
	float x = GetEventData();
	float y = GetEventData();
	float z = GetEventData();
	if (!CoopSea_IsOn()) { return; }
	if (iCoopFortHitLog < 30)
	{
		iCoopFortHitLog++;
		Trace("COOP s62: a ball of " + iChr + " has hit the fort at " + x + ", " + y + ", " + z);
	}
	CoopSea_FortAggroHit(iChr, x, z);		// s64
	int k = CoopSea_BallOf(iChr);
	if (k < 0) { return; }
	string sK = "b" + k;
	int iSilent = 0;
	if (iChr >= 0) { if (CheckAttribute(&Characters[iChr], "Fort.Mode")) { iSilent = 1; } }		// the balls of the fort itself
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_BALL);
	NMAddByte(iSMsg, CH_NSC_BALL_HIT_FORT);
	NMAddWord(iSMsg, sti(CoopSeaBl.(sK).id));
	NMAddFloat(iSMsg, x);
	NMAddFloat(iSMsg, y);
	NMAddFloat(iSMsg, z);
	NMAddByte(iSMsg, iSilent);
	CoopSea_BallSend(iSMsg);
	NMDelete(iSMsg);
	DeleteAttribute(&CoopSeaBl, sK);
}

// ================================================================================================
// s63: the officer of a player whose ship sank with no boat to a ship of the squadron: single player kills the captain
// (ShipDead puts his hit points to 0) and the day on the map (scripts\utils.c EmptyAllFantomCharacter) made him an empty
// character ("officer 0": an empty F2, no body of the player on land). He lives on as a passenger with no ship.
// ================================================================================================
void CoopSea_OffSunk()
{
	int iX = GetEventData();
	int wX = GetEventData();
	ref rX;
	makeref(rX, Characters[iX]);
	if (!CheckAttribute(rX, "CoopOfficer")) { return; }
	if (IsCompanion(rX)) { RemoveCharacterCompanion(pchar, rX); }
	if (!CoopHost_IsPassenger(iX)) { AddPassenger(pchar, rX, false); }
	LAi_SetCurHP(rX, LAi_GetCharacterMaxHP(rX));
	string sXA = "y" + iX;
	CoopEscP.(sXA) = 1;		// CoopEsc_Flush: no ship when the sea is over
	Trace("COOP s63: the ship of " + rX.id + " has sunk: the officer lives on as a passenger of the host");
	CoopEsc_Say(wX, "Ваш корабль потоплен. Офицер спасён и теперь пассажир на корабле хоста.");
}

// the messages of an active perk as the net game gives them (NetSection.txt Net_PerkOn / Net_PerkOff / Net_PerkReady): the
// times of single player (interface\perks\perks_init.c TimeDuration / TimeDelay, seconds from the start)
void CoopSea_PerkSay(int wID, string sP)
{
	int iDur = 0;
	int iDel = 0;
	if (CheckAttribute(&ChrPerksList, "list." + sP + ".TimeDuration")) { iDur = sti(ChrPerksList.list.(sP).TimeDuration); }
	if (CheckAttribute(&ChrPerksList, "list." + sP + ".TimeDelay")) { iDel = sti(ChrPerksList.list.(sP).TimeDelay); }
	string sN = GetConvertStr(sP, "AbilityDescribe.txt");
	if (iDur > 0)
	{
		CoopEsc_Say(wID, sN + ": перк активирован на " + iDur + " сек.");
		PostEvent("CoopSea_PerkNote", iDur * 1000, "lsl", wID, sP, 0);
	}
	else { CoopEsc_Say(wID, sN + ": перк активирован."); }
	if (iDel > iDur) { PostEvent("CoopSea_PerkNote", iDel * 1000, "lsl", wID, sP, 1); }
}

void CoopSea_PerkNote()
{
	int wID = GetEventData();
	string sP = GetEventData();
	int iKind = GetEventData();
	if (!CoopLand_IsMember(wID)) { return; }
	string sN = GetConvertStr(sP, "AbilityDescribe.txt");
	if (iKind == 0) { CoopEsc_Say(wID, sN + ": действие перка закончилось."); }
	else { CoopEsc_Say(wID, sN + ": перк снова доступен."); }
}

// the borts with cannons: 1 left, 2 right, 4 front, 8 back
int CoopSea_BortMask(ref ch)
{
	int iM = 0;
	if (CoopSea_BortCannons(ch, "cannonl") > 0) { iM = iM + 1; }
	if (CoopSea_BortCannons(ch, "cannonr") > 0) { iM = iM + 2; }
	if (CoopSea_BortCannons(ch, "cannonf") > 0) { iM = iM + 4; }
	if (CoopSea_BortCannons(ch, "cannonb") > 0) { iM = iM + 8; }
	return iM;
}

// ------------------------------------------------------------------------------------------------
// s64: a ball of a player hits a fort: the fort and its nation turn hostile to the squadron as at the aimed shot of the host in
// single player (the engine posts SHIP_FIRE_ACTION for the fort in the crosshair: sea_ai\AIShip.c Ship_FireAction, the pirate
// flag, Group_SetEnemyToCharacter, NationUpdate). A player = his own ship, or the cannons of the host fired by him (15 s)
// ------------------------------------------------------------------------------------------------
#define CH_FORT_NORMAL			0
object CoopSeaCF;		// the tick of the last shot of a player per ship: c<index>

void CoopSea_CliShot(int iChr)
{
	string sC = "c" + iChr;
	CoopSeaCF.(sC) = Net_GetTickCount();
}

void CoopSea_FortAggroHit(int iChr, float x, float z)
{
	if (iChr < 0 || iChr >= TOTAL_CHARACTERS) { return; }
	bool bCli = false;
	if (CheckAttribute(&Characters[iChr], "CoopOfficer")) { bCli = true; }
	string sC = "c" + iChr;
	if (CheckAttribute(&CoopSeaCF, sC))
	{
		int iAgo = Net_GetTickCount() - sti(CoopSeaCF.(sC));
		if (iAgo >= 0 && iAgo < 15000) { bCli = true; }
	}
	if (!bCli) { return; }
	int iFo = CoopSea_FortAt(x, z);
	if (iFo < 0) { return; }
	ref rF;
	makeref(rF, Characters[iFo]);
	if (CheckAttribute(rF, "Fort.Mode")) { if (sti(rF.Fort.Mode) != CH_FORT_NORMAL) { return; } }
	int iRelF = SeaAI_GetRelation(iFo, nMainCharacterIndex);
	if (iRelF == RELATION_ENEMY) { return; }
	Event(SHIP_FIRE_ACTION, "aal", rF, rF, iRelF);
	Trace("COOP s64: a ball of a player (" + Characters[iChr].id + ") hit the fort " + rF.id + ": the fort and its nation are hostile");
	string sFN = "";
	if (CheckAttribute(rF, "Ship.Name")) { sFN = " '" + rF.Ship.Name + "'"; }
	CoopEsc_SayAll("Форт" + sFN + " обстрелян игроком: форт и корабли его нации теперь враги");
}

// the fort character nearest to a point of the sea of the host (500 m), -1 = none
int CoopSea_FortAt(float fPX, float fPZ)
{
	string sI = CoopSea_Island();
	if (sI == "") { return -1; }
	int iI = FindIsland(sI);
	if (iI < 0) { return -1; }
	aref arR, arL;
	makearef(arR, Islands[iI].reload);
	int n = GetAttributesNum(arR);
	int iBest = -1;
	float fBest = 250000.0;
	float fX, fZ, fD;
	int iFo;
	for (int k=0; k<n; k++)
	{
		arL = GetAttributeN(arR, k);
		if (!CheckAttribute(arL, "fort.model")) { continue; }
		if (arL.fort.model == "") { continue; }
		if (!CheckAttribute(arL, "x")) { continue; }
		if (!CheckAttribute(arL, "name")) { continue; }
		iFo = Fort_FindCharacter(sI, "reload", arL.name);
		if (iFo < 0) { continue; }
		fX = stf(arL.x);
		fZ = stf(arL.z);
		fD = (fX - fPX) * (fX - fPX) + (fZ - fPZ) * (fZ - fPZ);
		if (fD < fBest) { fBest = fD; iBest = iFo; }
	}
	return iBest;
}

// ------------------------------------------------------------------------------------------------
// s64: the immortality of the admin covers the own ship of the player at sea (single player: no hull / crew damage to the ship
// of an immortal captain, sea_ai\AIShip.c Ship_ApplyHullHitpoints)
// ------------------------------------------------------------------------------------------------
object CoopSeaGodL;		// the officers made immortal here: c<index>

void CoopSea_GodTick()
{
	int w, iG, k;
	string sG;
	for (w=0; w<COOP_MAXCLIENTS; w++)
	{
		iG = CoopLand_OffChr(w);
		if (iG < 0) { continue; }
		if (iG == sti(pchar.index)) { continue; }
		if (!CoopLand_IsGod(w)) { continue; }
		sG = "c" + iG;
		if (!CheckAttribute(&CoopSeaGodL, sG))
		{
			CoopSeaGodL.(sG) = 1;
			Characters[iG].CoopGodImm = 1;
			Trace("COOP s64: the immortality of the admin covers the ship of " + Characters[iG].id);
		}
		if (!LAi_IsImmortal(&Characters[iG])) { LAi_SetImmortal(&Characters[iG], true); }
	}
	aref arGL;
	makearef(arGL, CoopSeaGodL);
	int nGL = GetAttributesNum(arGL);
	for (k=nGL-1; k>=0; k--)
	{
		sG = GetAttributeName(GetAttributeN(arGL, k));
		iG = sti(strcut(sG, 1, strlen(sG) - 1));
		bool bStill = false;
		for (w=0; w<COOP_MAXCLIENTS; w++)
		{
			if (CoopLand_OffChr(w) != iG) { continue; }
			if (CoopLand_IsGod(w)) { bStill = true; }
		}
		if (bStill) { continue; }
		DeleteAttribute(&CoopSeaGodL, sG);
		if (iG < 0 || iG >= TOTAL_CHARACTERS) { continue; }
		DeleteAttribute(&Characters[iG], "CoopGodImm");
		if (!CheckAttribute(&Characters[iG], "CoopImm")) { LAi_SetImmortal(&Characters[iG], false); }
		Trace("COOP s64: the immortality of the admin is off for the ship of " + Characters[iG].id);
	}
}

// s64: the weather and the waves again 0.7, 1.7, 2.7 s after the sea of a player was made (CoopSea_SendStart)
void CoopSea_WhrFrame(int iNow)
{
	for (int w=0; w<COOP_MAXCLIENTS; w++)
	{
		if (!CoopSea_InGen(w)) { continue; }
		if (!CheckAttribute(&NSClients[w], "Coop.WhrN")) { continue; }
		int iWN = sti(NSClients[w].Coop.WhrN);
		if (iWN <= 0) { continue; }
		if (iNow < sti(NSClients[w].Coop.WhrAt)) { continue; }
		NSClients[w].Coop.WhrN = iWN - 1;
		NSClients[w].Coop.WhrAt = iNow + 1000;
		CoopSea_WhrMsg(w);
	}
}

// ------------------------------------------------------------------------------------------------
// s64: an NPC boards the own ship of a player: the boarding of the host starts (single player boards only the ship of the
// main hero: sea_ai\AIShip.c, the companions were shot down). The coop land takes the players to the deck with the host (s50t),
// then the cabin and the prize menu of the host. The rule of single player: the task abordage, the reach of the grappling and
// more crew (x1.2), else the NPC attacks
// ------------------------------------------------------------------------------------------------
void CoopSea_NpcBoard()
{
	if (bAbordageStarted) { return; }
	if (CheckAttribute(pchar, "abordage_active_count")) { return; }
	if (CheckAttribute(pchar, "abordage_active")) { return; }
	int w, i, iO, iN, iCrO;
	ref rO, rN;
	float fBX, fBZ, fBD, fBMax, fBR;
	for (w=0; w<COOP_MAXCLIENTS; w++)
	{
		iO = CoopSea_OwnChr(w);
		if (iO < 0) { continue; }
		makeref(rO, Characters[iO]);
		for (i=0; i<iNumShips; i++)
		{
			iN = Ships[i];
			if (iN < 0) { continue; }
			if (iN == iO) { continue; }
			if (iN == sti(pchar.index)) { continue; }
			makeref(rN, Characters[iN]);
			if (IsCompanion(rN)) { continue; }
			if (CoopSea_Sunk(iN)) { continue; }
			if (!CheckAttribute(rN, "SeaAI.Task")) { continue; }
			if (sti(rN.SeaAI.Task) != AITASK_ABORDAGE) { continue; }
			if (!CheckAttribute(rN, "SeaAI.Task.Target")) { continue; }
			if (sti(rN.SeaAI.Task.Target) != iO) { continue; }
			if (CheckAttribute(rN, "abordage_twice")) { continue; }
			if (!CheckAttribute(rN, "Ship.Pos.x")) { continue; }
			if (!CheckAttribute(rN, "TmpSkill.Grappling")) { continue; }
			fBX = stf(rN.Ship.Pos.x) - stf(rO.Ship.Pos.x);
			fBZ = stf(rN.Ship.Pos.z) - stf(rO.Ship.Pos.z);
			fBD = sqrt(fBX * fBX + fBZ * fBZ);
			if (CheckAttribute(rN, "Ship.BoxSize.x")) { fBD = fBD - stf(rN.Ship.BoxSize.x) / 2.0; }
			if (CheckAttribute(rO, "Ship.BoxSize.x")) { fBD = fBD - stf(rO.Ship.BoxSize.x) / 2.0; }
			fBMax = Ship_CalcMaxAbordageDistance(stf(rN.TmpSkill.Grappling), Ship_CalcGrapplingPerk(rN));
			if (fBD > fBMax) { continue; }
			iCrO = GetCrewQuantity(rO);
			if (iCrO < 1) { iCrO = 1; }
			fBR = makefloat(GetCrewQuantity(rN)) / makefloat(iCrO);
			if (fBR <= 1.2)
			{
				Ship_SetTaskAttack(SECONDARY_TASK, iN, iO);
				Trace("COOP s64: " + rN.id + " wanted to board the ship of " + NSClients[w].NickName + " with too few men: it attacks");
				continue;
			}
			if (CheckAttribute(rO, "CoopBrArmed"))		// s67: the armed brander blows up instead of the boarding
			{
				if (CoopEsc_BoardBoom(iO, iN)) { return; }
			}
			Trace("COOP s64: " + rN.id + " boards the ship of the player " + NSClients[w].NickName + ": the boarding of the host starts");
			string sBN = "";
			if (CheckAttribute(rN, "Ship.Name")) { sBN = " '" + rN.Ship.Name + "'"; }
			CoopEsc_SayAll("Абордаж: корабль" + sBN + " берёт на абордаж корабль игрока " + NSClients[w].NickName + " - все на палубу!");
			iAbordageShipEnemyCharacter = iN;
			Sea_AbordageLoad(SHIP_ABORDAGE, false);
			return;
		}
	}
}

// ------------------------------------------------------------------------------------------------
// s64: the bots of the admin (the menu of the host: "Бот +", "Бот: отношение", "Убрать ботов"; the windows "Бот+" / "Боты"
// of a player admin: NSC_COMMAND_ADMIN_BOTADD, NET_ADMIN_BOT_DELETE) in the current land location or sea of the host.
// Characters of the game: on land an NPC fighter (the players see it as any NPC), at sea a ship group of the game.
// Relation: 1 ally, 2 enemy, 3 neutral (NET_BOTREL_*)
// ------------------------------------------------------------------------------------------------
int iCoopBotN = 0;
int iCoopBotRel = 2;

string CoopBot_RelName(int iR)
{
	if (iR == 1) { return "союзник"; }
	if (iR == 3) { return "нейтрал"; }
	return "враг";
}

bool CoopBot_HostCmd(string sCmd)
{
	if (sCmd == "botrel")
	{
		iCoopBotRel = iCoopBotRel + 1;
		if (iCoopBotRel > 3) { iCoopBotRel = 1; }
		InterfaceStates.CoopAdm.msg = "Новые боты: " + CoopBot_RelName(iCoopBotRel);
		return true;
	}
	if (sCmd == "botadd")
	{
		if (CoopAdm_OnLand()) { CoopBot_AddLand(-1, iCoopBotRel, "", "", "", sti(pchar.rank)); }
		else { CoopBot_AddSea(-1, iCoopBotRel, -1, 100, 100); }
		return true;
	}
	if (sCmd == "bots") { InterfaceStates.CoopAdm.msg = CoopBot_Clear(); return true; }
	if (sCmd == "botadd2")		// s66: the window of the bots
	{
		int iRelW = CoopBot_W("rel", iCoopBotRel);
		if (iRelW < 1 || iRelW > 3) { iRelW = 2; }
		if (CoopAdm_OnLand())
		{
			string sMdl = "";
			if (CheckAttribute(&InterfaceStates, "CoopBotW.modelname")) { sMdl = InterfaceStates.CoopBotW.modelname; }
			CoopBot_AddLand(-1, iRelW, sMdl, CoopBot_ItemOf(CoopBot_W("blade", -1), BLADE_ITEM_TYPE), CoopBot_ItemOf(CoopBot_W("gun", -1), GUN_ITEM_TYPE), CoopBot_W("lvl", sti(pchar.rank)));
		}
		else
		{
			iCoopBotCan = CoopBot_W("guns", 0);
			CoopBot_AddSea(-1, iRelW, CoopBot_W("ship", -1), CoopBot_W("crew", 100), CoopBot_W("hull", 100));
			iCoopBotCan = 0;
		}
		return true;
	}
	return false;
}

string CoopBot_ItemOf(int iIdx, string sGroup)
{
	if (iIdx < 0 || iIdx >= ITEMS_QUANTITY) { return ""; }
	if (!CheckAttribute(&Items[iIdx], "groupID")) { return ""; }
	if (Items[iIdx].groupID != sGroup) { return ""; }
	return Items[iIdx].id;
}

// the single player base type of a ship of the net game (the names of NetShips are the base names), -1 none, -2 the fort
int CoopBot_SpType(string sNet)
{
	if (sNet == "") { return -1; }
	if (sNet == "FORT" || sNet == "Fort") { return -2; }
	for (int k=0; k<SHIP_TYPES_QUANTITY; k++)
	{
		if (!CheckAttribute(&ShipsTypes[k], "name")) { continue; }
		if (ShipsTypes[k].name == sNet) { return k; }
	}
	return -1;
}

// NSC_COMMAND_ADMIN_BOTADD of a player admin (net\client\Admin.c NetClient_AdminBotAdd): the land window sends the face and the
// high part of the gun in the word, the level, the gun, the blade in the bytes (net\Land.c NetServer_LandAdminBotAdd)
void CoopBot_OnAdd(int wID, int iMsg)
{
	int iShipW = NMGetWord(iMsg);
	int iB1 = NMGetByte(iMsg);
	int iB2 = NMGetByte(iMsg);
	int iB3 = NMGetByte(iMsg);
	int iB4 = NMGetByte(iMsg);
	int iRel = NMGetByte(iMsg);
	if (!NetServer_IsAdmin(wID)) { Trace("COOP s64: a bot of " + wID + ": not an admin"); return; }
	if (iRel < 1 || iRel > 3) { iRel = 2; }
	InterfaceStates.CoopAdm.msg = "";
	if (CoopAdm_OnLand())
	{
		int iFace = iShipW - (iShipW / 512) * 512;
		int iGunIdx = (iShipW / 512) * 256 + iB2 - 1;
		int iBlIdx = iB3 + iB4 * 256;
		CoopBot_AddLand(wID, iRel, NetLand_FaceToModel(iFace), CoopBot_ItemOf(iBlIdx, BLADE_ITEM_TYPE), CoopBot_ItemOf(iGunIdx, GUN_ITEM_TYPE), iB1);
	}
	else
	{
		string sNet = "";
		if (iShipW >= 0 && iShipW < iNetShipsNum) { sNet = NetShips[iShipW].Name; }
		int iBase = CoopBot_SpType(sNet);
		if (iBase == -2) { InterfaceStates.CoopAdm.msg = "Форт ботом в кооперативе не ставится"; }
		else { CoopBot_AddSea(wID, iRel, iBase, iB2, iB3); }
	}
	string sMsgB = InterfaceStates.CoopAdm.msg;
	if (sMsgB != "")
	{
		NetServer_SayTo(wID, sMsgB);
		Log_Info("Кооп: админ " + NSClients[wID].NickName + ": " + sMsgB);
	}
	InterfaceStates.CoopAdm.msg = "";
}

// the hero of the admin on land: his officer, the host for -1
ref CoopBot_LandAdm(int wA)
{
	if (wA >= 0)
	{
		int iA = CoopLand_OffChr(wA);
		if (iA >= 0) { if (IsEntity(&Characters[iA])) { return &Characters[iA]; } }
	}
	return GetMainCharacter();
}

void CoopBot_AddLand(int wA, int iRel, string sModel, string sBlade, string sGun, int iLevel)
{
	if (!CoopAdm_OnLand()) { InterfaceStates.CoopAdm.msg = "Бот: хост сейчас не на суше"; return; }
	if (sModel == "") { sModel = "pirate_" + (1 + rand(9)); }
	if (sBlade == "") { sBlade = "blade10"; }
	if (iLevel < 1) { iLevel = 1; }
	if (iLevel > 50) { iLevel = 50; }
	bool bBotMush = CoopLand_IsMush(sGun);		// s76: a musketeer bot
	if (!bBotMush && NetLand_IsMushSkin(sModel)) { bBotMush = true; sGun = "mushket"; }
	string sBotMdl = sModel;
	string sBotAni = NetLand_ModelAnim(sModel);
	if (bBotMush)
	{
		sBotMdl = NetLand_MushModel(sModel, 0);
		if (sBotMdl == sModel && !NetLand_IsMushSkin(sModel)) { sBotMdl = "Mushketer_" + (1 + rand(4)); }
		sBotAni = "mushketer";
	}
	iCoopBotN++;
	string sId = "CoopBot_" + iCoopBotN;
	int iB = NPC_GenerateCharacter(sId, sBotMdl, NetLand_ModelSex(sModel), sBotAni, iLevel, PIRATE, 0, true);
	if (iB < 0) { InterfaceStates.CoopAdm.msg = "Бот не создан"; return; }
	ref rB;
	makeref(rB, Characters[iB]);
	string sBotGun = sGun;
	if (bBotMush) { sBotGun = ""; }
	FantomMakeCoolFighter(rB, iLevel, 20 + iLevel, 20 + iLevel, sBlade, sBotGun, makefloat(iLevel) * 5.0);
	if (bBotMush)
	{
		while (FindCharacterItemByGroup(rB, BLADE_ITEM_TYPE) != "") { TakeItemFromCharacter(rB, FindCharacterItemByGroup(rB, BLADE_ITEM_TYPE)); }
		while (FindCharacterItemByGroup(rB, GUN_ITEM_TYPE) != "") { TakeItemFromCharacter(rB, FindCharacterItemByGroup(rB, GUN_ITEM_TYPE)); }
		GiveItem2Character(rB, "unarmed");
		EquipCharacterByItem(rB, "unarmed");
		GiveItem2Character(rB, sGun);
		EquipCharacterByItem(rB, sGun);
		CoopLand_MushForce(rB, sGun);
		rB.items.bullet = 100;
		rB.items.GunPowder = 100;
		rB.isMusketer = true;
		rB.isMusketer.weapon = true;
		rB.MusketerDistance = 0;
	}
	rB.CoopBot = iRel;
	rB.CoopBotLand = 1;
	rB.name = "Бот";
	rB.lastname = "" + iCoopBotN;
	string sGrp = "goto";
	string sLoc = LAi_FindNearestFreeLocator2Pchar("goto");
	if (sLoc == "") { sGrp = "reload"; sLoc = LAi_FindNearestFreeLocator2Pchar("reload"); }
	ChangeCharacterAddressGroup(rB, pchar.location, sGrp, sLoc);
	ref rA = CoopBot_LandAdm(wA);
	float fAX = 0.0;
	float fAY = 0.0;
	float fAZ = 0.0;
	float fAAy = 0.0;
	GetCharacterPos(rA, &fAX, &fAY, &fAZ);
	GetCharacterAy(rA, &fAAy);
	TeleportCharacterToPosAy(rB, fAX + sin(fAAy) * 2.5, fAY, fAZ + cos(fAAy) * 2.5, fAAy + PI);
	LAi_SetWarriorType(rB);
	if (iRel == 1)
	{
		// s67: an ally follows the hero of the admin as an officer of the game (he fights the enemies and comes along)
		LAi_SetOfficerType(rB);
		if (sti(rA.index) != sti(pchar.index)) { LAi_tmpl_SetFollow(rB, rA, -1.0); }
	}
	if (iRel == 2)
	{
		LAi_group_MoveCharacter(rB, "CoopBotE");
		LAi_group_SetRelation("CoopBotE", LAI_GROUP_PLAYER, LAI_GROUP_ENEMY);
		LAi_group_FightGroups("CoopBotE", LAI_GROUP_PLAYER, true);
	}
	if (iRel == 3)
	{
		LAi_SetCitizenTypeNoGroup(rB);		// s67: a neutral walks about
		LAi_group_MoveCharacter(rB, "CoopBotN");
		LAi_group_SetRelation("CoopBotN", LAI_GROUP_PLAYER, LAI_GROUP_NEITRAL);
	}
	if (bBotMush) { sModel = sBotMdl + ", мушкет"; }
	InterfaceStates.CoopAdm.msg = "Бот " + iCoopBotN + " (" + CoopBot_RelName(iRel) + "): " + sModel + ", уровень " + iLevel;
	Trace("COOP s64: land bot " + sId + " (" + sModel + ", " + sBlade + ", " + sGun + ", level " + iLevel + ", relation " + iRel + ") by " + wA);
}

void CoopBot_AddSea(int wA, int iRel, int iBase, int iCrew, int iHull)
{
	if (!CoopSea_HostReady()) { InterfaceStates.CoopAdm.msg = "Бот: только на суше или в море (не на карте)"; return; }
	int iAS = sti(pchar.index);
	if (wA >= 0)
	{
		int iOwnA = CoopSea_OwnChr(wA);
		if (iOwnA >= 0) { iAS = iOwnA; }
	}
	ref rA;
	makeref(rA, Characters[iAS]);
	if (iBase < 0) { iBase = sti(RealShips[sti(pchar.Ship.Type)].BaseType); }
	if (iBase < 0) { iBase = 0; }
	if (iBase >= SHIP_TYPES_QUANTITY) { iBase = SHIP_TYPES_QUANTITY - 1; }
	if (iCrew < 10) { iCrew = 10; }
	if (iCrew > 100) { iCrew = 100; }
	if (iHull < 10) { iHull = 10; }
	if (iHull > 100) { iHull = 100; }
	iCoopBotN++;
	string sIdS = "CoopBotS_" + iCoopBotN;
	int iB = NPC_GenerateCharacter(sIdS, "pirate_" + (1 + rand(9)), "man", "man", sti(pchar.rank), PIRATE, 0, true);
	if (iB < 0) { InterfaceStates.CoopAdm.msg = "Бот не создан"; return; }
	ref rB;
	makeref(rB, Characters[iB]);
	FantomMakeCoolSailor(rB, iBase, "", CANNON_TYPE_CULVERINE_LBS12, 50, 50, 50);
	Fantom_SetCannons(rB, "war");
	if (iCoopBotCan > 0) { CoopBot_SetGuns(rB, iCoopBotCan); }		// s66: the window of the bots
	rB.CoopBot = iRel;
	rB.CoopBotSea = 1;
	rB.name = "Бот";
	rB.lastname = "" + iCoopBotN;
	SetCrewQuantity(rB, GetMaxCrewQuantity(rB) * iCrew / 100);
	if (iHull < 100) { rB.Ship.HP = GetCharacterShipHP(rB) * iHull / 100; }
	if (iRel == 2) { rB.nation = PIRATE; rB.AlwaysEnemy = true; }
	else { rB.nation = pchar.nation; }
	if (iRel == 1) { rB.AlwaysFriend = true; }
	string sG = "CoopBotG_" + iCoopBotN;
	float fAy = 0.0;
	if (CheckAttribute(rA, "Ship.Ang.y")) { fAy = stf(rA.Ship.Ang.y); }
	float fBX = stf(rA.Ship.Pos.x) + sin(fAy) * 400.0;
	float fBZ = stf(rA.Ship.Pos.z) + cos(fAy) * 400.0;
	Group_AddCharacter(sG, sIdS);
	Group_SetGroupCommander(sG, sIdS);
	Group_SetType(sG, "war");
	Group_SetXZ_AY(sG, fBX, fBZ, fAy + PI);
	rB.location = pchar.location;
	Sea_LoginGroup(sG);
	if (iRel == 1) { SetCharacterRelationBoth(iB, nMainCharacterIndex, RELATION_FRIEND); Group_SetTaskNone(sG); }
	if (iRel == 2)
	{
		SetCharacterRelationBoth(iB, nMainCharacterIndex, RELATION_ENEMY);
		Group_SetTaskAttackEx(sG, PLAYER_GROUP, false);
		Group_LockTask(sG);
	}
	if (iRel == 3) { SetCharacterRelationBoth(iB, nMainCharacterIndex, RELATION_NEUTRAL); Group_SetTaskNone(sG); }
	UpdateRelations();
	RefreshBattleInterface();
	InterfaceStates.CoopAdm.msg = "Бот " + iCoopBotN + " (" + CoopBot_RelName(iRel) + "): " + ShipsTypes[iBase].name + ", 400 м перед носом";
	Trace("COOP s64: sea bot " + sIdS + " (" + ShipsTypes[iBase].name + ", crew " + iCrew + "%, hull " + iHull + "%, relation " + iRel + ") by " + wA + " at " + fBX + "," + fBZ);
}

// all the bots go: the land ones leave the location, the sea ones sink
string CoopBot_Clear()
{
	int nL = 0;
	int nS = 0;
	ref rB;
	for (int i=0; i<TOTAL_CHARACTERS; i++)
	{
		if (!CheckAttribute(&Characters[i], "CoopBot")) { continue; }
		makeref(rB, Characters[i]);
		DeleteAttribute(rB, "CoopBot");
		if (CheckAttribute(rB, "CoopBotSea"))
		{
			if (!bSeaActive) { continue; }
			if (!CoopSea_OnSea(i)) { continue; }
			if (CoopSea_Sunk(i)) { continue; }
			if (LAi_IsImmortal(rB)) { LAi_SetImmortal(rB, false); }
			Ship_ApplyHullHitpoints(rB, stf(rB.Ship.HP) + 100.0, KILL_BY_SPY, -1);
			nS++;
			continue;
		}
		ChangeCharacterAddress(rB, "none", "");
		nL++;
	}
	Trace("COOP s64: the bots go: land " + nL + ", sea " + nS);
	return "Боты убраны: на суше " + nL + ", в море " + nS;
}

// ================================================================================================
// s66: the admin brings ships at sea (as the net game: "bring" / "bring all" / "go to" move the ships, not the people).
// ship.dll p66: a character with CoopNcX / CoopNcZ / CoopNcAy (CoopNcY) stands there without the physics; the teleport sets them
// for half a second (CoopSea_TpEnd), the noclip of the host all the time (net\coop\CoopHostLand.c CoopAdm_NoclipSea).
// A player without his own ship is on the ship of the host: nothing to move.
// ================================================================================================
int iCoopTpGen = 0;

void CoopSea_NcDel(ref rC)
{
	if (CheckAttribute(rC, "CoopNcVY")) { CoopSea_NcSend(sti(rC.index), 0, 0.0, 0.0, true); }		// s67: the players see the waves again
	DeleteAttribute(rC, "CoopNcVY");
	DeleteAttribute(rC, "CoopNcSentAt");
	DeleteAttribute(rC, "CoopPNc");
	DeleteAttribute(rC, "CoopNcX");
	DeleteAttribute(rC, "CoopNcY");
	DeleteAttribute(rC, "CoopNcZ");
	DeleteAttribute(rC, "CoopNcAy");
	DeleteAttribute(rC, "CoopTpGen");
}

void CoopSea_NcClearAll()
{
	if (bCoopNc && bCoopNcSea) { CoopAdm_NoclipOff(); }
	CoopSea_NcDel(pchar);
	int iC;
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		iC = CoopSea_OwnChr(i);		// s67: the own ships of the players
		if (iC >= 0) { CoopSea_NcDel(&Characters[iC]); }
		iC = CoopLand_OffChr(i);
		if (iC < 0) { continue; }
		CoopSea_NcDel(&Characters[iC]);
	}
}

void CoopSea_TpShip(int iC, float x, float z, float ay)
{
	if (iC == sti(pchar.index))
	{
		if (bCoopNc && bCoopNcSea)
		{
			fCoopNcX = x;
			fCoopNcZ = z;
			fCoopNcAy = ay;
			CoopAdm_NcSeaPut();
			return;
		}
	}
	ref rC;
	makeref(rC, Characters[iC]);
	float y = 0.0;
	if (CheckAttribute(rC, "Ship.Pos.y")) { y = stf(rC.Ship.Pos.y); }
	rC.CoopNcX = x;
	rC.CoopNcY = y;
	rC.CoopNcZ = z;
	rC.CoopNcAy = ay;
	iCoopTpGen++;
	rC.CoopTpGen = iCoopTpGen;
	PostEvent("CoopSea_TpEnd", 500, "ll", iC, iCoopTpGen);
	Trace("COOP s66: the ship of " + rC.id + " goes to " + x + "," + z);
}

void CoopSea_TpEnd()
{
	int iC = GetEventData();
	int iG = GetEventData();
	if (iC < 0) { return; }
	ref rC;
	makeref(rC, Characters[iC]);
	if (!CheckAttribute(rC, "CoopTpGen")) { return; }
	if (sti(rC.CoopTpGen) != iG) { return; }
	if (iC == sti(pchar.index)) { if (bCoopNc && bCoopNcSea) { return; } }
	CoopSea_NcDel(rC);
}

// the ship iC beside the ship iTo (the n-th one: right 100 m, left 100 m, right 200 m ...), the same course
void CoopSea_ShipNear(int iC, int iTo, int n)
{
	ref rT;
	makeref(rT, Characters[iTo]);
	if (!CheckAttribute(rT, "Ship.Pos.x")) { return; }
	float ay = 0.0;
	if (CheckAttribute(rT, "Ship.Ang.y")) { ay = stf(rT.Ship.Ang.y); }
	int k = (n + 1) / 2;
	float fD = 100.0 * makefloat(k);
	if (n - (n / 2) * 2 == 0) { fD = -fD; }
	CoopSea_TpShip(iC, stf(rT.Ship.Pos.x) + cos(ay) * fD, stf(rT.Ship.Pos.z) - sin(ay) * fD, ay);
}

bool CoopAdm_SeaTp(string sCmd, int wID)
{
	if (sCmd != "bringall" && sCmd != "bring" && sCmd != "tpto") { return false; }
	if (!CoopSea_HostReady()) { return false; }
	int i, iC;
	int iHost = sti(pchar.index);
	if (sCmd == "bringall")
	{
		int iBr = 0;
		int iNo = 0;
		for (i=0; i<COOP_MAXCLIENTS; i++)
		{
			if (!CoopLand_IsMember(i)) { continue; }
			iC = CoopSea_OwnChr(i);
			if (iC < 0) { iNo++; continue; }
			iBr++;
			CoopSea_ShipNear(iC, iHost, iBr);
		}
		string sBr = "Призвано кораблей игроков: " + iBr;
		if (iNo > 0) { sBr = sBr + " (на корабле хоста: " + iNo + ")"; }
		InterfaceStates.CoopAdm.msg = sBr;
		Trace("COOP s66: admin: bring all ships (" + iBr + ")");
		return true;
	}
	if (wID == CH_ADM_HOST) { return false; }
	if (!CoopLand_IsMember(wID)) { return false; }
	string sNick = NSClients[wID].NickName;
	iC = CoopSea_OwnChr(wID);
	if (iC < 0) { InterfaceStates.CoopAdm.msg = sNick + ": нет своего корабля, он на корабле хоста"; return true; }
	if (sCmd == "bring")
	{
		CoopSea_ShipNear(iC, iHost, 1);
		InterfaceStates.CoopAdm.msg = "Корабль " + sNick + " призван";
		return true;
	}
	CoopSea_ShipNear(iHost, iC, 1);
	InterfaceStates.CoopAdm.msg = "Вы у корабля " + sNick;
	return true;
}

// a player admin: the ship of wWho to the ship of wTo (to the host when wTo has none)
void CoopAdm_SeaShipTo(int wWho, int wTo)
{
	if (!CoopLand_IsMember(wWho) || !CoopLand_IsMember(wTo)) { InterfaceStates.CoopAdm.msg = "Игрока нет в игре"; return; }
	string sWho = NSClients[wWho].NickName;
	int iA = CoopSea_OwnChr(wWho);
	if (iA < 0) { InterfaceStates.CoopAdm.msg = sWho + ": нет своего корабля, он на корабле хоста"; return; }
	int iB = CoopSea_OwnChr(wTo);
	if (iB < 0) { iB = sti(pchar.index); }
	if (iA == iB) { return; }
	CoopSea_ShipNear(iA, iB, 1);
	InterfaceStates.CoopAdm.msg = "Корабль " + sWho + " перенесён к " + NSClients[wTo].NickName;
}

// ------------------------------------------------------------------------------------------------
// s66: the AI does not change the charge of the own ship of a player: "ShipCannonChargeType" (the order of single player)
// keeps it in sea_ai\AIShip.c Ship_CheckSituation; CoopChgFix marks the ones set here
// ------------------------------------------------------------------------------------------------
void CoopSea_ChgFix(ref ch)
{
	if (!CheckAttribute(ch, "Ship.Cannons.Charge.Type")) { return; }
	ch.ShipCannonChargeType = ch.Ship.Cannons.Charge.Type;
	ch.CoopChgFix = 1;
}

void CoopSea_ChgUnfix(ref ch)
{
	if (!CheckAttribute(ch, "CoopChgFix")) { return; }
	DeleteAttribute(ch, "CoopChgFix");
	DeleteAttribute(ch, "ShipCannonChargeType");
}

// ------------------------------------------------------------------------------------------------
// s66: the window of the bots of the host (interface\game_menu.c GM_CBot*: InterfaceStates.CoopBotW)
// ------------------------------------------------------------------------------------------------
int iCoopBotCan = 0;

int CoopBot_W(string sF, int iDef)
{
	string sA = "CoopBotW." + sF;
	if (!CheckAttribute(&InterfaceStates, sA)) { return iDef; }
	return sti(InterfaceStates.(sA));
}

// 1 = culverins, 2 = cannons: the biggest calibre of the ship
void CoopBot_SetGuns(ref rB, int iKind)
{
	if (!CheckAttribute(rB, "Ship.Type")) { return; }
	int iCal = sti(RealShips[sti(rB.Ship.Type)].MaxCaliber);
	string sT = "cannon";
	if (iKind == 1)
	{
		sT = "culverine";
		if (iCal > 32) { iCal = 32; }
	}
	int iCan = GetCannonByTypeAndCaliber(sT, iCal);
	if (iCan < 0 || iCan >= 12) { return; }
	rB.Ship.Cannons.Type = iCan;
}

// ------------------------------------------------------------------------------------------------
// s67: the noclip ship for the players: NSC_COMMAND_NOCLIP_SHIP of the net game (client\Admin.c NetClient_OnNoclipShip: the
// patched net.dll gives the ship no waves and no collisions, the script keeps its height: y + vy * t). The height and its speed
// go when the keys change and every 300 ms
// ------------------------------------------------------------------------------------------------
#define CH_NC_CMD				5		// NC_COMMAND
#define CH_NSC_NCSHIP			16		// NSC_COMMAND_NOCLIP_SHIP
#define CH_NSC_COOP_SEAMAST		31		// NSC_COOP_SEAMAST: word gen, byte slot, byte mast
bool bCoopPlNcFrame = false;

void CoopSea_NcSend(int iChr, int iOn, float fY, float fVY, bool bGar)
{
	int j = CoopSea_SlotOf(iChr);
	if (j < 0) { return; }
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_CMD);
	NMAddByte(iSMsg, CH_NSC_NCSHIP);
	NMAddClientID(iSMsg, CH_HOST_ID + j);
	NMAddByte(iSMsg, iOn);
	NMAddFloat(iSMsg, fY);
	NMAddFloat(iSMsg, fVY);
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopSea_InGen(i)) { continue; }
		NetServer_SendMessage(i, iSMsg, bGar);
	}
	NMDelete(iSMsg);
}

void CoopSea_NcTick(ref rC, float fY, float fVY)
{
	string sK = "" + fVY;
	int iNow = Net_GetTickCount();
	bool bSend = false;
	if (!CheckAttribute(rC, "CoopNcVY")) { bSend = true; }
	else { if (rC.CoopNcVY != sK) { bSend = true; } }
	if (!CheckAttribute(rC, "CoopNcSentAt")) { bSend = true; }
	else
	{
		int iAt = sti(rC.CoopNcSentAt);
		if (iNow - iAt > 300 || iNow < iAt) { bSend = true; }
	}
	if (!bSend) { return; }
	rC.CoopNcVY = sK;
	rC.CoopNcSentAt = iNow;
	CoopSea_NcSend(sti(rC.index), 1, fY, fVY, false);
}

int CoopSea_Bit(int iM, int iB)
{
	int q = iM / iB;
	return q - (q / 2) * 2;
}

// the noclip of the own ship of a player admin (client\Admin.c NetNoclip_SeaSend: NET_ADMIN_NOCLIP = the keys 1 W, 2 S, 4 A, 8 D,
// 16 Q, 32 E, 64 Space, 128 Shift + 256 * the step in cm; -1 off), as the noclip of the host (ship.dll p66: CoopNcX..)
void CoopAdm_PlNoclip(int wID, float fValue)
{
	int iC = CoopSea_OwnChr(wID);
	ref rC;
	if (fValue < 0.0)
	{
		if (iC >= 0)
		{
			makeref(rC, Characters[iC]);
			if (CheckAttribute(rC, "CoopPNc")) { CoopSea_NcDel(rC); InterfaceStates.CoopAdm.msg = "Ноуклип корабля выключен"; }
		}
		Trace("COOP s67: the noclip of the ship of " + wID + " is off");
		return;
	}
	if (!CoopSea_HostReady()) { InterfaceStates.CoopAdm.msg = "Ноуклип: хост не в море"; return; }
	if (iC < 0) { InterfaceStates.CoopAdm.msg = "Ноуклип: у вас нет своего корабля (вы на корабле хоста)"; return; }
	makeref(rC, Characters[iC]);
	if (CoopSea_Sunk(iC)) { return; }
	int iV = makeint(fValue + 0.5);
	int iSteps = iV / 256;
	if (!CheckAttribute(rC, "CoopPNc"))
	{
		float fY0 = 0.0;
		if (CheckAttribute(rC, "Ship.Pos.y")) { fY0 = stf(rC.Ship.Pos.y); }
		float fAy0 = 0.0;
		if (CheckAttribute(rC, "Ship.Ang.y")) { fAy0 = stf(rC.Ship.Ang.y); }
		DeleteAttribute(rC, "CoopTpGen");
		rC.CoopNcX = stf(rC.Ship.Pos.x);
		rC.CoopNcY = fY0;
		rC.CoopNcZ = stf(rC.Ship.Pos.z);
		rC.CoopNcAy = fAy0;
		rC.CoopPNc = 1;
		InterfaceStates.CoopAdm.msg = "Ноуклип своего корабля: W/S/A/D, Q/E поворот, Пробел вверх, Shift вниз (сквозь острова, без урона)";
		Trace("COOP s67: the noclip of the ship of " + wID + " (" + rC.id + ") is on");
	}
	rC.CoopPNc.mask = iV - iSteps * 256;
	rC.CoopPNc.step = makefloat(iSteps) / 100.0;
	if (!bCoopPlNcFrame)
	{
		bCoopPlNcFrame = true;
		SetEventHandler("frame", "CoopSea_PlNcFrame", 0);
	}
}

void CoopSea_PlNcFrame()
{
	bool bAny = false;
	float fK = MakeFloat(GetDeltaTime()) * 0.06;		// the steps are per frame of 60 fps (as server\Admin.c NetServer_NoclipFrame)
	if (fK > 6.0) { fK = 6.0; }
	bool bSeaOk = CoopSea_HostReady();
	int i, iC, iM;
	float fSt, fX, fY, fZ, fAy, fSin, fCs, fVY, fV;
	ref rC;
	for (i=0; i<COOP_MAXCLIENTS; i++)
	{
		iC = CoopSea_OwnChr(i);
		if (iC < 0) { continue; }
		makeref(rC, Characters[iC]);
		if (!CheckAttribute(rC, "CoopPNc")) { continue; }
		if (!bSeaOk) { CoopSea_NcDel(rC); continue; }
		if (CoopSea_Sunk(iC)) { CoopSea_NcDel(rC); continue; }
		bAny = true;
		iM = sti(rC.CoopPNc.mask);
		fSt = stf(rC.CoopPNc.step) * fK;
		fX = stf(rC.CoopNcX);
		fY = stf(rC.CoopNcY);
		fZ = stf(rC.CoopNcZ);
		fAy = stf(rC.CoopNcAy);
		if (CoopSea_Bit(iM, 16) == 1) { fAy = fAy - 0.02 * fK; }
		if (CoopSea_Bit(iM, 32) == 1) { fAy = fAy + 0.02 * fK; }
		fSin = sin(fAy);
		fCs = cos(fAy);
		if (CoopSea_Bit(iM, 1) == 1) { fX = fX + fSin * fSt; fZ = fZ + fCs * fSt; }
		if (CoopSea_Bit(iM, 2) == 1) { fX = fX - fSin * fSt; fZ = fZ - fCs * fSt; }
		if (CoopSea_Bit(iM, 8) == 1) { fX = fX + fCs * fSt; fZ = fZ - fSin * fSt; }
		if (CoopSea_Bit(iM, 4) == 1) { fX = fX - fCs * fSt; fZ = fZ + fSin * fSt; }
		fVY = 0.0;
		fV = stf(rC.CoopPNc.step) * 60.0;
		if (CoopSea_Bit(iM, 64) == 1) { fY = fY + fSt; fVY = fVY + fV; }
		if (CoopSea_Bit(iM, 128) == 1) { fY = fY - fSt; fVY = fVY - fV; }
		rC.CoopNcX = fX;
		rC.CoopNcY = fY;
		rC.CoopNcZ = fZ;
		rC.CoopNcAy = fAy;
		CoopSea_NcTick(rC, fY, fVY);
	}
	if (!bAny)
	{
		bCoopPlNcFrame = false;
		DelEventHandler("frame", "CoopSea_PlNcFrame");
	}
}

// ------------------------------------------------------------------------------------------------
// s67: a mast falls (sea_ai\AIShip.c Ship_MastDamage): the players drop it too (the net ship reads MastFall, as the net game)
// ------------------------------------------------------------------------------------------------
void CoopSea_MastEv()
{
	int iChr = GetEventData();
	int iMast = GetEventData();
	if (!CoopSea_IsOn()) { return; }
	int j = CoopSea_SlotOf(iChr);
	if (j < 0) { return; }
	if (iMast < 0 || iMast > 255) { return; }
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, CH_NC_COOP);
	NMAddByte(iSMsg, CH_NSC_COOP_SEAMAST);
	NMAddWord(iSMsg, CoopSea_Gen());
	NMAddByte(iSMsg, j);
	NMAddByte(iSMsg, iMast);
	for (int i=0; i<COOP_MAXCLIENTS; i++)
	{
		if (!CoopSea_InGen(i)) { continue; }
		NetServer_SendMessage(i, iSMsg, true);
	}
	NMDelete(iSMsg);
	Trace("COOP s67: the mast " + iMast + " of " + Characters[iChr].id + " falls (slot " + j + ")");
}

// ------------------------------------------------------------------------------------------------
// s67: the brander is armed (CoopEsc_Brander, the first order within CH_ESC_BRANDER_MS) and the ship iX is boarded by iN: it
// blows up instead (the boarders get the blast too). true = blown up
// ------------------------------------------------------------------------------------------------
void CoopSea_BrBoardEv()
{
	int iX = GetEventData();
	int iN = GetEventData();
	CoopEsc_BoardBoom(iX, iN);
}

void CoopSea_BrBoomEnd()
{
	int iX = GetEventData();
	if (iX < 0) { return; }
	DeleteAttribute(&Characters[iX], "CoopBrBoom");
}

bool CoopEsc_BoardBoom(int iX, int iN)
{
	ref rX;
	makeref(rX, Characters[iX]);
	if (!CheckAttribute(rX, "CoopBrArmed")) { return false; }
	DeleteAttribute(rX, "CoopBrArmed");
	if (!CoopSea_HostReady()) { return false; }
	if (CoopSea_Sunk(iX)) { return false; }
	string sA = "b" + iX;
	int iAt = 0;
	if (CheckAttribute(&CoopEscB, sA)) { iAt = sti(CoopEscB.(sA)); }
	int iNow = Net_GetTickCount();
	DeleteAttribute(&CoopEscB, sA);
	if (iAt == 0) { return false; }
	if (iNow < iAt) { return false; }
	if (iNow - iAt > CH_ESC_BRANDER_MS) { return false; }
	int iPowder = GetCargoGoods(rX, GOOD_POWDER);
	if (iPowder < CH_ESC_BRANDER_POWDER) { return false; }
	rX.CoopBrBoom = 1;
	PostEvent("CoopSea_BrBoomEnd", 5000, "l", iX);
	string sBN = "";
	if (iN >= 0) { if (CheckAttribute(&Characters[iN], "Ship.Name")) { sBN = " '" + Characters[iN].Ship.Name + "'"; } }
	CoopEsc_SayAll("Брандер: корабль" + sBN + " пошел на абордаж заряженного брандера - взрыв!");
	Trace("COOP s67: " + rX.id + " is boarded by " + iN + " with the brander armed: it blows up");
	CoopEsc_Boom(iX, iPowder);
	return true;
}
