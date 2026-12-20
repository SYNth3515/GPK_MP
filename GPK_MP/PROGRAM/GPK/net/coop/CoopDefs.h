#ifndef COOP_DEFS_H
#define COOP_DEFS_H
// COOP s49: "Кооп: Офицеры" - the messages NC_COOP between a client (net\coop\CoopClient.c) and the host (net\coop\CoopHost.c).
// A client message fits the 128 bytes of a client packet, so the join goes in parts (JOIN, PROG, PERKS..., JOINDONE).
#define NC_COOP					23

// client -> host
#define NSC_COOP_JOIN			0	// string model 24, string animation 16, string sex 8, string face 12, string blade 24, string gun 24
#define NSC_COOP_PROG			1	// byte has progress, word rank, word max hp, 14 bytes skills (GetSkillNameByIdx 1..14), 7 bytes PIRATES (15..21)
#define NSC_COOP_PERKS			2	// string part of the perks "a,b,c" 100, byte last
#define NSC_COOP_ITEMS			4	// s50u: byte kind (0 the items, 1 the equipment), string part 100, byte last
#define NSC_COOP_ITEMACT		5	// s50z: byte act (1 wear, 2 take off, 3 give to the host), string base id 24, word count
#define NSC_COOP_JOINDONE		3	// the parts are sent: the host makes the officer
#define NSC_COOP_DLG			6	// s68: byte act (1 start, 2 link, 3 end), word gen of the NPC, byte k of the NPC / the link
#define NSC_COOP_REMOTE			7	// s69: byte kind (1 the store, 2 a door), byte op, word arg, dword qty, string 48
#define NSC_COOP_SOLOEV			8	// s72: byte kind (1 an NPC of our own location has died; s73: 3 the things of the body k of the leader; 4 a death: word = nation + 16 town + 32 armed, byte killer / 255 we), word set, byte k
#define NSC_COOP_SOLOMAP		9	// s73: the leader of an own location: byte slot, byte part (0: byte host k / 253 ours, no dialog / 254 none / 255 ours; 1: string model 24, sex 8, ani 16, byte nation, byte rank, string CityType 12, town 16; 2: string dialog 32, name 24, lastname 24)
#define NSC_COOP_LOOT			37	// s73: byte for (255 = we), byte n, n x (string base item 24 / "$" the money, word count): taken from a box / a body
#define NSC_COOP_SOLO			32	// s70: string location 32 ("" = back to the host), string locator 32 (where we come in), word set
#define NSC_COOP_SOLONPC		33	// s70: word set, byte n, n x (byte k, string model 24, string ani 16, string sex 8, string blade 20, float h, string group 16, string locator 32, s72: string type 12, string LAi group 24, string name 40, word hp, word max hp, byte rank, byte nation); 2 per message
#define NSC_COOP_AWAY			34	// s70: clientID: that player has gone to a location of his own (his puppet goes)
#define NSC_COOP_SOLOLEAD		35	// s73: byte 1 = we lead our own location (our NPC go to the others there), clientID the leader, 5 x byte the relation of the host to the nations, byte the other players there, s74: dword the money of the host, byte his reputation
#define NSC_COOP_SOLOLOOT		36	// s73: to the leader: byte for, byte slot: the things of that body go to that player

#define NSC_COOP_FX				38	// s74: byte for (255 = we), byte kind (1 money given, 2 reputation + 100, 3 a thing given, 4 a thing put into the box we asked), dword value, string base item 24
#define NSC_COOP_LDLG			39	// s74: the leader of an own location: a page of the dialog of another player there: byte that player, byte first, byte last, string part 100
#define NSC_COOP_BOX			41	// s74: word location index, string box 16: what is in that box of the host
#define NSC_COOP_BOXUP			42	// s74: the host has nothing for that box: word location, string box 16, byte first, byte last, dword money, byte n, n x (string base item 24, word count) of our game

// host -> client
#define NSC_COOP_LDLGREQ		40	// s74: to the leader of an own location: byte act (1 start, 2 link, 3 end), byte the player, byte slot / link, dword the money of the host, byte his reputation
#define NSC_COOP_SHIPWALK		44	// s75: client -> host: byte 1 = to the cabin of the host (no ship of our own, the host sails), 2 = back to the sea
#define NSC_COOP_BOXC			43	// s74: word location, string box 16, byte kind (0 the contents, 1 send yours, 2 no), byte first, byte last, dword money, byte n, n x (string base item 24, word count)
#define NSC_COOP_STATE			10	// string host 32, string location 32, byte where (COOP_WHERE_*), string island 32, byte officer slot (0 passenger, 1..3 fighter), string ship 24
#define NSC_COOP_PROGRESS		11	// word rank, word max hp, 14 bytes skills, 7 bytes PIRATES (the perks follow in NSC_COOP_HPERKS)
#define NSC_COOP_HPERKS			12	// string part of the perks 200, byte last
#define NSC_COOP_LAND			13	// s49f: the host stands in a location: string location 32, byte hour, byte minute, string host 32, string model 24, string animation 16, word set
#define NSC_COOP_LANDEND		14	// s49f: the host has left the location (the sea, the map)
#define NSC_COOP_FF				15	// s49g: byte 1 = the damage between the host and the officers is on (the switch of the Esc menu of the host)
#define NSC_COOP_SEA			16	// s50: the host at sea: string island 32, word gen, byte hour, byte minute, byte NSC_STARTGAME_ENVIRONMENT + its data, a ship
#define NSC_COOP_SEASHIP		17	// s50: word gen, a ship (byte slot, string name 24, word net ship, float max hp, byte hull, word crew, float x, z, ay, byte relation)
#define NSC_COOP_SEADROP		18	// s50: word gen, byte slot: the ship has gone
#define NSC_COOP_MAP			20	// s50p: the host on the world map: float x, z, ay (map units), byte hour, minute, day, month, word year
#define NSC_COOP_HITEMS			23	// s50u: byte kind (0 the items, 1 the equipment), string part 200, byte last
#define NSC_COOP_SEAHUD		25	// s50y: word gen, byte slot, byte charge, 4 x (word dist, byte charge, byte damage), 4 x word ammo
#define NSC_COOP_HPAGE			26	// s52: byte page (net\interfaces\CoopInfo.c), string part 200 of the records "path=value~", byte last
#define NSC_COOP_SEAMAST		31	// s67: word gen, byte slot, byte mast: a mast of a ship of the coop sea falls
#define NSC_COOP_SEAWHR			30	// s62: word gen, string weather 24, float max height, Amp1, AnimSpeed1, Scale1, Amp2, AnimSpeed2, Scale2, PosShift, BumpScale, string MoveSpeed1 32, MoveSpeed2 32
#define NSC_COOP_SEAREL			29	// s61: word gen, byte slot, byte rel (0 the side of the host, 1 an enemy, 2 the others)
#define NSC_COOP_SPYINFO		28	// s54: word gen, byte slot (255 = string date of the host), the captain of a ship of the coop sea
#define NSC_COOP_RAIN			27	// s52: word drops of the rain of the host, byte drop length, byte flags (1 sound, 2 rainbow, 4 lightning)
#define NSC_COOP_SEABORT		24	// s50v: word gen, byte bort (0 left, 1 right): a bort of the ship we watch is loaded
#define NSC_COOP_SEAOWN			22	// s50s: word gen, byte slot of our own ship at the sea of the host (255 none)
#define NSC_COOP_MAPENC			21	// s50p: the ship encounters of his map: byte n, n x (string id 24, string model 24, float x, z, ay)
#define NSC_COOP_SEAEND			19	// s50: word gen: the host has left the sea

#define COOP_HOST_ID			31	// s49f: the clientID of the puppet of the host (the coop host is no client of his server; MaxPlayers 4)

#define COOP_WHERE_LAND			0
#define COOP_WHERE_SEA			1
#define COOP_WHERE_MAP			2

#define COOP_NET_VERSION		122	// = NET_SCRIPT_VERSION of this build (the host segment checks the clients with it, the main segment of an old save has its own)
#endif
