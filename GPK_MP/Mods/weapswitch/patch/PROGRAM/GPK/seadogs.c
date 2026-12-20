// mod "weapswitch"
#include "GPK\mods\weapswitch.c"
#event_handler("Control Activation", "WSw_CtrlOn");
#event_handler("EventLoadLocation", "WSw_OnLocation");
#event_handler("WSw_Refight", "WSw_Refight");
#event_handler("WSw_BackLater", "WSw_BackLater");
#event_handler("WSw_BeltRe", "WSw_BeltRe");
#event_handler("WSw_HandTick", "WSw_HandTick");
#event_handler("NetCoopItems_Refresh", "WSw_CoopRefresh");
#event_handler("WSw_Stage", "WSw_Stage");
#event_handler("WSw_BackTick", "WSw_BackTick");
#event_handler("WSw_SaberBelt", "WSw_SaberBelt");
