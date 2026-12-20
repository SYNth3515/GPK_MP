// mod "estates"
#include "GPK\mods\estates.c"
#event_handler("EventLoadLocation", "Est_OnLocation");
#event_handler("evntDialogStart", "Est_DlgStart");
#event_handler("evntDialogExit", "Est_DlgEnd");
#event_handler("Est_HouseTick", "Est_HouseTick");
#event_handler("Est_RetireGo", "Est_RetireGo");
