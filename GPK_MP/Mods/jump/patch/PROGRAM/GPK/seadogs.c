// mod "jump"
#include "GPK\mods\jump.c"
#event_handler("EventLoadLocation", "Jump_OnLocation");
#event_handler("Control Activation", "Jump_CtrlOn");
#event_handler("CharactersStateUpdate", "Jump_Frame");
