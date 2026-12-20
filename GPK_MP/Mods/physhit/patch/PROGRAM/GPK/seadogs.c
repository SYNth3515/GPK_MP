// mod "physhit"
#include "GPK\mods\physhit.c"
#event_handler("Phy_RagEv", "Phy_RagEv");
#event_handler("EventLoadLocation", "Phy_OnLocation");
#event_handler("EventCharacterDead", "Phy_AnyDeath");
