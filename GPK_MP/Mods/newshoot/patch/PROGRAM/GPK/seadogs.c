// mod "newshoot"
#include "GPK\mods\newshoot.c"
#event_handler("Control Activation", "NS_CtrlOn");
#event_handler("Control Deactivation", "NS_CtrlOff");
#event_handler("EventLoadLocation", "NS_OnLocation");
#event_handler("NS_Tick", "NS_Tick");
#event_handler("NS_Watch", "NS_Watch");
#event_handler("NS_SaberBelt", "NS_SaberBelt");
#event_handler("ModWeapSwitch", "NS_OnWeapSwitch");
#event_handler("CharactersStateUpdate", "NS_Frame");
