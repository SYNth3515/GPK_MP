// COOP s35: the NPC of the location of a land duel (the barman, the girls and the drunkards of a tavern, the citizens, the
// soldiers...) are made by the single player on every machine by itself: each player saw other people. The machine of the
// server (the host) is the master: it sends the list of its NPC (the model, the animation, the place, the blade) every 3 s and
// their places, angles and animations 7 times a second. The others take their own NPC out of the location and show copies
// of the NPC of the host (actors, immortal: the fight with them is the one of the host). No host in the game (a dedicated
// server): every machine keeps its own NPC as before.
//   NSC_LAND_NPCLIST  word gen, byte total, byte n, n x (byte k, string model, string anim, string sex, string blade,
//                     float height, float x, y, z, ay)
//   NSC_LAND_NPCSTATE word gen, byte n, n x (byte k, float x, y, z, ay, byte flags (1 fight, 2 dead, 4 angry with the
//                     players: COOP s46), byte health %, byte energy % (COOP s46, v114), string action)
// The server sends them on as *_R to the others.
// COOP s36: the places go only for the NPC that have moved (or changed the animation); all of them with the list.
// COOP s38: the places twice as often (75 ms); a copy goes from where it stands to the new place in the time between the
// packets (no jumps and stops). The fight: the blows of an NPC of the host on the puppet of a player go to that player
// (NSC_LAND_NPCHIT_R), the blows of a player on a copy go to the host (NSC_LAND_NPCDMG): the NPC takes the damage there and
// turns on the players.
//   NSC_LAND_NPCDMG    word gen, byte k, word damage, byte kind (0 blade, 1 shot)  (a player -> server -> the host)
//   NSC_LAND_NPCHIT_R  word damage, word damage if blocked, word view (1 the attacker saw a block, 4 a break blow), byte kind
//                     COOP s49v: view + 16 * the kind of the swing + 256 * (the place of the NPC + 1) (NetLand_NpcHitSched)

#define NET_NPC_MAX			40		// NPC of one location at most
#define NET_NPC_LIST_MS		3000	// the list again (a player that loads the location late gets it)
#define NET_NPC_STATE_MS	75		// the places (COOP s38: 150 before)
#define NET_NPC_HIDE_MS		500		// the own NPC of a client go out of the location
#define NET_NPC_LIST_CHUNK	1		// COOP s36: a message of a client holds 128 bytes at most (net.dll Client.cpp asserts: the crash in Port Royal)
#define NET_NPC_STATE_CHUNK	2
#define NET_NPC_MAKE_WAIT_MS	300		// COOP s46: the copies wait after characters have gone (the engine frees their places later)
#define NET_NPC_FAIL_MS		3000	// COOP s46: a copy that the engine did not make is tried again after it
#define NET_NPC_GROUP		"NetLandNpc"		// the copies (a client)
#define NET_NPC_GROUP_ANGRY	"NetLandNpcA"		// COOP s46: the copies of the NPC that fight the players
// COOP s49o: the dodge / the block of our hero in the last moments counts against a blow of an NPC of the host (his blow comes
// over the net after the touch on his machine: the hero has dodged just before it was seen here)
#define NET_NPC_DODGE_MS	450
#define NET_NPC_BLOCK_MS	250
int iNetNpcDodgeAt = -100000;
int iNetNpcBlockAt = -100000;
int iNetNpcFeintAt = -100000;		// COOP s49s: the feint of the last moments (the counter blow)

int iNetNpcGen = 0;			// host: the number of the set of the NPC (a new load of the location makes a new set)
int iNetNpcListAt = 0;
int iNetNpcStateAt = 0;
int iNetNpcHideAt = 0;
int iNetNpcRelAt = 0;		// COOP s46: host: the relations of the angry NPC groups to the puppets
int iNetNpcMakeAt = 0;		// COOP s46: client: no copy is made before this time (NET_NPC_MAKE_WAIT_MS)
int iNetNpcCopyRelAt = 0;	// COOP s46: client: the relations of the groups of the copies
int iNetNpcMushLog = 0;		// COOP s49k
int iNetNpcFullLog = 0;
// COOP s49v: the blows of the NPC of the host that wait for the touch of the blade of their copy here (NetLand_NpcHitSched)
bool bNetNpcQUse[8];
int iNetNpcCorpseChr[8];		// COOP s50d: the dead copies that lie without a place (NetLand_NpcKeepCorpse): character + 1, 0 none
int iNetNpcCorpseAt[8];
int iNetNpcCorpseNo = 0;
int iNetNpcQDue[8];
int iNetNpcQD[8];
int iNetNpcQDB[8];
int iNetNpcQV[8];
int iNetNpcQK[8];
int iNetNpcQAt[8];		// COOP s49w: the time the blow came
int iNetNpcHitWaitMs = 0;		// COOP s49w: how long the blow that NetLand_NpcHitApply takes now has waited (the dodge of that time counts)
int iNetNpcHitK = -1;		// the NPC of the blow that NetLand_NpcHitApply takes now (its throw back goes to the host)
int iNetNpcSchedLog = 0;
string sNetNpcSwHow = "";
#define NET_NPC_SWING_LATE	400		// ms past the touch of the swing of a copy: a blow of its NPC is another one (not seen here)
#define NET_NPC_SWING_HOLD	250		// ms past the touch: the swing made here ends, the actions of the host go on
#define NET_NPC_DUE_MAX		1100	// ms: a blow waits for the touch of its copy this long at most
#define NET_NPC_REACH		3.5		// m: a blow that waited does not reach a hero who has moved this far from the copy
#define NET_NPC_REACH_ADD	0.4		// COOP s49x: m over the "Dist" of the swing (the copy is a packet behind its NPC)
#define NET_NPC_SIDE_ADD	0.5		// COOP s49x: m to the side over the cone of the swing (the body of the hero, the slack)
#define NET_NPC_CONE_FROM	1.0		// COOP s49x: m: nearer every swing hits (the engine)
int iNetNpcMissLog = 0;		// COOP s49x
int iNetNpcPreLog = 0;		// COOP s49z
#define NET_NPC_PRE_MS		700		// COOP s49z: our blow broke the swing of a copy: the swing the host still tells waits this long
#define NET_NPC_THROW_MS	800		// COOP s50c: our dodge / feint threw a copy back: the actions of the host wait this long
#define NET_NPC_CORPSE_N	8		// COOP s50d: the dead copies that stay when the host gives their places to new NPC
#define NET_NPC_CORPSE_MS	100000	// COOP s50d: as single player (MOD_DEAD_CLEAR_TIME 100 s)
#define NET_NPC_REL_MS		500
object oNetNpcRel;			// COOP s46: host: <group> = 1 while that NPC group is an enemy of the puppets (set by us)
object oNetNpcH;			// host: k<N> = the index of the character, num
object oNetNpcs;			// client: gen, seen, n<k>: model, anim, sex, blade, h, x, y, z, ay, flags, act, chr

bool NetLand_NpcIsHost()
{
	if (Dedicated_IsOn()) { return false; }		// COOP s48: nobody plays on a dedicated server: every player keeps his own NPC
	if (bNCCoopSolo) { return bNCCoopSoloLead; }		// COOP s73: the leader of an own coop location sends his NPC to the others there
	return NetServer_IsStarted();
}

// a new duel (NetLand_OnStart)
void NetLand_NpcReset()
{
	NetLand_NpcDropAll();		// COOP s46: the copies of the last duel are not left with the name of the location
	DeleteAttribute(&oNetNpcH, "");
	oNetNpcH.num = 0;
	DeleteAttribute(&oNetNpcs, "");
	NetLand_NpcCalmAll();
	iNetNpcListAt = 0;
	iNetNpcStateAt = 0;
	iNetNpcHideAt = 0;
	iNetNpcRelAt = 0;
	iNetNpcMakeAt = 0;
	iNetNpcCopyRelAt = 0;
	NetLand_NpcHitQClear();		// COOP s49v
	NetLand_NpcCorpseDropAll();		// COOP s50d
}

// COOP s46l: the NPC groups that we made enemies of the players calm down (the relations stay in the CharactersGroups
// entity: before, a new duel only forgot the list, and the soldiers angered in the last duel attacked the players at once)
void NetLand_NpcCalmAll()
{
	aref aR;
	makearef(aR, oNetNpcRel);
	int iN = GetAttributesNum(aR);
	for (int i=0; i<iN; i++)
	{
		aref aE = GetAttributeN(aR, i);
		string sGr = GetAttributeName(aE);
		LAi_group_SetRelation(sGr, NET_LAND_GROUP, LAI_GROUP_NEITRAL);
		LAi_group_SetRelation(sGr, NET_LAND_GROUP_ALLY, LAI_GROUP_NEITRAL);
	}
	if (iN > 0) { Trace("COOP: land NPC: " + iN + " angry groups calmed down for the new duel"); }
	DeleteAttribute(&oNetNpcRel, "");
}

// a character of the single player in our location (not a player, a bot, the doll or a copy of an NPC of the host)
bool NetLand_NpcCandidate(int iChr)
{
	if (iChr < 0 || iChr >= TOTAL_CHARACTERS) { return false; }
	if (iChr == GetMainCharacterIndex()) { return false; }
	ref ch = &Characters[iChr];
	if (!IsEntity(ch)) { return false; }
	if (CheckAttribute(ch, "NetLandSkin")) { return false; }
	if (CheckAttribute(ch, "NetLandNpcPup")) { return false; }
	if (!CheckAttribute(ch, "location")) { return false; }
	if (ch.location != sNetLandLoc) { return false; }
	if (!CheckAttribute(ch, "model")) { return false; }
	if (ch.model == "") { return false; }
	return true;
}

// the location has been loaded (NetLand_AfterLoad): the host makes a new set, a client puts the copies there again
void NetLand_NpcAfterLoad()
{
	iNetNpcListAt = 0;
	iNetNpcStateAt = 0;
	iNetNpcHideAt = 0;
	if (NetLand_NpcIsHost())
	{
		iNetNpcGen++;
		if (iNetNpcGen > 60000) { iNetNpcGen = 1; }
		DeleteAttribute(&oNetNpcH, "");
		oNetNpcH.num = 0;
		return;
	}
	NetLand_NpcCorpseDropAll();		// COOP s50d: the bodies are gone with the old load
	if (bNCCoop) { NetLand_NpcSoloHidClear(); }		// s90h: the places of the last load are not for this one
	// the copies of the old load are gone with it
	aref aL;
	makearef(aL, oNetNpcs);
	int iN = GetAttributesNum(aL);
	for (int i=0; i<iN; i++)
	{
		aref aE = GetAttributeN(aL, i);
		if (CheckAttribute(aE, "chr")) { aE.chr = -1; }
	}
	if (CheckAttribute(&oNetNpcs, "seen")) { NetLand_NpcHideOwn(); return; }
	if (bNCCoop) { NetLand_NpcHideOwn(); }		// COOP s49h: the coop host may have no NPC here (no list comes): ours go anyway
}

// ================================================================================================
// HOST
// ================================================================================================
void NetLand_NpcScan()
{
	int iNum = sti(oNetNpcH.num);
	// COOP s46: the slot of an NPC that has gone (the game takes the bodies away and makes new soldiers) is free for a new
	// one: before, the list only grew, the new soldiers past 40 were never sent and fought the players unseen
	int k;
	string sK;
	for (k=0; k<iNum; k++)
	{
		sK = "k" + k;
		if (!CheckAttribute(&oNetNpcH, sK)) { continue; }
		int iOld = sti(oNetNpcH.(sK));
		if (iOld < 0) { continue; }
		if (NetLand_NpcCandidate(iOld)) { continue; }
		DeleteAttribute(&oNetNpcH, "c" + iOld);
		oNetNpcH.(sK) = -1;
	}
	for (int i=0; i<LAi_numloginedcharacters; i++)
	{
		int iChr = LAi_loginedcharacters[i];
		if (!NetLand_NpcCandidate(iChr)) { continue; }
		string sHas = "c" + iChr;
		if (CheckAttribute(&oNetNpcH, sHas)) { continue; }
		// COOP s46: a body gets no place: the places go to the living ones
		if (LAi_IsDead(&Characters[iChr])) { continue; }
		int kFree = -1;
		for (k=0; k<iNum; k++)
		{
			sK = "k" + k;
			if (!CheckAttribute(&oNetNpcH, sK)) { kFree = k; break; }
			if (sti(oNetNpcH.(sK)) < 0) { kFree = k; break; }
		}
		if (kFree < 0 && iNum < NET_NPC_MAX)
		{
			kFree = iNum;
			iNum++;
		}
		// COOP s46: the list is full: the place of the oldest body goes to the new NPC (the game makes new soldiers while
		// the bodies lie: the list was full of them, the new ones fought the players unseen). The copy of the body goes
		// on the clients (the new model, or "alive" at the place of a dead one: NetLand_OnNpcList / NetLand_OnNpcState)
		if (kFree < 0) { kFree = NetLand_NpcOldestBody(iNum); }
		if (kFree < 0) { continue; }
		sK = "k" + kFree;
		if (CheckAttribute(&oNetNpcH, sK))
		{
			int iWas = sti(oNetNpcH.(sK));
			if (iWas >= 0)
			{
				DeleteAttribute(&oNetNpcH, "c" + iWas);
				Trace("COOP: land NPC: the place " + kFree + " of a body goes to a new NPC (" + Characters[iChr].model + ")");
			}
		}
		DeleteAttribute(&oNetNpcH, "d" + kFree);
		DeleteAttribute(&oNetNpcH, "s" + kFree);		// its state goes at once
		oNetNpcH.(sHas) = kFree;
		oNetNpcH.(sK) = iChr;
	}
	oNetNpcH.num = iNum;
}

// COOP s46: the place of the body that has lain longest (NetLand_NpcStateNow keeps the time of the death), -1: none
int NetLand_NpcOldestBody(int iNum)
{
	int kBest = -1;
	int iBestT = 0;
	int iNowB = Net_GetTickCount();
	for (int k=0; k<iNum; k++)
	{
		int iC = NetLand_NpcHostChr(k);
		if (iC < 0) { continue; }
		if (!LAi_IsDead(&Characters[iC])) { continue; }
		int iAgo = 0;
		string sD = "d" + k;
		if (CheckAttribute(&oNetNpcH, sD)) { iAgo = iNowB - sti(oNetNpcH.(sD)); }
		if (iAgo < 0) { iAgo = 0; }
		if (kBest < 0 || iAgo > iBestT) { kBest = k; iBestT = iAgo; }
	}
	return kBest;
}

int NetLand_NpcHostChr(int k)
{
	string sK = "k" + k;
	if (!CheckAttribute(&oNetNpcH, sK)) { return -1; }
	int iChr = sti(oNetNpcH.(sK));
	if (iChr < 0 || iChr >= TOTAL_CHARACTERS) { return -1; }
	if (!IsEntity(&Characters[iChr])) { return -1; }
	return iChr;
}

string NetLand_NpcBlade(ref ch)
{
	string sB = GetCharacterEquipByGroup(ch, BLADE_ITEM_TYPE);
	if (sB == "unarmed") { return ""; }
	return sB;
}

void NetLand_NpcSendList()
{
	NetLand_NpcScan();
	if (bNCCoopSolo)		// COOP s73: the host knows who is who (the dialogs); the NPC go only to the other players there
	{
		NetClient_CoopSoloMapTick();
		if (iNCCoopSoloPeers <= 0) { return; }
	}
	int iNum = sti(oNetNpcH.num);
	if (iNum <= 0) { return; }
	int k = 0;
	while (k < iNum)
	{
		int iEnd = k + NET_NPC_LIST_CHUNK;
		if (iEnd > iNum) { iEnd = iNum; }
		int iCnt = 0;
		int j;
		for (j=k; j<iEnd; j++) { if (NetLand_NpcHostChr(j) >= 0) { iCnt++; } }
		if (iCnt > 0)
		{
			int iSMsg = NetClient_LandNewMsg(NSC_LAND_NPCLIST);
			NMAddWord(iSMsg, iNetNpcGen);
			NMAddByte(iSMsg, iNum);
			NMAddByte(iSMsg, iCnt);
			for (j=k; j<iEnd; j++)
			{
				int iChr = NetLand_NpcHostChr(j);
				if (iChr < 0) { continue; }
				ref ch = &Characters[iChr];
				float fX = 0.0;
				float fY = 0.0;
				float fZ = 0.0;
				float fAy = 0.0;
				GetCharacterPos(ch, &fX, &fY, &fZ);
				GetCharacterAy(ch, &fAy);
				string sAni = "man";
				if (CheckAttribute(ch, "model.animation")) { sAni = ch.model.animation; }
				string sSex = "man";
				if (CheckAttribute(ch, "sex")) { sSex = ch.sex; }
				float fH = 1.8;
				if (CheckAttribute(ch, "model.height")) { fH = stf(ch.model.height); }
				NMAddByte(iSMsg, j);
				NMAddString(iSMsg, ch.model, 24);
				NMAddString(iSMsg, sAni, 16);
				NMAddString(iSMsg, sSex, 8);
				NMAddString(iSMsg, NetLand_NpcBlade(ch), 20);
				NMAddFloat(iSMsg, fH);
				NMAddFloat(iSMsg, fX);
				NMAddFloat(iSMsg, fY);
				NMAddFloat(iSMsg, fZ);
				NMAddFloat(iSMsg, fAy);
			}
			NetClient_LandSend(iSMsg, false);
			NMDelete(iSMsg);
		}
		k = iEnd;
	}
}

float NetLand_NpcFAbs(float f)
{
	if (f < 0.0) { return 0.0 - f; }
	return f;
}

// the state of the NPC k now; true when it is not the one sent last time (bAll: every one)
bool NetLand_NpcStateNow(int k, bool bAll)
{
	int iChr = NetLand_NpcHostChr(k);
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
	string sDk = "d" + k;
	if (LAi_IsDead(ch))
	{
		iFl = iFl + 2;
		// COOP s46: the time of the death: the place of the oldest body goes to a new NPC when the list is full
		if (!CheckAttribute(&oNetNpcH, sDk)) { oNetNpcH.(sDk) = Net_GetTickCount(); }
	}
	else
	{
		sAct = NetLand_GetAnim(ch, 0);
		DeleteAttribute(&oNetNpcH, sDk);
		// COOP s46: angry with the players (NetLand_NpcRelations): the copy is an enemy of the hero of a client
		if (NetLand_NpcAngry(ch)) { iFl = iFl + 4; }
		// COOP s46: the health and the energy for the bars over the copy (percent; the energy by 5)
		iHP = makeint(LAi_GetCharacterRelHP(ch) * 100.0 + 0.5);
		iEny = makeint(LAi_GetCharacterRelEnergy(ch) * 20.0 + 0.5) * 5;
		if (iHP < 0) { iHP = 0; }
		if (iHP > 100) { iHP = 100; }
		if (iEny < 0) { iEny = 0; }
		if (iEny > 100) { iEny = 100; }
	}
	if (strlen(sAct) > 20) { sAct = ""; }
	string sS = "s" + k;
	bool bSend = bAll;
	if (!CheckAttribute(&oNetNpcH, sS + ".x")) { bSend = true; }
	else
	{
		float fD = NetLand_NpcFAbs(fX - stf(oNetNpcH.(sS).x)) + NetLand_NpcFAbs(fY - stf(oNetNpcH.(sS).y)) + NetLand_NpcFAbs(fZ - stf(oNetNpcH.(sS).z));
		if (fD > 0.02) { bSend = true; }
		if (NetLand_NpcFAbs(fAy - stf(oNetNpcH.(sS).ay)) > 0.03) { bSend = true; }
		if (sti(oNetNpcH.(sS).fl) != iFl) { bSend = true; }
		if (oNetNpcH.(sS).act != sAct) { bSend = true; }
		if (!CheckAttribute(&oNetNpcH, sS + ".hp")) { bSend = true; }
		else
		{
			if (sti(oNetNpcH.(sS).hp) != iHP) { bSend = true; }
			if (sti(oNetNpcH.(sS).eny) != iEny) { bSend = true; }
		}
	}
	if (CheckAttribute(&oNetNpcH, sS + ".fl"))
	{
		int iOldFl = sti(oNetNpcH.(sS).fl);
		int iOldF1 = iOldFl - (iOldFl / 2) * 2;
		int iNewF1 = iFl - (iFl / 2) * 2;
		if (iOldF1 != iNewF1) { Trace("COOP: land NPC " + k + " (" + ch.model + ") fight " + iNewF1 + ", action " + sAct); }
	}
	oNetNpcH.(sS).nx = fX;
	oNetNpcH.(sS).ny = fY;
	oNetNpcH.(sS).nz = fZ;
	oNetNpcH.(sS).nay = fAy;
	oNetNpcH.(sS).nfl = iFl;
	oNetNpcH.(sS).nact = sAct;
	oNetNpcH.(sS).nhp = iHP;
	oNetNpcH.(sS).neny = iEny;
	return bSend;
}

void NetLand_NpcAddState(int iSMsg, int k)
{
	string sS = "s" + k;
	aref aS;
	makearef(aS, oNetNpcH.(sS));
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
	NMAddByte(iSMsg, sti(aS.hp));		// COOP s46 (v114)
	NMAddByte(iSMsg, sti(aS.eny));
	NMAddString(iSMsg, aS.act, 20);
}

void NetLand_NpcSendStates(bool bAll)
{
	if (bNCCoopSolo) { if (iNCCoopSoloPeers <= 0) { return; } }		// COOP s73: nobody else in our own location
	int iNum = sti(oNetNpcH.num);
	if (iNum <= 0) { return; }
	int iList[NET_NPC_MAX];
	int iCnt = 0;
	int j;
	for (j=0; j<iNum; j++)
	{
		if (iCnt >= NET_NPC_MAX) { break; }
		if (NetLand_NpcStateNow(j, bAll)) { iList[iCnt] = j; iCnt++; }
	}
	int k = 0;
	while (k < iCnt)
	{
		int iEnd = k + NET_NPC_STATE_CHUNK;
		if (iEnd > iCnt) { iEnd = iCnt; }
		int iSMsg = NetClient_LandNewMsg(NSC_LAND_NPCSTATE);
		NMAddWord(iSMsg, iNetNpcGen);
		NMAddByte(iSMsg, iEnd - k);
		for (j=k; j<iEnd; j++) { NetLand_NpcAddState(iSMsg, iList[j]); }
		NetClient_LandSend(iSMsg, false);
		NMDelete(iSMsg);
		k = iEnd;
	}
}

// ================================================================================================
// SERVER: on to the others
// ================================================================================================
void NetServer_OnLandNpc(int wID, int iSub, int iMsg)
{
	int iGen = NMGetWord(iMsg);
	int iSMsg = NMCreate();
	NMAddByte(iSMsg, NC_LAND);
	int iCnt = 0;
	int i;
	if (iSub == NSC_LAND_NPCLIST)
	{
		int iTotal = NMGetByte(iMsg);
		iCnt = NMGetByte(iMsg);
		NMAddByte(iSMsg, NSC_LAND_NPCLIST_R);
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
		NMAddByte(iSMsg, NSC_LAND_NPCSTATE_R);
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
			NMAddByte(iSMsg, NMGetByte(iMsg));		// COOP s46 (v114): the health
			NMAddByte(iSMsg, NMGetByte(iMsg));		// the energy
			NMAddString(iSMsg, NMGetString(iMsg), 20);
		}
	}
	NetServer_LandSendOthers(wID, iSMsg, false);
	NMDelete(iSMsg);
}

// ================================================================================================
// CLIENT
// ================================================================================================
// our own NPC go out of the location: the ones of the host are shown instead
void NetLand_NpcHideOwn()
{
	int iHidden = 0;
	int i = 0;
	while (i < LAi_numloginedcharacters)
	{
		int iChr = LAi_loginedcharacters[i];
		if (NetLand_NpcCandidate(iChr) && !NetLand_NpcSoloKeep(iChr))		// COOP s72
		{
			NetLand_NpcSoloHid(iChr);		// COOP s73
			ChangeCharacterAddressGroup(&Characters[iChr], "none", "", "");
			// COOP s46: the character stays an entity of the location after it: the location holds 64 characters at most
			// ("Many characters in location"), the copies of the host past 31 were not made. The entity goes, the
			// character (its attributes) stays for the single player
			if (IsEntity(&Characters[iChr])) { DeleteCharacter(&Characters[iChr]); }
			iHidden++;
			// the list of the location is shorter now: the same place holds the next one
			if (i < LAi_numloginedcharacters)
			{
				if (LAi_loginedcharacters[i] != iChr) { continue; }
			}
		}
		i++;
	}
	if (iHidden > 0)
	{
		iNetNpcMakeAt = Net_GetTickCount() + NET_NPC_MAKE_WAIT_MS;		// COOP s46: their places are free after this frame
		Trace("COOP: land NPC: " + iHidden + " NPC of ours have gone, the ones of the host are shown");
	}
}

// COOP s72: in our own location of the coop (net\coop\CoopClient.c bNCCoopSolo) the people that our own game makes there stay:
// the townsfolk, the soldiers, the encounters (the location fantoms and the generated ones; the host does not send his own
// townsfolk there); the NPC of the host are characters of ours there too (CoopSoloK). The persistent characters of our game
// go: the host sends his own
bool NetLand_NpcSoloKeep(int iChr)
{
	if (!bNCCoopSolo) { return false; }
	if (!bNCCoopSoloLead) { return false; }		// COOP s73: the people of the leader come as copies
	if (CheckAttribute(&Characters[iChr], "CoopSoloK")) { return true; }
	if (iChr >= LOC_FANTOM_CHARACTERS) { return true; }
	// COOP s79: the townsfolk / the soldiers our game made (the host does not send his own, net\coop\CoopHost.c CoopSolo_NpcOk)
	// stay; a tavern / a fort has the people of the host (CoopPop_Make)
	if (CheckAttribute(&Characters[iChr], "CityType")) { if (!NetLand_NpcPopLoc(sNetLandLoc)) { return true; } }
	return false;
}

// COOP s79: the people of a tavern / a fort come from the host (net\coop\CoopHost.c CoopPop_LocIs is the same test)
bool NetLand_NpcPopLoc(string sLoc)
{
	int iL = FindLocation(sLoc);
	if (iL < 0) { return false; }
	if (CheckAttribute(&Locations[iL], "habitues")) { return true; }
	if (CheckAttribute(&Locations[iL], "type")) { if (Locations[iL].type == "fort") { return true; } }
	return false;
}

// COOP s73: a person of our own game that goes from our own location keeps its place: a new leader shows it again
// (net\coop\CoopClient.c NetClient_CoopSoloUnhide)
void NetLand_NpcSoloHid(int iChr)
{
	if (!bNCCoop) { return; }		// s90h: in the location of the host too: when he goes on and we stay (#stay) our people come back
	ref ch = &Characters[iChr];
	if (!CheckAttribute(ch, "location.group")) { return; }
	if (!CheckAttribute(ch, "location.locator")) { return; }
	ch.CoopSoloHid = sNetLandLoc;
	ch.CoopSoloHid.g = ch.location.group;
	ch.CoopSoloHid.l = ch.location.locator;
}

// s90h: the marks of NetLand_NpcSoloHid of the last load go (a fantom slot may hold another person now)
void NetLand_NpcSoloHidClear()
{
	for (int i=LOC_FANTOM_CHARACTERS; i<TOTAL_CHARACTERS; i++)
	{
		if (CheckAttribute(&Characters[i], "CoopSoloHid")) { DeleteAttribute(&Characters[i], "CoopSoloHid"); }
	}
}

// COOP s46: a copy goes away for good: its entity (a place of the location) and its character (the place in Characters)
void NetLand_NpcDropCopy(int iChr)
{
	if (iChr < 0 || iChr >= TOTAL_CHARACTERS) { return; }
	ref ch = &Characters[iChr];
	if (!CheckAttribute(ch, "NetLandNpcPup")) { return; }
	if (IsEntity(ch)) { iNetNpcMakeAt = Net_GetTickCount() + NET_NPC_MAKE_WAIT_MS; }		// COOP s46
	ChangeCharacterAddressGroup(ch, "none", "", "");
	if (IsEntity(ch)) { DeleteCharacter(ch); }
	DeleteAttribute(ch, "");
	ch.id = "0";
	ch.index = iChr;
}

// a new set of the host: the copies of the old one go away
void NetLand_NpcNewGen(int iGen)
{
	aref aL;
	makearef(aL, oNetNpcs);
	int iN = GetAttributesNum(aL);
	for (int i=0; i<iN; i++)
	{
		aref aE = GetAttributeN(aL, i);
		if (!CheckAttribute(aE, "chr")) { continue; }
		NetLand_NpcDropCopy(sti(aE.chr));
	}
	NetLand_NpcCorpseDropAll();		// COOP s50d
	DeleteAttribute(&oNetNpcs, "");
	oNetNpcs.gen = iGen;
	oNetNpcs.seen = 1;
	NetLand_NpcHitQClear();		// COOP s49v
	Trace("COOP: land NPC: the set " + iGen + " of the host");
}

int NetLand_NpcMake(int k)
{
	string sN = "n" + k;
	if (!CheckAttribute(&oNetNpcs, sN + ".model")) { return -1; }
	aref d;
	makearef(d, oNetNpcs.(sN));
	// COOP s46: the location holds 64 characters at most; the puppets of the players (32 now) and the bots come first
	if (LAi_numloginedcharacters >= NET_LAND_CHARS_MAX)
	{
		if (iNetNpcFullLog < 10) { iNetNpcFullLog++; Trace("COOP s49k: land NPC copy " + k + " (" + d.model + ") waits: " + LAi_numloginedcharacters + " characters in the location"); }
		return -1;
	}
	// COOP s46: a character taken out of the location keeps its place there until the end of the frame (the engine deletes
	// it later): the copies made at once after the NPC of ours had gone found the location full ("Many characters in
	// location"). The copies wait a little (NetLand_NpcMakePending makes them)
	int iNowMk = Net_GetTickCount();
	int iWaitMk = iNetNpcMakeAt - iNowMk;
	if (iWaitMk > 0 && iWaitMk < 5000) { return -1; }
	if (CheckAttribute(d, "failAt"))
	{
		int iFailAgo = iNowMk - sti(d.failAt);
		if (iFailAgo >= 0 && iFailAgo < NET_NPC_FAIL_MS) { return -1; }
	}
	string sId = "NetLandN_" + k;
	// COOP s46: an old copy with this id goes first: the new one is a clean character (like the puppets of the players)
	int iOldC = GetCharacterIndex(sId);
	if (iOldC >= 0)
	{
		bool bOldEnt = IsEntity(&Characters[iOldC]);
		NetLand_NpcDropCopy(iOldC);
		if (bOldEnt) { return -1; }		// its place in the location is free after this frame
	}
	int iChr = NPC_GenerateCharacter(sId, d.model, d.sex, d.anim, 10, PIRATE, 0, false);
	if (iChr < 0) { return -1; }
	ref ch = &Characters[iChr];
	ch.NetLandNpcPup = 1;
	ch.NetLandNpcK = k;
	ch.model.height = stf(d.h);
	DeleteAttribute(ch, "model.animfile");
	DeleteAttribute(ch, "NetLandBotAnim");
	DeleteAttribute(ch, "NetLandNpcDead");
	ch.RebirthPhantom = true;
	ch.name = "";
	ch.lastname = "";
	LAi_SetImmortal(ch, true);
	LAi_CharacterDisableDialog(ch);
	LAi_SetActorType(ch);
	SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "SetFightWOWeapon", false);
	LAi_group_MoveCharacter(ch, NET_NPC_GROUP);
	NetLand_NpcCopyRel();
	string sBl = d.blade;
	if (sBl != "")
	{
		if (GetItemIndex(sBl) >= 0)
		{
			GiveItem2Character(ch, sBl);
			EquipCharacterByItem(ch, sBl);
		}
	}
	ChangeCharacterAddressGroup(ch, sNetLandLoc, sNetLandEntryGroup, sNetLandEntryLocator);
	if (!IsEntity(ch))
	{
		// COOP s46: the engine has not made it (the location is full): the place in Characters goes back, another try later
		NetLand_NpcDropCopy(iChr);
		d.chr = -1;
		d.failAt = iNowMk;
		Trace("COOP: land NPC copy " + k + " (" + d.model + ") is not made: the location is full, " + LAi_numloginedcharacters + " logined");
		return -1;
	}
	DeleteAttribute(d, "failAt");
	SendMessage(ch, "lsl", MSG_CHARACTER_EX_MSG, "SetFightWOWeapon", false);
	TeleportCharacterToPosAy(ch, stf(d.x), stf(d.y), stf(d.z), stf(d.ay));
	d.chr = iChr;
	if (d.anim == "mushketer") { ch.NetLandNpcMushAt = iNowMk + 500; }		// COOP s49k: NetLand_NpcMushTick
	return iChr;
}

// COOP s46: the relations of the groups of the copies to our hero (the game changes them by itself: set again now and then)
void NetLand_NpcCopyRel()
{
	LAi_group_SetRelation(NET_NPC_GROUP, LAI_GROUP_PLAYER, LAI_GROUP_NEITRAL);
	LAi_group_SetRelation(NET_NPC_GROUP_ANGRY, LAI_GROUP_PLAYER, LAI_GROUP_ENEMY);
}

// COOP s46: a client: the copies that are not there yet (the location was full, the old ones were going) are made here,
// not only at the packets of the host (a standing NPC sends no state for 3 s)
void NetLand_NpcMakePending(int iNow)
{
	aref aL;
	makearef(aL, oNetNpcs);
	int iN = GetAttributesNum(aL);
	for (int i=0; i<iN; i++)
	{
		aref aE = GetAttributeN(aL, i);
		if (!CheckAttribute(aE, "model")) { continue; }
		string sName = GetAttributeName(aE);
		if (strlen(sName) < 2) { continue; }
		if (strcut(sName, 0, 0) != "n") { continue; }
		int k = sti(strcut(sName, 1, strlen(sName) - 1));
		if (NetLand_NpcPupChr(k) >= 0) { continue; }
		if (CheckAttribute(aE, "lt"))
		{
			int iStale = sti(aE.lt) - iNow;
			if (iStale > 0) { continue; }		// gone on the host (NetLand_NpcDropStale) until it is listed again
		}
		NetLand_NpcMake(k);
	}
}

// COOP s46: every copy goes (a new duel, the hero loads the location again): the copies left with the name of the location
// were logged into the next load by the game (with the NPC of ours: "many logined characters in location")
void NetLand_NpcDropAll()
{
	int iDropped = 0;
	for (int k=0; k<NET_NPC_MAX; k++)
	{
		int iC = GetCharacterIndex("NetLandN_" + k);
		if (iC < 0) { continue; }
		NetLand_NpcDropCopy(iC);
		iDropped++;
		string sN = "n" + k;
		if (CheckAttribute(&oNetNpcs, sN + ".chr")) { oNetNpcs.(sN).chr = -1; }
	}
	if (iDropped > 0) { Trace("COOP: land NPC: " + iDropped + " copies have gone"); }
}

int NetLand_NpcPupChr(int k)
{
	string sN = "n" + k;
	if (!CheckAttribute(&oNetNpcs, sN + ".chr")) { return -1; }
	int iChr = sti(oNetNpcs.(sN).chr);
	if (iChr < 0) { return -1; }
	if (!IsEntity(&Characters[iChr])) { return -1; }
	return iChr;
}

void NetLand_OnNpcList(int iMsg)
{
	int iGen = NMGetWord(iMsg);
	int iTotal = NMGetByte(iMsg);
	int iCnt = NMGetByte(iMsg);
	bool bUse = true;
	if (!bNetLandActive || !bNetLandLocReady || NetLand_NpcIsHost()) { bUse = false; }
	// COOP s49j: the coop: the NPC of another location of the host are not ours (his location came late: the NPC of the
	// jungle were put into our town)
	if (bNCCoop && !bNCCoopSolo)		// COOP s73: in an own location the sets are the ones of its leader
	{
		if (CheckAttribute(&NCCoopState, "LandSet")) { if (sti(NCCoopState.LandSet) != iGen) { bUse = false; } }
	}
	if (bUse)
	{
		bool bNew = true;
		if (CheckAttribute(&oNetNpcs, "gen")) { if (sti(oNetNpcs.gen) == iGen) { bNew = false; } }
		if (bNew)
		{
			NetLand_NpcNewGen(iGen);
			NetLand_NpcHideOwn();
		}
	}
	for (int i=0; i<iCnt; i++)
	{
		int k = NMGetByte(iMsg);
		string sModel = NMGetString(iMsg);
		string sAni = NMGetString(iMsg);
		string sSex = NMGetString(iMsg);
		string sBlade = NMGetString(iMsg);
		float fH = NMGetFloat(iMsg);
		float fX = NMGetFloat(iMsg);
		float fY = NMGetFloat(iMsg);
		float fZ = NMGetFloat(iMsg);
		float fAy = NMGetFloat(iMsg);
		if (!bUse) { continue; }
		string sN = "n" + k;
		bool bHad = CheckAttribute(&oNetNpcs, sN + ".model");
		// COOP s46: the host gives the slot of a gone NPC to a new one: another model is another copy
		if (bHad)
		{
			if (oNetNpcs.(sN).model != sModel || oNetNpcs.(sN).anim != sAni)
			{
				int iOldM = NetLand_NpcPupChr(k);
				if (iOldM >= 0) { if (!NetLand_NpcKeepCorpse(iOldM)) { NetLand_NpcDropCopy(iOldM); } }		// COOP s50d
				oNetNpcs.(sN).chr = -1;
			}
		}
		oNetNpcs.(sN).lt = Net_GetTickCount();
		oNetNpcs.(sN).model = sModel;
		oNetNpcs.(sN).anim = sAni;
		oNetNpcs.(sN).sex = sSex;
		oNetNpcs.(sN).blade = sBlade;
		oNetNpcs.(sN).h = fH;
		if (!bHad)
		{
			oNetNpcs.(sN).x = fX;
			oNetNpcs.(sN).y = fY;
			oNetNpcs.(sN).z = fZ;
			oNetNpcs.(sN).ay = fAy;
			oNetNpcs.(sN).chr = -1;
		}
		if (NetLand_NpcPupChr(k) < 0) { NetLand_NpcMake(k); }
	}
}

void NetLand_OnNpcState(int iMsg)
{
	int iGen = NMGetWord(iMsg);
	int iCnt = NMGetByte(iMsg);
	bool bUse = true;
	if (!bNetLandActive || !bNetLandLocReady || NetLand_NpcIsHost()) { bUse = false; }
	if (bUse)
	{
		if (!CheckAttribute(&oNetNpcs, "gen")) { bUse = false; }
		else { if (sti(oNetNpcs.gen) != iGen) { bUse = false; } }		// the list of this set comes first
	}
	for (int i=0; i<iCnt; i++)
	{
		int k = NMGetByte(iMsg);
		float fX = NMGetFloat(iMsg);
		float fY = NMGetFloat(iMsg);
		float fZ = NMGetFloat(iMsg);
		float fAy = NMGetFloat(iMsg);
		int iFl = NMGetByte(iMsg);
		int iHP = NMGetByte(iMsg);		// COOP s46 (v114)
		int iEny = NMGetByte(iMsg);
		string sAct = NMGetString(iMsg);
		if (!bUse) { continue; }
		string sN = "n" + k;
		if (!CheckAttribute(&oNetNpcs, sN + ".model")) { continue; }
		oNetNpcs.(sN).x = fX;
		oNetNpcs.(sN).y = fY;
		oNetNpcs.(sN).z = fZ;
		oNetNpcs.(sN).ay = fAy;
		int iChr = NetLand_NpcPupChr(k);
		int iDeadS = (iFl / 2) - (iFl / 4) * 2;
		if (iChr >= 0 && iDeadS == 0 && CheckAttribute(&Characters[iChr], "NetLandNpcDead"))
		{
			if (!NetLand_NpcKeepCorpse(iChr)) { NetLand_NpcDropCopy(iChr); }		// COOP s46: the NPC of the host lives again: a new copy (s50d: the body stays)
			oNetNpcs.(sN).chr = -1;
			iChr = -1;
		}
		if (iChr < 0) { iChr = NetLand_NpcMake(k); }
		if (iChr < 0) { continue; }
		// COOP s38: the way from the place of the copy now to the new one takes the time between the packets
		int iNowS = Net_GetTickCount();
		int iDur = NET_NPC_STATE_MS;
		if (CheckAttribute(&oNetNpcs, sN + ".t")) { iDur = iNowS - sti(oNetNpcs.(sN).t); }
		if (iDur < 40) { iDur = 40; }
		if (iDur > 300) { iDur = 300; }
		float fSX = fX;
		float fSY = fY;
		float fSZ = fZ;
		float fSAy = fAy;
		if (GetCharacterPos(&Characters[iChr], &fSX, &fSY, &fSZ)) { GetCharacterAy(&Characters[iChr], &fSAy); }
		oNetNpcs.(sN).sx = fSX;
		oNetNpcs.(sN).sz = fSZ;
		oNetNpcs.(sN).say = fSAy;
		oNetNpcs.(sN).t = iNowS;
		oNetNpcs.(sN).dur = iDur;
		NetLand_NpcApply(&Characters[iChr], iFl, sAct, iHP, iEny);
	}
}

// the fight mode, the death and the animation of the copy (like the puppet of a bot: NetLand_OnBotState)
void NetLand_NpcApply(ref ch, int iFl, string sAct, int iHP, int iEny)
{
	if (!IsEntity(ch)) { return; }
	// COOP s46: the bars over the copy show the health and the energy of the NPC of the host (LAi_fightparams.c)
	ch.NetLandNpcHP = makefloat(iHP) / 100.0;
	ch.NetLandNpcEny = makefloat(iEny) / 100.0;
	int iDead = (iFl / 2) - (iFl / 4) * 2;
	if (iDead == 1)
	{
		if (CheckAttribute(ch, "NetLandNpcDead")) { return; }
		ch.NetLandNpcDead = 1;
		CharacterPlayAction(ch, "");
		DeleteAttribute(ch, "NetLandBotAnim");
		SetCharacterTask_Dead(ch);
		NetLand_NpcRagdoll(ch);		// s87: the mod "physhit"
		return;
	}
	if (CheckAttribute(ch, "NetLandNpcDead")) { return; }
	// COOP s46: the NPC of the host is angry with the players: the copy is an enemy of our hero (the game aims the blows of
	// the hero at it and draws its bars); calm again, it is neutral
	int iAngry = (iFl / 4) - (iFl / 8) * 2;
	string sGrp = NET_NPC_GROUP;
	if (iAngry == 1) { sGrp = NET_NPC_GROUP_ANGRY; }
	string sGrpNow = "";
	if (CheckAttribute(ch, "chr_ai.group")) { sGrpNow = ch.chr_ai.group; }
	if (sGrpNow != sGrp)
	{
		LAi_group_MoveCharacter(ch, sGrp);
		NetLand_NpcCopyRel();
		Trace("COOP: land NPC copy " + ch.NetLandNpcK + " angry " + iAngry);
	}
	// COOP s49v: the copy plays the swing of a blow that came without it (NetLand_NpcSwingNow): the actions of the host wait until
	// its blade has got to our hero (NetLand_NpcSwingDone plays the last one); a hit reaction breaks it
	ch.NetLandNpcLastAct = sAct;
	ch.NetLandNpcLastFl = iFl;
	// COOP s50c: our dodge / feint has thrown the copy back here (NetLand_NpcThrowBack): the actions of the host wait
	if (CheckAttribute(ch, "NetLandNpcThrowTill"))
	{
		if (Net_GetTickCount() < sti(ch.NetLandNpcThrowTill)) { return; }
		DeleteAttribute(ch, "NetLandNpcThrowTill");
	}
	if (CheckAttribute(ch, "NetLandNpcSwingTill"))
	{
		bool bSwHold = true;
		if (findSubStr(sAct, "hit_", 0) == 0) { bSwHold = false; }
		if (Net_GetTickCount() >= sti(ch.NetLandNpcSwingTill)) { bSwHold = false; }
		if (bSwHold) { return; }
		DeleteAttribute(ch, "NetLandNpcSwingTill");
	}
	// COOP s49z: our blow broke the swing of the copy here (NetLand_NpcPreReact): the actions the host tells before he took our
	// blow wait; his reaction (hit / block / dodge) goes on at once, the same hit reaction is not played twice
	if (CheckAttribute(ch, "NetLandNpcHitTill"))
	{
		bool bPreHold = true;
		if (Net_GetTickCount() >= sti(ch.NetLandNpcHitTill)) { bPreHold = false; }
		if (findSubStr(sAct, "hit_", 0) == 0) { bPreHold = false; }
		if (findSubStr(sAct, "block", 0) == 0) { bPreHold = false; }
		if (findSubStr(sAct, "parry", 0) == 0) { bPreHold = false; }
		if (bPreHold) { return; }
		DeleteAttribute(ch, "NetLandNpcHitTill");
		if (findSubStr(sAct, "hit_attack", 0) == 0)
		{
			string sPreCur = "";
			if (CheckAttribute(ch, "NetLandBotAnim")) { sPreCur = ch.NetLandBotAnim; }
			if (findSubStr(sPreCur, "hit_attack", 0) == 0) { ch.NetLandBotAnim = sAct; }
		}
	}
	int iFight = iFl - (iFl / 2) * 2;
	// COOP s38: a soldier that fights the host stood still here: its blows need the fight mode of the copy (the host may not
	// tell it while the swing goes)
	if (NetLand_NpcFightAct(sAct)) { iFight = 1; }
	int iWasF = -1;
	if (CheckAttribute(ch, "NetLandNpcF")) { iWasF = sti(ch.NetLandNpcF); }
	if (iWasF != iFight)
	{
		ch.NetLandNpcF = iFight;
		Trace("COOP: land NPC copy " + ch.NetLandNpcK + " fight " + iFight + ", action " + sAct);
	}
	// COOP s46: the game changes the fight mode only while no action of the script plays (like the puppets of the bots,
	// NetLand_OnBotState): the blows played at once held the copy out of the fight ("game says 0" every packet), it swung
	// an empty hand. The actions wait for the blade 1.5 s at most
	int iEngF = 0;
	if (SendMessage(ch, "ls", MSG_CHARACTER_EX_MSG, "IsFightMode") != 0) { iEngF = 1; }
	if (iEngF != iFight)
	{
		int iNowW = Net_GetTickCount();
		if (!CheckAttribute(ch, "NetLandFWait")) { ch.NetLandFWait = iNowW; }
		int iWaitF = iNowW - sti(ch.NetLandFWait);
		bool bWaitF = false;
		if (iWaitF >= 0 && iWaitF < 1500) { bWaitF = true; }
		if (bWaitF && CheckAttribute(ch, "NetLandBotAnim")) { CharacterPlayAction(ch, ""); DeleteAttribute(ch, "NetLandBotAnim"); }
		NetLand_PuppetFight(ch, iFight);
		iEngF = 0;
		if (SendMessage(ch, "ls", MSG_CHARACTER_EX_MSG, "IsFightMode") != 0) { iEngF = 1; }
		if (iEngF != iFight && iFight == 1) { NetLand_NpcMushDiag(ch); }		// COOP s50h
		if (iEngF == iFight) { DeleteAttribute(ch, "NetLandFWait"); }
		if (iEngF != iFight && bWaitF) { return; }		// the next packet tries again
	}
	else { DeleteAttribute(ch, "NetLandFWait"); }
	if (findSubStr(sAct, "death", 0) == 0) { sAct = ""; }
	string sCur = "";
	if (CheckAttribute(ch, "NetLandBotAnim")) { sCur = ch.NetLandBotAnim; }
	if (sAct != "" && sAct != sCur)
	{
		ch.NetLandBotAnim = sAct;
		CharacterPlayAction(ch, sAct);
		// COOP s49v: the start of the swing on our screen (NetLand_NpcSwingDue)
		if (findSubStr(sAct, "attack", 0) == 0) { ch.NetLandNpcAtkAt = Net_GetTickCount(); ch.NetLandNpcAtkN = sAct; }
	}
}

// the copies go to the places of the host smoothly (like NetLand_BotSmooth)
void NetLand_NpcSmooth()
{
	int iNowM = Net_GetTickCount();		// COOP s38
	aref aL;
	makearef(aL, oNetNpcs);
	int iN = GetAttributesNum(aL);
	for (int i=0; i<iN; i++)
	{
		aref aE = GetAttributeN(aL, i);
		if (!CheckAttribute(aE, "chr")) { continue; }
		int iChr = sti(aE.chr);
		if (iChr < 0) { continue; }
		ref ch = &Characters[iChr];
		if (!IsEntity(ch)) { continue; }
		if (CheckAttribute(ch, "NetLandNpcDead")) { continue; }
		// COOP s49v: the swing made here is over
		if (CheckAttribute(ch, "NetLandNpcSwingTill")) { if (iNowM >= sti(ch.NetLandNpcSwingTill)) { NetLand_NpcSwingDone(ch); } }
		// COOP s49z: the hit reaction played here is over: the last state of the host
		if (CheckAttribute(ch, "NetLandNpcHitTill")) { if (iNowM >= sti(ch.NetLandNpcHitTill)) { DeleteAttribute(ch, "NetLandNpcHitTill"); NetLand_NpcSwingDone(ch); } }
		float fX = 0.0;
		float fY = 0.0;
		float fZ = 0.0;
		float fAy = 0.0;
		if (!GetCharacterPos(ch, &fX, &fY, &fZ)) { continue; }
		GetCharacterAy(ch, &fAy);
		float fTX = stf(aE.x);
		float fTY = stf(aE.y);
		float fTZ = stf(aE.z);
		float fTAy = stf(aE.ay);
		float fD = sqrt((fTX - fX) * (fTX - fX) + (fTZ - fZ) * (fTZ - fZ));
		float fDAy = fTAy - fAy;
		while (fDAy > 3.14159265) { fDAy = fDAy - 6.2831853; }
		while (fDAy < -3.14159265) { fDAy = fDAy + 6.2831853; }
		if (fD < 0.02 && fDAy < 0.02 && fDAy > -0.02) { continue; }
		// COOP s38: along the way from the place at the packet to the new place, by the time (NetLand_OnNpcState)
		float fNX = fTX;
		float fNZ = fTZ;
		float fNAy = fTAy;
		if (fD <= 3.0 && CheckAttribute(aE, "t") && CheckAttribute(aE, "sx"))
		{
			float fA = makefloat(iNowM - sti(aE.t)) / makefloat(sti(aE.dur));
			if (fA < 0.0) { fA = 0.0; }
			if (fA > 1.0) { fA = 1.0; }
			float fSX = stf(aE.sx);
			float fSZ = stf(aE.sz);
			float fSAy = stf(aE.say);
			float fSDAy = fTAy - fSAy;
			while (fSDAy > 3.14159265) { fSDAy = fSDAy - 6.2831853; }
			while (fSDAy < -3.14159265) { fSDAy = fSDAy + 6.2831853; }
			fNX = fSX + (fTX - fSX) * fA;
			fNZ = fSZ + (fTZ - fSZ) * fA;
			fNAy = fSAy + fSDAy * fA;
		}
		if (TeleportCharacterToPosAy(ch, fNX, fTY, fNZ, fNAy)) { NetLand_FloorFix(ch, fTY, fNAy); }
	}
}

// COOP s46: a client: the host lists its NPC every 3 s; a slot not listed for 7 s has gone there (its NPC taken away)
void NetLand_NpcDropStale(int iNow)
{
	aref aL;
	makearef(aL, oNetNpcs);
	int iN = GetAttributesNum(aL);
	for (int i=0; i<iN; i++)
	{
		aref aE = GetAttributeN(aL, i);
		if (!CheckAttribute(aE, "lt")) { continue; }
		if (!CheckAttribute(aE, "chr")) { continue; }
		if (sti(aE.chr) < 0) { continue; }
		int iAgo = iNow - sti(aE.lt);
		if (iAgo >= 0 && iAgo < 7000) { continue; }
		Trace("COOP: land NPC copy " + GetAttributeName(aE) + " has gone on the host");
		NetLand_NpcDropCopy(sti(aE.chr));
		aE.chr = -1;
		aE.lt = iNow + 600000;		// not again until the host lists it (the list sets the time)
	}
}

// COOP s46: the host: an NPC that is an enemy of the hero of the host (the host has angered it: a blow, the alarm of the
// soldiers) is an enemy of every player: its group fights the groups of the puppets. Once the game calms it down for the
// host, it calms down for the players too (only the relations that we have set are turned back)
bool NetLand_NpcAngry(ref ch)
{
	ref mc = GetMainCharacter();
	if (!IsEntity(mc)) { return false; }
	if (LAi_IsDead(ch)) { return false; }
	return LAi_group_IsEnemy(ch, mc);
}

void NetLand_NpcRelations()
{
	if (!CheckAttribute(&oNetNpcH, "num")) { return; }
	object oG;
	int iNum = sti(oNetNpcH.num);
	for (int k=0; k<iNum; k++)
	{
		int iChr = NetLand_NpcHostChr(k);
		if (iChr < 0) { continue; }
		ref ch = &Characters[iChr];
		if (!CheckAttribute(ch, "chr_ai.group")) { continue; }
		string sG = ch.chr_ai.group;
		if (sG == "" || sG == LAI_GROUP_PLAYER || sG == NET_LAND_GROUP || sG == NET_LAND_GROUP_ALLY) { continue; }
		if (NetLand_NpcAngry(ch)) { oG.(sG) = 1; }
		else { if (!CheckAttribute(&oG, sG)) { oG.(sG) = 0; } }
	}
	aref aG;
	makearef(aG, oG);
	int iN = GetAttributesNum(aG);
	for (int i=0; i<iN; i++)
	{
		aref aE = GetAttributeN(aG, i);
		string sGr = GetAttributeName(aE);
		bool bSet = CheckAttribute(&oNetNpcRel, sGr);
		if (sti(GetAttributeValue(aE)) == 1)
		{
			if (bSet) { continue; }
			oNetNpcRel.(sGr) = 1;
			LAi_group_SetRelation(sGr, NET_LAND_GROUP, LAI_GROUP_ENEMY);
			LAi_group_SetRelation(sGr, NET_LAND_GROUP_ALLY, LAI_GROUP_ENEMY);
			Trace("COOP: land NPC group " + sGr + " is angry: it fights the players too");
		}
		else
		{
			if (!bSet) { continue; }
			DeleteAttribute(&oNetNpcRel, sGr);
			LAi_group_SetRelation(sGr, NET_LAND_GROUP, LAI_GROUP_NEITRAL);
			LAi_group_SetRelation(sGr, NET_LAND_GROUP_ALLY, LAI_GROUP_NEITRAL);
			Trace("COOP: land NPC group " + sGr + " has calmed down");
		}
	}
}

// every NET_LAND_SMOOTH ms (NetLand_Smooth)
void NetLand_NpcTick(int iNow)
{
	if (!bNetLandLocReady) { return; }
	int iDfN = NetLand_HeroDefence();		// COOP s49o: the dodge / the block of the last moments
	if (iDfN == 2 || iDfN == 3) { iNetNpcDodgeAt = iNow; }
	if (iDfN == 1) { iNetNpcBlockAt = iNow; }
	if (iDfN == 3) { iNetNpcFeintAt = iNow; }		// COOP s49s
	if (bNetNpcHitWait)		// COOP s49n
	{
		int iHitW = iNow - iNetNpcHitAt;
		if (iHitW < 0 || iHitW >= NET_NPC_HIT_WAIT_MS) { NetLand_NpcHitFlush(); }
	}
	NetLand_NpcHitQueue(iNow);		// COOP s49v
	NetLand_NpcCorpseTick(iNow);		// COOP s50d
	if (!bNetClientConnected) { return; }
	int iAgo;
	if (NetLand_NpcIsHost())
	{
		iAgo = iNow - iNetNpcListAt;
		if (iNetNpcListAt == 0 || iAgo < 0 || iAgo >= NET_NPC_LIST_MS)
		{
			iNetNpcListAt = iNow;
			iNetNpcStateAt = iNow;
			NetLand_NpcSendList();
			NetLand_NpcSendStates(true);		// all of them now and then (a lost packet)
		}
		iAgo = iNow - iNetNpcStateAt;
		if (iAgo < 0 || iAgo >= NET_NPC_STATE_MS)
		{
			iNetNpcStateAt = iNow;
			NetLand_NpcSendStates(false);
		}
		iAgo = iNow - iNetNpcRelAt;
		if (iAgo < 0 || iAgo >= NET_NPC_REL_MS)
		{
			iNetNpcRelAt = iNow;
			NetLand_NpcRelations();
		}
		return;
	}
	if (!CheckAttribute(&oNetNpcs, "seen"))
	{
		if (!bNCCoop) { return; }		// no host (a dedicated server): our own NPC stay
		// COOP s49h: the coop host has no NPC in this location (no list came): the NPC of our own location (bandits of the
		// jungle, made by our game alone) go, else they fought us unseen by the host
		iAgo = iNow - iNetNpcHideAt;
		if (iAgo < 0 || iAgo >= NET_NPC_HIDE_MS) { iNetNpcHideAt = iNow; NetLand_NpcHideOwn(); }
		return;
	}
	iAgo = iNow - iNetNpcHideAt;
	if (iAgo < 0 || iAgo >= NET_NPC_HIDE_MS)
	{
		iNetNpcHideAt = iNow;
		NetLand_NpcHideOwn();
		NetLand_NpcDropStale(iNow);
	}
	// COOP s46: the game changes the relations of the groups by itself (a blow, a death): the ones of the copies again
	iAgo = iNow - iNetNpcCopyRelAt;
	if (iAgo < 0 || iAgo >= 2000)
	{
		iNetNpcCopyRelAt = iNow;
		NetLand_NpcCopyRel();
	}
	NetLand_NpcMakePending(iNow);		// COOP s46
	NetLand_NpcMushTick(iNow);		// COOP s49k
	NetLand_NpcSmooth();
}

// ================================================================================================
// COOP s38: THE FIGHT WITH THE NPC
// ================================================================================================
// an action of the fight (the copy has to be in the fight mode to play it)
bool NetLand_NpcFightAct(string sAct)
{
	if (sAct == "") { return false; }
	if (findSubStr(sAct, "attack", 0) == 0) { return true; }
	if (findSubStr(sAct, "fight", 0) == 0) { return true; }
	if (findSubStr(sAct, "hit_", 0) == 0) { return true; }
	if (findSubStr(sAct, "block", 0) == 0) { return true; }
	if (findSubStr(sAct, "parry", 0) == 0) { return true; }
	if (findSubStr(sAct, "recoil", 0) == 0) { return true; }
	if (findSubStr(sAct, "Shot", 0) == 0) { return true; }
	if (findSubStr(sAct, "ns_shot", 0) == 0) { return true; }		// s88
	return false;
}

// the host: a character of the single player here (a soldier, a citizen...), not a player, a bot or a copy
bool NetLand_NpcIsLocalNpc(aref chr)
{
	if (!NetLand_NpcIsHost()) { return false; }
	if (!CheckAttribute(chr, "index")) { return false; }
	return NetLand_NpcCandidate(sti(chr.index));
}

// COOP s46: a character of the single player of our own machine (the host, or anybody when no host is in the game)
bool NetLand_NpcIsOwnNpc(aref chr)
{
	if (!CheckAttribute(chr, "index")) { return false; }
	return NetLand_NpcCandidate(sti(chr.index));
}

// the host: an NPC has hit the puppet of the player wVictim (iKind 0 a blade, 1 a shot)
void NetLand_NpcHitPlayer(aref attack, aref enemy, int wVictim, float fDmg, float fDmgB, bool bBlocked, bool bBreak, int iKind)
{
	if (wVictim < 0 || wVictim >= NET_MAXPLAYERS) { return; }
	if (CheckAttribute(enemy, "NetLandDead")) { if (sti(enemy.NetLandDead)) { return; } }
	bool bSrv = NetServer_IsStarted();		// COOP s73: the leader of an own coop location is a client: the blow goes through the host
	if (bSrv)
	{
		if (!sti(NSClients[wVictim].Use) || !sti(NSClients[wVictim].InGame)) { return; }
		if (CheckAttribute(&NSClients[wVictim], "LandDead")) { if (sti(NSClients[wVictim].LandDead)) { return; } }
	}
	int iD = makeint(fDmg + 0.5);
	int iDB = makeint(fDmgB + 0.5);
	if (iD <= 0 && iDB <= 0) { return; }
	if (iDB > iD) { iDB = iD; }
	int iView = 0;
	if (bBlocked) { iView = 1; }
	if (bBreak) { iView = iView + 4; }
	// COOP s49v: the NPC (its place + 1 in the high byte) and the kind of its swing (bits 4..6): the player takes the blow when the
	// blade of its copy gets to his hero (NetLand_NpcHitSched)
	if (iKind == 0 && CheckAttribute(attack, "index"))
	{
		string sHC = "c" + sti(attack.index);
		if (CheckAttribute(&oNetNpcH, sHC))
		{
			int kHC = sti(oNetNpcH.(sHC));
			int iAtkHC = sti(attack.index);
			string sAnHC = NetLand_GetAnim(&Characters[iAtkHC], 0);
			int iTyHC = NetLand_NpcSwingType(sAnHC);
			if (kHC >= 0 && kHC < NET_NPC_MAX) { iView = iView + iTyHC * 16 + (kHC + 1) * 256; }
		}
	}
	int iSMsg;
	if (!bSrv)
	{
		iSMsg = NetClient_LandNewMsg(NSC_LAND_NPCHITP);
		NMAddClientID(iSMsg, wVictim);
		NMAddWord(iSMsg, iD);
		NMAddWord(iSMsg, iDB);
		NMAddWord(iSMsg, iView);
		NMAddByte(iSMsg, iKind);
		NetClient_LandSend(iSMsg, true);
		NMDelete(iSMsg);
		Trace("COOP s73: land NPC " + attack.model + " of our own location hits " + wVictim + ": " + iD + "/" + iDB + " kind " + iKind);
		return;
	}
	iSMsg = NMCreate();
	NMAddByte(iSMsg, NC_LAND);
	NMAddByte(iSMsg, NSC_LAND_NPCHIT_R);
	NMAddWord(iSMsg, iD);
	NMAddWord(iSMsg, iDB);
	NMAddWord(iSMsg, iView);
	NMAddByte(iSMsg, iKind);
	NetServer_SendMessage(wVictim, iSMsg, true);
	NMDelete(iSMsg);
	Trace("COOP: land NPC " + attack.model + " hits " + wVictim + ": " + iD + "/" + iDB + " kind " + iKind);
}

// COOP s49n: the blow of an NPC of the host waits up to NET_NPC_HIT_WAIT_MS for the swing of its copy here: the host is ahead,
// the hit came while the copy only began to swing and the block of the hero was not seen (the hit animation in the block).
// The touch of the copy (Land.c NetLand_BladeHit) takes it with the block of the game; no touch: as before
#define NET_NPC_HIT_WAIT_MS		600
#define NET_NPC_TOUCH_MS		400
bool bNetNpcHitWait = false;
int iNetNpcHitD = 0;
int iNetNpcHitDB = 0;
int iNetNpcHitView = 0;
int iNetNpcHitAt = 0;
int iNetNpcTouchAt = -100000;
bool bNetNpcTouchBlk = false;

// a player: an NPC of the host has hit us
int iNetNpcDropLog = 0;
void NetLand_OnNpcHit(int iMsg)
{
	int iDmg = NMGetWord(iMsg);
	int iDmgB = NMGetWord(iMsg);
	int iView = NMGetWord(iMsg);
	int iKind = NMGetByte(iMsg);
	// s87: an NPC did no damage in the test 7:44 and nothing was in the log: why a blow is dropped
	bool bNpcDrop = false;
	if (!bNetLandActive || bNetLandDead || !bNetLandLocReady) { bNpcDrop = true; }
	if (NetLand_Protected()) { bNpcDrop = true; }
	if (iNetNpcDropLog < 30)
	{
		iNetNpcDropLog++;
		Trace("COOP s87: land the blow of an NPC came: " + iDmg + "/" + iDmgB + " view " + iView + " kind " + iKind + ", dropped " + bNpcDrop + " (active " + bNetLandActive + ", dead " + bNetLandDead + ", ready " + bNetLandLocReady + ", protect " + (iNetLandProtectUntil - Net_GetTickCount()) + " ms)");
	}
	if (bNpcDrop) { return; }
	// COOP s49v: the host names the NPC (its place + 1 in the high byte) and the kind of its swing (bits 4..6): the blow lands when
	// the blade of its copy gets to our hero here; an old host sends 0 there: at once, as s49o
	int iKH = iView / 256 - 1;
	int iTyH = (iView / 16) - (iView / 128) * 8;
	int iVLow = iView - (iView / 16) * 16;
	if (iKind == 0 && iKH >= 0) { NetLand_NpcHitSched(iKH, iTyH, iDmg, iDmgB, iVLow); return; }
	NetLand_NpcHitApply(iDmg, iDmgB, iVLow, iKind);
}

// the copy of an NPC has touched our hero (bBlk: the game says he has blocked it)
void NetLand_NpcCopyTouch(bool bBlk)
{
	if (bNetNpcHitWait)
	{
		bNetNpcHitWait = false;
		NetLand_NpcHitNow(iNetNpcHitD, iNetNpcHitDB, bBlk);
		return;
	}
	iNetNpcTouchAt = Net_GetTickCount();
	bNetNpcTouchBlk = bBlk;
}

// no swing of the copy has come: the blow goes as before
void NetLand_NpcHitFlush()
{
	if (!bNetNpcHitWait) { return; }
	bNetNpcHitWait = false;
	NetLand_NpcHitApply(iNetNpcHitD, iNetNpcHitDB, iNetNpcHitView, 0);
}

// the blow at the touch of the copy: the game has played the hit / the block of the hero already, the damage is ours
void NetLand_NpcHitNow(int iDmg, int iDmgB, bool bBlk)
{
	if (!bNetLandActive || bNetLandDead || !bNetLandLocReady) { return; }
	if (NetLand_Protected()) { return; }
	ref mc = GetMainCharacter();
	if (bBlk)
	{
		if (iDmgB > 0)
		{
			float fHPB = LAi_GetCharacterHP(mc) - makefloat(iDmgB);
			if (fHPB < 0.0) { fHPB = 0.0; }
			LAi_SetHP(mc, fHPB, LAi_GetCharacterMaxHP(mc));
		}
	}
	else
	{
		if (iDmg <= 0) { return; }
		LAi_ApplyCharacterDamage(mc, iDmg);
	}
	Trace("COOP s49n: land an NPC hits us at the swing of its copy: " + iDmg + "/" + iDmgB + " blocked " + bBlk + " hp " + LAi_GetCharacterHP(mc));
	if (LAi_GetCharacterHP(mc) < 1.0) { NetLand_LocalDie(DST_INVALID); }
}

void NetLand_NpcHitApply(int iDmg, int iDmgB, int iView, int iKind)
{
	if (!bNetLandActive || bNetLandDead || !bNetLandLocReady) { return; }
	if (NetLand_Protected()) { return; }
	ref mc = GetMainCharacter();
	int iOwn = 0;
	if (iKind == 0)
	{
		// COOP s49o: the dodge / the block of the last moments; s49w: and of all the time the blow waited for the swing of its copy
		iOwn = NetLand_NpcDefWin(iNetNpcHitWaitMs);
	}
	if (iOwn == 2 || iOwn == 3)		// a dodge, a feint
	{
		Trace("COOP s49o: land the blow of an NPC is dodged: " + iDmg + " (" + iOwn + "), it waited " + iNetNpcHitWaitMs + " ms");
		// COOP s49s: the host throws his NPC back (hit_parry / hit_feint), the feint strikes back as between the players
		if (bNCCoop)
		{
			NetLand_NpcThrowBack(iOwn);		// COOP s50c: the copy is thrown back on our screen at once
			if (iOwn == 3)
			{
				NetLand_HeroCounter();
				NetLand_SendHitRes(NetLand_NpcHitResId(), NET_LANDRES_FEINT);		// COOP s49v: the NPC of the blow
			}
			else { NetLand_SendHitRes(NetLand_NpcHitResId(), NET_LANDRES_PARRY); }
		}
		return;
	}
	bool bBreak = false;
	int iV4 = iView / 4;
	if (iV4 - (iV4 / 2) * 2 == 1) { bBreak = true; }
	bool bBlk = false;
	if (iKind == 0 && !bBreak)
	{
		if (iOwn == 1) { bBlk = true; }
		if (iView - (iView / 2) * 2 == 1) { bBlk = true; }
	}
	if (bBlk)
	{
		LAi_CharacterPlaySound(mc, "fgt_collision");
		NetLand_HeroFightReact(14, 0, "block_hit", NET_LAND_T_BLOCKHIT);
		if (iDmgB > 0)
		{
			float fHPB = LAi_GetCharacterHP(mc) - makefloat(iDmgB);
			if (fHPB < 0.0) { fHPB = 0.0; }
			LAi_SetHP(mc, fHPB, LAi_GetCharacterMaxHP(mc));
		}
	}
	else
	{
		if (iDmg <= 0) { return; }
		LAi_ApplyCharacterDamage(mc, iDmg);
		if (LAi_GetCharacterHP(mc) >= 1.0)
		{
			if (iKind == 1) { NetLand_HeroFightReact(12, 0, "hit_fire", NET_LAND_T_HIT); }
			else
			{
				int iHV = rand(2);
				NetLand_HeroFightReact(8, iHV, "hit_attack_" + (iHV + 1), NET_LAND_T_HIT);
			}
		}
	}
	Trace("COOP: land an NPC hits us: " + iDmg + "/" + iDmgB + " kind " + iKind + " blocked " + bBlk + " hp " + LAi_GetCharacterHP(mc));
	if (LAi_GetCharacterHP(mc) < 1.0) { NetLand_LocalDie(DST_INVALID); }
}

// ================================================================================================
// COOP s49v: THE BLOW OF AN NPC LANDS WHEN THE BLADE OF ITS COPY GETS TO OUR HERO HERE
// ================================================================================================
// The host takes the blow at the touch on its machine and sends it at once; the copy here began that swing a packet later or not
// at all (the same blow again keeps the name of the action: the copy did not play it anew; a lost packet): the hit came before the
// swing was seen, the block / the dodge were too late. The host names the NPC and the kind of its swing (NetLand_OnNpcHit): the
// blow waits for the touch of the blade of the copy (its swing on the screen, or one made now); the block / the dodge of our hero
// at that moment count (NetLand_NpcHitApply)
void NetLand_NpcHitSched(int k, int iTy, int iDmg, int iDmgB, int iView)
{
	int iNow = Net_GetTickCount();
	// COOP s49w: our hero dodges / feints (or has just done it): the host took the blow while his officer did it. The blow goes
	// now as dodged: a swing made here would touch after the dodge had ended, and the host throws its NPC back at once
	int iDefS = NetLand_NpcDefWin(0);
	if (iDefS == 2 || iDefS == 3)
	{
		iNetNpcHitK = k;
		NetLand_NpcHitApply(iDmg, iDmgB, iView, 0);
		iNetNpcHitK = -1;
		return;
	}
	// COOP s49z: our blow broke the swing of this NPC here before its blade got to our hero: the blow does not come
	if (NetLand_NpcPreBroke(k, iNow)) { return; }
	int iDue = iNow;
	sNetNpcSwHow = "no copy";
	int iChr = NetLand_NpcPupChr(k);
	if (iChr >= 0)
	{
		if (CheckAttribute(&Characters[iChr], "NetLandNpcDead")) { sNetNpcSwHow = "the copy is dead"; }
		else { iDue = NetLand_NpcSwingDue(&Characters[iChr], iTy, iNow); }
	}
	if (iDue > iNow + NET_NPC_DUE_MAX) { iDue = iNow + NET_NPC_DUE_MAX; }
	int iWait = iDue - iNow;
	if (iNetNpcSchedLog < 60)
	{
		iNetNpcSchedLog++;
		Trace("COOP s49v: land the blow of NPC " + k + " (" + iDmg + "/" + iDmgB + ", kind " + iTy + ") waits " + iWait + " ms: " + sNetNpcSwHow);
	}
	if (iWait <= 15)
	{
		// COOP s49x: the touch is now: the blade of the copy must get to our hero on our screen (no swing of it is known: the far
		// reach only)
		bool bSwSeen = false;
		if (findSubStr(sNetNpcSwHow, "swing", 0) >= 0) { bSwSeen = true; }
		if (!NetLand_NpcHitReach(k, bSwSeen)) { return; }
		iNetNpcHitK = k;
		NetLand_NpcHitApply(iDmg, iDmgB, iView, 0);
		iNetNpcHitK = -1;
		return;
	}
	NetLand_NpcHitQAdd(iDue, k, iDmg, iDmgB, iView);
}

// the moment the blade of the copy gets to our hero
int NetLand_NpcSwingDue(ref ch, int iTy, int iNow)
{
	bool bMush = NetLand_NpcIsMushAni(ch);
	string sLast = "";
	if (CheckAttribute(ch, "NetLandNpcAtkN")) { sLast = ch.NetLandNpcAtkN; }
	int iAgo = 100000;
	if (CheckAttribute(ch, "NetLandNpcAtkAt")) { iAgo = iNow - sti(ch.NetLandNpcAtkAt); }
	int iSw = 0;
	if (sLast != "")
	{
		iSw = NetLand_NpcSwingMs(sLast, bMush);
		int iSpan = NetLand_NpcSwingSpan(sLast, bMush) + NET_NPC_SWING_LATE;
		// the swing of this blow is on the screen (a round blow touches a second time later)
		if (iAgo >= 0 && iAgo < iSpan)
		{
			sNetNpcSwHow = "its swing " + sLast + " began " + iAgo + " ms ago";
			return sti(ch.NetLandNpcAtkAt) + iSw;
		}
	}
	// no swing of this blow came here: the copy swings now
	string sAtk = NetLand_NpcSwingName(sLast, iTy, bMush);
	iSw = NetLand_NpcSwingMs(sAtk, bMush);
	if (!NetLand_NpcSwingNow(ch, sAtk, iNow + iSw + NET_NPC_SWING_HOLD)) { sNetNpcSwHow = "the copy is out of the fight mode"; return iNow; }
	sNetNpcSwHow = "the swing " + sAtk + " made here";
	return iNow + iSw;
}

bool NetLand_NpcIsMushAni(ref ch)
{
	if (!CheckAttribute(ch, "model.animation")) { return false; }
	string sAniM = ch.model.animation;
	if (findSubStr(sAniM, "mush", 0) >= 0) { return true; }
	return false;
}

// ms from the start of the swing to the touch of the blade: RESOURCE\ANIMATION\man.ani / mushketer.ani, the frame of the event
// "Attack" from the start of the action at 15 frames a second times its speed (the recoil of 10 frames x1.8 = 370 ms + the blend:
// the 470 ms seen in net\Land.c NET_LAND_HOP_BUSY)
int NetLand_NpcSwingMs(string sA, bool bMush)
{
	if (bMush)
	{
		if (sA == "attack_force_4") { return 625; }
		if (findSubStr(sA, "attack_force", 0) == 0) { return 665; }
		if (findSubStr(sA, "attack_round", 0) == 0) { return 625; }
		return 400;
	}
	if (sA == "attack_fast_3") { return 300; }
	if (findSubStr(sA, "attack_fast", 0) == 0) { return 365; }
	if (sA == "attack_force_2") { return 400; }
	if (sA == "attack_force_3") { return 445; }
	if (sA == "attack_force_4") { return 250; }
	if (findSubStr(sA, "attack_force", 0) == 0) { return 490; }
	if (findSubStr(sA, "attack_round", 0) == 0) { return 345; }
	if (findSubStr(sA, "attack_break", 0) == 0) { return 960; }
	if (findSubStr(sA, "attack_feint", 0) == 0) { return 425; }
	return 365;
}

// the last touch of a swing (attack_round_1 of man.ani has two)
int NetLand_NpcSwingSpan(string sA, bool bMush)
{
	if (!bMush) { if (findSubStr(sA, "attack_round", 0) == 0) { return 1040; } }
	return NetLand_NpcSwingMs(sA, bMush);
}

// the kind of a swing by the name of the action (the host: CoopLand_NpcAtkType by the kind of the blow): 1 fast, 2 force, 3 round,
// 4 break, 5 the counter blow of a feint, 6 a feint
int NetLand_NpcSwingType(string sA)
{
	if (findSubStr(sA, "attack_fast", 0) == 0) { return 1; }
	if (findSubStr(sA, "attack_force", 0) == 0) { return 2; }
	if (findSubStr(sA, "attack_round", 0) == 0) { return 3; }
	if (findSubStr(sA, "attack_break", 0) == 0) { return 4; }
	if (findSubStr(sA, "attack_feintc", 0) == 0) { return 5; }
	if (findSubStr(sA, "attack_feint", 0) == 0) { return 6; }
	return 0;
}

// the last swing of the copy (the same blow again), else one of that kind
string NetLand_NpcSwingName(string sLast, int iTy, bool bMush)
{
	if (sLast != "")
	{
		if (iTy == 0) { return sLast; }
		if (NetLand_NpcSwingType(sLast) == iTy) { return sLast; }
	}
	if (iTy == 2) { return "attack_force_1"; }
	if (iTy == 3) { return "attack_round_1"; }
	if (iTy == 4) { return "attack_break_1"; }
	if (iTy == 5)
	{
		if (bMush) { return "attack_feint_1"; }
		return "attack_feintc_1";
	}
	if (iTy == 6) { return "attack_feint_1"; }
	return "attack_fast_1";
}

// the copy swings now (the same action again from its start, as the blow of the coop host: net\Land.c COOP s49l); the actions of
// the host wait until iTill (NetLand_NpcApply, NetLand_NpcSwingDone)
bool NetLand_NpcSwingNow(ref ch, string sAtk, int iTill)
{
	if (SendMessage(ch, "ls", MSG_CHARACTER_EX_MSG, "IsFightMode") == 0)
	{
		CharacterPlayAction(ch, "");
		DeleteAttribute(ch, "NetLandBotAnim");
		NetLand_PuppetFight(ch, 1);
		if (SendMessage(ch, "ls", MSG_CHARACTER_EX_MSG, "IsFightMode") == 0) { return false; }
		ch.NetLandNpcF = 1;
	}
	CharacterPlayAction(ch, "");
	CharacterPlayAction(ch, sAtk);
	ch.NetLandBotAnim = sAtk;
	ch.NetLandNpcAtkAt = Net_GetTickCount();
	ch.NetLandNpcAtkN = sAtk;
	ch.NetLandNpcSwingTill = iTill;
	return true;
}

// the swing made here is over: the last state of the host again (the fight mode, the action)
void NetLand_NpcSwingDone(ref ch)
{
	DeleteAttribute(ch, "NetLandNpcSwingTill");
	string sL = "";
	if (CheckAttribute(ch, "NetLandNpcLastAct")) { sL = ch.NetLandNpcLastAct; }
	int iFlL = 1;
	if (CheckAttribute(ch, "NetLandNpcLastFl")) { iFlL = sti(ch.NetLandNpcLastFl); }
	int iHPL = 100;
	if (CheckAttribute(ch, "NetLandNpcHP")) { iHPL = makeint(stf(ch.NetLandNpcHP) * 100.0 + 0.5); }
	int iEnyL = 100;
	if (CheckAttribute(ch, "NetLandNpcEny")) { iEnyL = makeint(stf(ch.NetLandNpcEny) * 100.0 + 0.5); }
	string sCurS = "";
	if (CheckAttribute(ch, "NetLandBotAnim")) { sCurS = ch.NetLandBotAnim; }
	if (sL != sCurS)
	{
		CharacterPlayAction(ch, "");
		DeleteAttribute(ch, "NetLandBotAnim");
	}
	NetLand_NpcApply(ch, iFlL, sL, iHPL, iEnyL);
}

void NetLand_NpcHitQAdd(int iDue, int k, int iDmg, int iDmgB, int iView)
{
	for (int q=0; q<8; q++)
	{
		if (bNetNpcQUse[q]) { continue; }
		bNetNpcQUse[q] = true;
		iNetNpcQDue[q] = iDue;
		iNetNpcQD[q] = iDmg;
		iNetNpcQDB[q] = iDmgB;
		iNetNpcQV[q] = iView;
		iNetNpcQK[q] = k;
		iNetNpcQAt[q] = Net_GetTickCount();		// COOP s49w
		return;
	}
	iNetNpcHitK = k;		// no free place: at once
	NetLand_NpcHitApply(iDmg, iDmgB, iView, 0);
	iNetNpcHitK = -1;
}

// every frame (NetLand_NpcTick): the blows whose time has come
void NetLand_NpcHitQueue(int iNow)
{
	int iQAgo = 0;
	for (int q=0; q<8; q++)
	{
		if (!bNetNpcQUse[q]) { continue; }
		iQAgo = iNow - iNetNpcQDue[q];
		if (iQAgo < 0) { if (iQAgo + 5000 > 0) { continue; } }
		bNetNpcQUse[q] = false;
		if (iQAgo > 2000) { continue; }		// a load between (no tick then): the blow is old
		if (!NetLand_NpcHitReach(iNetNpcQK[q], true)) { continue; }
		iNetNpcHitK = iNetNpcQK[q];
		iNetNpcHitWaitMs = iNow - iNetNpcQAt[q];		// COOP s49w
		if (iNetNpcHitWaitMs < 0) { iNetNpcHitWaitMs = 0; }
		if (iNetNpcHitWaitMs > NET_NPC_DUE_MAX) { iNetNpcHitWaitMs = NET_NPC_DUE_MAX; }
		NetLand_NpcHitApply(iNetNpcQD[q], iNetNpcQDB[q], iNetNpcQV[q], 0);
		iNetNpcHitWaitMs = 0;
		iNetNpcHitK = -1;
	}
}

// COOP s49x: the blow lands when the blade of its copy gets to our hero on OUR screen, by the test of the engine (Character::
// CheckAttackHit: the "Dist" / "Ang" of the swing in man.ani / mushketer.ani, a cone from 1 m on, nearer every swing hits): a hero
// who has hopped back (Отскок), stepped aside (Шаг влево / вправо) or run out of the reach while its swing went is not hit, whatever
// the host saw (his officer follows the packets of the player a moment later). A little more room than the engine: the copy is
// where the NPC of the host was a packet ago. bCone false (no swing of the copy is known): the far reach only (s49v)
bool NetLand_NpcHitReach(int k, bool bCone)
{
	int iChr = NetLand_NpcPupChr(k);
	if (iChr < 0) { return true; }
	ref rCR = &Characters[iChr];
	float fCX = 0.0;
	float fCY = 0.0;
	float fCZ = 0.0;
	if (!GetCharacterPos(rCR, &fCX, &fCY, &fCZ)) { return true; }
	float fHX = 0.0;
	float fHY = 0.0;
	float fHZ = 0.0;
	ref rHR = GetMainCharacter();
	if (!GetCharacterPos(rHR, &fHX, &fHY, &fHZ)) { return true; }
	float fDX = fHX - fCX;
	float fDZ = fHZ - fCZ;
	float fDR = sqrt(fDX * fDX + fDZ * fDZ);
	string sSwR = "";
	if (CheckAttribute(rCR, "NetLandNpcAtkN")) { sSwR = rCR.NetLandNpcAtkN; }
	if (!bCone || sSwR == "")
	{
		if (fDR <= NET_NPC_REACH) { return true; }
		NetLand_NpcMissLog(k, "does not reach us: " + fDR + " m");
		return false;
	}
	bool bMushR = NetLand_NpcIsMushAni(rCR);
	float fLimR = NetLand_NpcSwingDist(sSwR, bMushR) + NET_NPC_REACH_ADD;
	if (fDR > fLimR)
	{
		NetLand_NpcMissLog(k, sSwR + " does not reach us: " + fDR + " m, its reach " + fLimR);
		return false;
	}
	if (fDR <= NET_NPC_CONE_FROM) { return true; }
	float fAyR = 0.0;
	if (!GetCharacterAy(rCR, &fAyR)) { return true; }
	float fFwR = fDX * sin(fAyR) + fDZ * cos(fAyR);		// along the look of the copy (the engine: sin ay, cos ay)
	float fSdR = fDX * cos(fAyR) - fDZ * sin(fAyR);		// to its side
	if (fSdR < 0.0) { fSdR = 0.0 - fSdR; }
	if (fFwR < 0.0)
	{
		NetLand_NpcMissLog(k, sSwR + " goes away from us: we are " + fDR + " m behind it");
		return false;
	}
	float fHalfR = NetLand_NpcSwingAng(sSwR, bMushR) * 0.5;
	if (fHalfR >= 75.0) { return true; }
	float fHRad = fHalfR * 0.0174533;
	float fSdLim = fFwR * sin(fHRad) / cos(fHRad) + NET_NPC_SIDE_ADD;
	if (fSdR > fSdLim)
	{
		NetLand_NpcMissLog(k, sSwR + " passes by: we are " + fSdR + " m aside (its cone " + fSdLim + " m), " + fDR + " m from it");
		return false;
	}
	return true;
}

void NetLand_NpcMissLog(int k, string sWhy)
{
	if (iNetNpcMissLog >= 80) { return; }
	iNetNpcMissLog++;
	Trace("COOP s49x: land the blow of NPC " + k + " misses us on our screen: " + sWhy);
}

// COOP s49x: the reach of a swing ("Dist", m): RESOURCE\ANIMATION\man.ani / mushketer.ani (the "2,5" of attack_feintc of man.ani
// is 2 for the engine: atof stops at the comma); a swing without it: 2.4 m (Character::CheckAttackHit)
float NetLand_NpcSwingDist(string sA, bool bMush)
{
	if (bMush)
	{
		if (sA == "attack_force_4") { return 2.3; }
		if (findSubStr(sA, "attack_force", 0) == 0) { return 2.2; }
		return 2.3;
	}
	if (findSubStr(sA, "attack_fast", 0) == 0) { return 2.0; }
	if (sA == "attack_force_4") { return 2.3; }
	if (findSubStr(sA, "attack_force", 0) == 0) { return 2.2; }
	if (findSubStr(sA, "attack_round", 0) == 0) { return 2.5; }
	if (findSubStr(sA, "attack_break", 0) == 0) { return 2.5; }
	if (findSubStr(sA, "attack_feintc", 0) == 0) { return 2.0; }
	return 2.4;
}

// COOP s49x: the cone of a swing ("Ang", the whole angle in degrees; a swing without it: 60)
float NetLand_NpcSwingAng(string sA, bool bMush)
{
	if (findSubStr(sA, "attack_fast", 0) == 0) { return 20.0; }
	if (sA == "attack_force_4") { return 10.0; }
	if (findSubStr(sA, "attack_force", 0) == 0) { return 40.0; }
	if (bMush)
	{
		if (findSubStr(sA, "attack_round", 0) == 0) { return 10.0; }
		return 20.0;
	}
	if (findSubStr(sA, "attack_round", 0) == 0) { return 160.0; }
	if (findSubStr(sA, "attack_break", 0) == 0) { return 25.0; }
	if (findSubStr(sA, "attack_feintc", 0) == 0) { return 10.0; }
	return 60.0;
}

void NetLand_NpcHitQClear()
{
	for (int q=0; q<8; q++) { bNetNpcQUse[q] = false; }
	iNetNpcHitK = -1;
	iNetNpcHitWaitMs = 0;		// COOP s49w
}

// COOP s49w: what our hero does against a blow: 3 a feint, 2 a dodge, 1 a block, 0 nothing. The state of now, else the dodge /
// the block of the last moments (NetLand_NpcTick keeps their times): 450 / 250 ms and iExtra (the time the blow waited)
int NetLand_NpcDefWin(int iExtra)
{
	int iOwnW = NetLand_HeroDefence();
	if (iOwnW != 0) { return iOwnW; }
	int iNowW = Net_GetTickCount();
	int iDgLim = NET_NPC_DODGE_MS + iExtra;
	int iBkLim = NET_NPC_BLOCK_MS + iExtra;
	int iDgW = iNowW - iNetNpcDodgeAt;
	if (iDgW >= 0 && iDgW < iDgLim)
	{
		int iFtW = iNowW - iNetNpcFeintAt;
		if (iFtW >= 0 && iFtW < iDgLim) { return 3; }
		return 2;
	}
	int iBkW = iNowW - iNetNpcBlockAt;
	if (iBkW >= 0 && iBkW < iBkLim) { return 1; }
	return 0;
}

// COOP s50c: the dodge (2) / the feint (3) of our hero throws the copy of the NPC of the blow back at once (hit_parry / hit_feint)
// as single player shows it; the host throws his NPC back as well (net\coop\CoopHostLand.c CoopLand_NpcDodged), but a trip there
// and back later: his NPC had gone on meanwhile (its own dodge, a cut animation). His actions of the copy wait for the throw-back
int iNetNpcThrowLog = 0;
void NetLand_NpcThrowBack(int iOwn)
{
	if (iNetNpcHitK < 0 || iNetNpcHitK >= NET_NPC_MAX) { return; }
	int iChr = NetLand_NpcPupChr(iNetNpcHitK);
	if (iChr < 0) { return; }
	ref ch = &Characters[iChr];
	if (!IsEntity(ch)) { return; }
	if (CheckAttribute(ch, "NetLandNpcDead")) { return; }
	if (SendMessage(ch, "ls", MSG_CHARACTER_EX_MSG, "IsFightMode") == 0) { return; }
	string sThr = "hit_parry";
	if (iOwn == 3) { sThr = "hit_feint"; }
	CharacterPlayAction(ch, "");
	CharacterPlayAction(ch, sThr);
	ch.NetLandBotAnim = sThr;
	DeleteAttribute(ch, "NetLandNpcSwingTill");
	DeleteAttribute(ch, "NetLandNpcHitTill");
	ch.NetLandNpcThrowTill = Net_GetTickCount() + NET_NPC_THROW_MS;
	if (iNetNpcThrowLog < 40)
	{
		iNetNpcThrowLog++;
		Trace("COOP s50c: land our dodge / feint (" + iOwn + ") throws NPC copy " + iNetNpcHitK + " back: " + sThr);
	}
}

// the client id of the throw back of a dodge / a feint (NetLand_SendHitRes): 100 + the place of the NPC of the blow, else the host
// takes the last NPC that struck the officer
int NetLand_NpcHitResId()
{
	if (iNetNpcHitK < 0) { return DST_INVALID; }
	if (iNetNpcHitK >= NET_NPC_MAX) { return DST_INVALID; }
	return 100 + iNetNpcHitK;
}

// COOP s46: the host: an NPC of ours hits our own hero. The hero of the net game is immortal for the single player (his death
// is NetLand_LocalDie) and the single player skips the damage of an immortal: the host never took the blows of the NPC.
// The animation and the sound of the hit are the game's (the blow touches the hero here), the damage is ours
void NetLand_NpcHitHost(aref attack, float fDmg, float fDmgB, bool bBlocked, int iKind)
{
	if (!bNetLandActive || bNetLandDead || !bNetLandLocReady) { return; }
	if (NetLand_Protected()) { return; }
	ref mc = GetMainCharacter();
	float fD = fDmg;
	if (bBlocked) { fD = fDmgB; }
	int iD = makeint(fD + 0.5);
	if (iD <= 0) { return; }
	if (bBlocked)
	{
		float fHP = LAi_GetCharacterHP(mc) - makefloat(iD);
		if (fHP < 0.0) { fHP = 0.0; }
		LAi_SetHP(mc, fHP, LAi_GetCharacterMaxHP(mc));
	}
	else { LAi_ApplyCharacterDamage(mc, iD); }
	Trace("COOP: land NPC " + attack.model + " hits the host: " + iD + " kind " + iKind + " blocked " + bBlocked + " hp " + LAi_GetCharacterHP(mc));
	if (LAi_GetCharacterHP(mc) < 1.0) { NetLand_LocalDie(DST_INVALID); }
}

// s87: the mod "physhit" (InterfaceStates.ModPhy): the copy killed by the host falls as a ragdoll (Location.dll "Ragdoll": the
// push in world space x1000, the speed -(push cm/s * 1000 + 1), + 5000 cm/s for a blade kill). Its push: from our hero if he
// hit it within 1.5 s, else none
void NetLand_NpcRagdoll(ref ch)
{
	if (!CheckAttribute(&InterfaceStates, "ModPhy")) { return; }
	int lx = 0;
	int lz = 0;
	int iPush = 0;
	if (CheckAttribute(ch, "NetLandOurHitAt"))
	{
		int iAgoR = Net_GetTickCount() - sti(ch.NetLandOurHitAt);
		if (iAgoR >= 0 && iAgoR < 1500)
		{
			ref mc = GetMainCharacter();
			float ex, ey, ez, ax, ah, az;
			if (GetCharacterPos(ch, &ex, &ey, &ez) && GetCharacterPos(mc, &ax, &ah, &az))
			{
				float dx = ex - ax;
				float dz = ez - az;
				float fL = sqrt(dx * dx + dz * dz);
				if (fL > 0.01)
				{
					lx = makeint(dx / fL * 1000.0);
					lz = makeint(dz / fL * 1000.0);
					iPush = 210;		// a pistol (physhit: 3 m/s x 70)
					if (sti(ch.NetLandOurHitKind) == 1)
					{
						if (CheckAttribute(mc, "model.animation")) { if (mc.model.animation == "mushketer") { iPush = 420; } }
					}
					else { iPush = 175 + 5000; }		// a blade (2.5 m/s x 70) + the blade kill mark
				}
			}
		}
	}
	int iSpd = 0 - (iPush * 1000 + 1);
	PostEvent("NetLand_NpcRagEv", 100, "llll", sti(ch.index), lx, lz, iSpd);
}

void NetLand_NpcRagEv()
{
	int iIdx = GetEventData();
	int lx = GetEventData();
	int lz = GetEventData();
	int iSpd = GetEventData();
	if (iIdx < 0 || iIdx >= TOTAL_CHARACTERS) { return; }
	ref ch = &Characters[iIdx];
	if (!IsEntity(ch)) { return; }
	if (!CheckAttribute(ch, "NetLandNpcDead")) { return; }
	int iR = SendMessage(ch, "lslll", MSG_CHARACTER_EX_MSG, "Ragdoll", lx, lz, iSpd);
	Trace("COOP s87: land the NPC copy " + ch.id + " falls as a ragdoll: push " + lx + "," + lz + " speed " + iSpd + " -> " + iR);
}

// a player: our hero has hit the copy of an NPC of the host
void NetLand_NpcHitCopy(aref enemy, float fDmg, int iKind)
{
	if (NetLand_NpcIsHost()) { return; }
	if (!CheckAttribute(enemy, "NetLandNpcK")) { return; }
	if (CheckAttribute(enemy, "NetLandNpcDead")) { return; }
	if (!CheckAttribute(&oNetNpcs, "gen")) { return; }
	int iD = makeint(fDmg + 0.5);
	if (iD <= 0) { return; }
	int iSMsg = NetClient_LandNewMsg(NSC_LAND_NPCDMG);
	NMAddWord(iSMsg, sti(oNetNpcs.gen));
	NMAddByte(iSMsg, sti(enemy.NetLandNpcK));
	NMAddWord(iSMsg, iD);
	NMAddByte(iSMsg, iKind);
	NetClient_LandSend(iSMsg, true);
	NMDelete(iSMsg);
	Trace("COOP: land we hit the NPC " + enemy.NetLandNpcK + ": " + iD);
	enemy.NetLandOurHitAt = Net_GetTickCount();		// s87: the push of the ragdoll if this blow kills it (NetLand_NpcRagdoll)
	enemy.NetLandOurHitKind = iKind;
	// COOP s49n: the number over the copy as single player shows it (the host takes the damage, the copy is immortal here)
	float fCpyHP = LAi_GetCharacterHP(enemy) - makefloat(iD);
	if (fCpyHP < 0.0) { fCpyHP = 0.0; }
	SendMessage(enemy, "lfff", MSG_CHARACTER_VIEWDAMAGE, makefloat(iD), makefloat(makeint(fCpyHP)), makefloat(makeint(LAi_GetCharacterMaxHP(enemy))));
	NetLand_NpcPreReact(enemy, iKind);		// COOP s49z
}

// COOP s49z: our blow (blade / shot) got to the copy of an NPC that swings: the swing breaks at once as in single player (the hit
// reaction of the host came a trip there and back later; the swing of the copy went on and its blow landed on our hero). The
// host takes the blow as well (CoopLand_NpcTakeHit); a copy that blocks / dodges on the host is left to him
void NetLand_NpcPreReact(aref enemy, int iKind)
{
	if (!CheckAttribute(enemy, "index")) { return; }
	ref ch = &Characters[sti(enemy.index)];
	if (!IsEntity(ch)) { return; }
	if (CheckAttribute(ch, "NetLandNpcDead")) { return; }
	if (!CheckAttribute(ch, "NetLandNpcK")) { return; }
	if (SendMessage(ch, "ls", MSG_CHARACTER_EX_MSG, "IsFightMode") == 0) { return; }
	int iNow = Net_GetTickCount();
	string sHostA = "";
	if (CheckAttribute(ch, "NetLandNpcLastAct")) { sHostA = ch.NetLandNpcLastAct; }
	string sCurA = "";
	if (CheckAttribute(ch, "NetLandBotAnim")) { sCurA = ch.NetLandBotAnim; }
	bool bSwing = false;
	if (findSubStr(sHostA, "attack_", 0) == 0) { bSwing = true; }
	if (findSubStr(sCurA, "attack_", 0) == 0) { bSwing = true; }
	if (findSubStr(sHostA, "block", 0) == 0) { bSwing = false; }
	if (findSubStr(sHostA, "parry", 0) == 0) { bSwing = false; }
	if (!bSwing) { return; }
	string sHit = "hit_attack_" + (1 + rand(1));
	if (iKind == 1) { sHit = "hit_fire"; }
	CharacterPlayAction(ch, "");
	CharacterPlayAction(ch, sHit);
	ch.NetLandBotAnim = sHit;
	DeleteAttribute(ch, "NetLandNpcSwingTill");
	ch.NetLandNpcHitTill = iNow + NET_NPC_PRE_MS;
	ch.NetLandNpcHitAt = iNow;
	// the blows of this NPC that wait for the touch of the swing just broken do not come
	int kP = sti(ch.NetLandNpcK);
	int iDropP = 0;
	for (int q=0; q<8; q++)
	{
		if (!bNetNpcQUse[q]) { continue; }
		if (iNetNpcQK[q] != kP) { continue; }
		if (iNetNpcQDue[q] <= iNow) { continue; }
		bNetNpcQUse[q] = false;
		iDropP++;
	}
	if (iNetNpcPreLog < 60)
	{
		iNetNpcPreLog++;
		Trace("COOP s49z: land our blow breaks the swing (" + sHostA + " / " + sCurA + ") of NPC copy " + kP + ": " + sHit + ", " + iDropP + " waiting blow(s) of it dropped");
	}
}

// COOP s49z: a blow of the NPC k came while the hit reaction of NetLand_NpcPreReact plays: it is the blow of the swing that our
// blow broke unless the blade of that swing got to our hero on our screen before ours
bool NetLand_NpcPreBroke(int k, int iNow)
{
	int iChr = NetLand_NpcPupChr(k);
	if (iChr < 0) { return false; }
	ref ch = &Characters[iChr];
	if (!CheckAttribute(ch, "NetLandNpcHitTill")) { return false; }
	if (iNow >= sti(ch.NetLandNpcHitTill)) { return false; }
	int iHitAt = iNow;
	if (CheckAttribute(ch, "NetLandNpcHitAt")) { iHitAt = sti(ch.NetLandNpcHitAt); }
	bool bFirst = false;
	string sAN = "";
	if (CheckAttribute(ch, "NetLandNpcAtkN")) { sAN = ch.NetLandNpcAtkN; }
	if (sAN != "" && CheckAttribute(ch, "NetLandNpcAtkAt"))
	{
		bool bMushP = NetLand_NpcIsMushAni(ch);
		int iAtkAt = sti(ch.NetLandNpcAtkAt);
		int iTouchP = iAtkAt + NetLand_NpcSwingMs(sAN, bMushP);
		int iSpanP = NetLand_NpcSwingSpan(sAN, bMushP);
		int iAgoP = iHitAt - iAtkAt;
		if (iAgoP >= 0 && iAgoP < iSpanP)
		{
			if (iTouchP <= iHitAt) { bFirst = true; }
		}
	}
	if (bFirst) { return false; }
	if (iNetNpcPreLog < 60)
	{
		iNetNpcPreLog++;
		Trace("COOP s49z: land the blow of NPC " + k + " does not come: our blow broke its swing " + (iNow - iHitAt) + " ms ago");
	}
	return true;
}

// the server: the blow of a player on an NPC goes to the host (the machine of the server, its client is here)
void NetServer_OnLandNpcDmg(int wID, int iMsg)
{
	int iGen = NMGetWord(iMsg);
	int k = NMGetByte(iMsg);
	int iD = NMGetWord(iMsg);
	int iKind = NMGetByte(iMsg);
	if (!bNetClientConnected) { return; }
	NetLand_NpcTakeHit(wID, iGen, k, iD, iKind);
}

// COOP s73: the leader of an own coop location: another player there has hit the copy of our NPC k (the host sends it on)
void NetLand_OnNpcDmgR(int iMsg)
{
	int wAtt = NMGetClientID(iMsg);
	int iGen = NMGetWord(iMsg);
	int k = NMGetByte(iMsg);
	int iD = NMGetWord(iMsg);
	int iKind = NMGetByte(iMsg);
	if (!NetLand_NpcIsHost()) { return; }
	NetLand_NpcTakeHit(wAtt, iGen, k, iD, iKind);
}

// the host: the NPC k takes the blow of the player wAtt and turns on him (and the other players)
void NetLand_NpcTakeHit(int wAtt, int iGen, int k, int iD, int iKind)
{
	if (!bNetLandActive || !bNetLandLocReady) { return; }
	if (iGen != iNetNpcGen) { return; }
	int iChr = NetLand_NpcHostChr(k);
	if (iChr < 0) { return; }
	ref ch = &Characters[iChr];
	if (LAi_IsDead(ch)) { return; }
	// COOP s46: the players fight the NPC only after the host has started the fight with them
	if (!NetLand_NpcAngry(ch))
	{
		bool bSoloStart = false;		// COOP s74: the leader of an own location: the blow of another player there starts the fight
		if (bNCCoopSolo) { bSoloStart = NetLand_NpcSoloStart(ch, wAtt); }
		if (!bSoloStart)
		{
			Trace("COOP: land the blow of " + wAtt + " on the NPC " + k + " is ignored: the host does not fight it");
			return;
		}
	}
	int iPup = NetLand_GetPuppet(wAtt);
	if (iPup >= 0) { LAi_group_Attack(&Characters[iPup], ch); }
	if (LAi_IsImmortal(ch)) { return; }
	bool bTkFm = false;
	if (SendMessage(ch, "ls", MSG_CHARACTER_EX_MSG, "IsFightMode") != 0) { bTkFm = true; }
	LAi_ApplyCharacterDamage(ch, iD);
	LAi_CheckKillCharacter(ch);
	if (bNCCoopSolo) { if (LAi_IsDead(ch)) { NetClient_CoopSoloKill(ch, bTkFm, wAtt); } }		// COOP s73: the host takes the death
	Trace("COOP: land the NPC " + k + " (" + ch.model + ") takes " + iD + " from " + wAtt + ", hp " + LAi_GetCharacterHP(ch));
}

// COOP s49k: a musketeer copy holds its musket: the gun given before it stood in the location (LAi_actor.c) was not shown,
// the musketeers of the town walked with empty hands. Once more when the body is there
void NetLand_NpcMushTick(int iNow)
{
	aref aL;
	makearef(aL, oNetNpcs);
	int iN = GetAttributesNum(aL);
	for (int i=0; i<iN; i++)
	{
		aref aE = GetAttributeN(aL, i);
		if (!CheckAttribute(aE, "chr")) { continue; }
		int iC = sti(aE.chr);
		if (iC < 0 || iC >= TOTAL_CHARACTERS) { continue; }
		ref ch = &Characters[iC];
		if (!CheckAttribute(ch, "NetLandNpcMushAt")) { continue; }
		if (!IsEntity(ch)) { continue; }
		int iLeft = sti(ch.NetLandNpcMushAt) - iNow;
		if (iLeft > 0 && iLeft < 5000) { continue; }
		DeleteAttribute(ch, "NetLandNpcMushAt");
		string sG = "mushket";
		if (ch.model == "MusketeerEnglish_2") { sG = "mushket2x2"; }
		if (CheckAttribute(ch, "equip.gun")) { if (ch.equip.gun != "") { sG = ch.equip.gun; } }
		if (GetItemIndex(sG) < 0) { continue; }
		// COOP s50h: the blade "unarmed" of a musketeer (Loc_ai\types) was equipped before the copy had a body: the game had no
		// weapon for it and refused the fight mode (the log of 8:32: "game says 0" every packet, no bars, the hero did not aim
		// at it). Given again now (before the musket: the blade sent later takes the musket out of the hands)
		if (GetItemIndex("unarmed") >= 0)
		{
			if (!CheckCharacterItem(ch, "unarmed")) { GiveItem2Character(ch, "unarmed"); }
			RemoveCharacterEquip(ch, BLADE_ITEM_TYPE);
			EquipCharacterByItem(ch, "unarmed");
		}
		if (!CheckCharacterItem(ch, sG)) { GiveItem2Character(ch, sG); }
		RemoveCharacterEquip(ch, GUN_ITEM_TYPE);
		EquipCharacterByItem(ch, sG);
		ch.isMusketer = true;
		ch.isMusketer.weapon = true;
		if (iNetNpcMushLog < 10) { iNetNpcMushLog++; Trace("COOP s49k: land NPC copy " + ch.NetLandNpcK + " (" + ch.model + ") holds the musket " + sG); }
	}
}
// ================================================================================================
// COOP s50d: the host gives the place of a body to a new NPC (his list of 40 is full in a town with an alarm): the dead copy is
// not dropped at once, it lies as single player keeps the bodies (100 s, 8 at most here: the oldest goes first)
// ================================================================================================
bool NetLand_NpcKeepCorpse(int iChr)
{
	if (iChr < 0 || iChr >= TOTAL_CHARACTERS) { return false; }
	ref ch = &Characters[iChr];
	if (!IsEntity(ch)) { return false; }
	if (!CheckAttribute(ch, "NetLandNpcPup")) { return false; }
	if (!CheckAttribute(ch, "NetLandNpcDead")) { return false; }
	int q;
	int qFree = -1;
	int qOld = -1;
	int iNow = Net_GetTickCount();
	int iOldAgo = -1;
	for (q=0; q<NET_NPC_CORPSE_N; q++)
	{
		if (iNetNpcCorpseChr[q] <= 0) { if (qFree < 0) { qFree = q; } continue; }
		int iAgo = iNow - iNetNpcCorpseAt[q];
		if (iAgo > iOldAgo) { iOldAgo = iAgo; qOld = q; }
	}
	if (qFree < 0)
	{
		if (qOld < 0) { return false; }
		NetLand_NpcDropCopy(iNetNpcCorpseChr[qOld] - 1);
		iNetNpcCorpseChr[qOld] = 0;
		qFree = qOld;
	}
	iNetNpcCorpseNo++;
	if (iNetNpcCorpseNo > 60000) { iNetNpcCorpseNo = 1; }
	string sWas = "";
	if (CheckAttribute(ch, "NetLandNpcK")) { sWas = ch.NetLandNpcK; }
	ch.id = "NetLandC_" + iNetNpcCorpseNo;		// NetLand_NpcMake looks for "NetLandN_<k>": the body is not the copy of the place any more
	DeleteAttribute(ch, "NetLandNpcK");
	ch.NetLandNpcCorpse = 1;
	iNetNpcCorpseChr[qFree] = iChr + 1;
	iNetNpcCorpseAt[qFree] = iNow;
	Trace("COOP s50d: land the body of NPC copy " + sWas + " stays (character " + iChr + ")");
	return true;
}

void NetLand_NpcCorpseTick(int iNow)
{
	for (int q=0; q<NET_NPC_CORPSE_N; q++)
	{
		int iC = iNetNpcCorpseChr[q] - 1;
		if (iC < 0 || iC >= TOTAL_CHARACTERS) { iNetNpcCorpseChr[q] = 0; continue; }
		bool bGo = false;
		int iAgo = iNow - iNetNpcCorpseAt[q];
		if (iAgo < 0 || iAgo >= NET_NPC_CORPSE_MS) { bGo = true; }
		if (!IsEntity(&Characters[iC])) { bGo = true; }
		if (!CheckAttribute(&Characters[iC], "NetLandNpcCorpse")) { bGo = true; }
		if (!bGo) { continue; }
		if (CheckAttribute(&Characters[iC], "NetLandNpcCorpse")) { NetLand_NpcDropCopy(iC); }
		iNetNpcCorpseChr[q] = 0;
	}
}

void NetLand_NpcCorpseDropAll()
{
	for (int q=0; q<NET_NPC_CORPSE_N; q++)
	{
		int iC = iNetNpcCorpseChr[q] - 1;
		iNetNpcCorpseChr[q] = 0;
		if (iC < 0 || iC >= TOTAL_CHARACTERS) { continue; }
		if (CheckAttribute(&Characters[iC], "NetLandNpcCorpse")) { NetLand_NpcDropCopy(iC); }
	}
}
// COOP s50h: a copy of a musketeer still takes no fight mode: once, what it has
void NetLand_NpcMushDiag(ref ch)
{
	if (!CheckAttribute(ch, "model.animation")) { return; }
	if (ch.model.animation != "mushketer") { return; }
	if (CheckAttribute(ch, "NetLandMushDiag")) { return; }
	ch.NetLandMushDiag = 1;
	string sB = "";
	if (CheckAttribute(ch, "equip.blade")) { sB = ch.equip.blade; }
	string sG = "";
	if (CheckAttribute(ch, "equip.gun")) { sG = ch.equip.gun; }
	string sAn = "";
	if (CheckAttribute(ch, "NetLandBotAnim")) { sAn = ch.NetLandBotAnim; }
	int iMk = 0;
	if (CheckAttribute(ch, "isMusketer")) { iMk = 1; }
	int iWait = 0;
	if (CheckAttribute(ch, "NetLandNpcMushAt")) { iWait = 1; }
	Trace("COOP s50h: land the musketeer copy " + ch.NetLandNpcK + " takes no fight mode: blade <" + sB + "> gun <" + sG + "> musketeer " + iMk + ", the musket waits " + iWait + ", action <" + sAn + ">");
}

// COOP s74: the leader of an own location of the coop: another player there has hit a peaceful man of our game. The blow makes
// him an enemy as a blow of ours does in single player (LAi_group_Attack: his group, the alarm of the town); the own people of
// our hero stay out (the coop host does the same in his location, net\coop\CoopHostLand.c CoopLand_NpcTakeHit)
bool NetLand_NpcSoloStart(ref ch, int wAtt)
{
	ref mc = GetMainCharacter();
	if (!IsEntity(mc)) { return false; }
	if (!CheckAttribute(ch, "chr_ai.group") || !CheckAttribute(mc, "chr_ai.group")) { return false; }
	if (ch.chr_ai.group == mc.chr_ai.group) { return false; }
	LAi_group_Attack(mc, ch);
	LAi_group_UpdateTargets(ch);
	Trace("COOP s74: the player " + wAtt + " starts a fight with " + ch.id + " (" + ch.chr_ai.group + ") in our own location");
	return true;
}
