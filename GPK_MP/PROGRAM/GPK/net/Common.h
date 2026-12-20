#include "GPK\Net\Common\Cannons.c"
#include "GPK\Net\Common\Goods.c"
#include "GPK\Net\Common\Islands.c"
#include "GPK\Net\Common\Perks.c"
#include "GPK\Net\Common\Ships.c"
#include "GPK\Net\Common\Skills.c"
#include "GPK\Net\Common\Rewards.c"
#include "GPK\Net\Common\Upgrades.c"

#define NET_DEBUG				0
//#define NET_DEBUG				1
#define CONVOY_POINT_RADIUS		40.0

#define NET_TEST_DWORD			12345678		// hack
#define NET_SCRIPT_VERSION		122		// COOP s50p 122: NSC_COOP_MAP / NSC_COOP_MAPENC (the world map of the host); s50i 121: the music of the host in NSC_COOP_SEA, NET_LANDADM_STAYDEAD; s50h 120: the height of the sea in NSC_COOP_SEA, the speed of the sails in its ship; s49g 119: NSC_COOP_FF, the chat of the coop host, the blows between the friends; s49f 118: NSC_COOP_LAND / NSC_COOP_LANDEND (the officer in the location of the host); s49b 117: NC_COOP (net\coop\CoopDefs.h), the byte coop in NSC_CONNECT_ACCEPTED; s49 116: the game type 4 = Кооп: Офицеры (net\coop\CoopHost.c); s47 115: the maps of RESOURCE Downloads (NetDl.c, the subcodes NSC_DL_*, the key in NSC_CONNECT_ACCEPTED); s46 114: the health, the energy and the anger of the NPC copies; 113: 32 players, the bots in the slots 32..81; s45 111: a bot captain can have an NPC skin (BotFace 2001+); s44 110: the armor in the info of a land bot (s41 109: bot portraits, the bots board players on the deck, the prize of a boarding (s39: 108)

string sUserFacesPath = "net\faces\";
string sUserSailsPath = "net\sails\";
string sUserFlagsPath = "net\flags\";

string	sNetBortNames[4] = {"cannonl", "cannonr", "cannonf", "cannonb"};
object	NetModes[5];		// COOP s49: + 4 = Кооп: Офицеры (NETGAME_COOP)
int		NetTeamColor[4];
string	NetTeamName[4];
