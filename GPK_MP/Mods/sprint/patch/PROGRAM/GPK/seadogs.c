// mod "sprint"
#include "GPK\mods\sprint.c"
#event_handler("Control Activation", "Sprint_CtrlOn");
#event_handler("Control Deactivation", "Sprint_CtrlOff");
#event_handler("Sprint_Tick", "Sprint_Tick");
#event_handler("Sprint_Unlock", "Sprint_Unlock");
