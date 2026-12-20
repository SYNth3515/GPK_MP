// mod "strafe"
#include "GPK\mods\strafe.c"
#event_handler("Control Activation", "Str_CtrlOn");
#event_handler("Control Deactivation", "Str_CtrlOff");
#event_handler("EventLoadLocation", "Str_OnLocation");
#event_handler("Str_Later", "Str_Later");
