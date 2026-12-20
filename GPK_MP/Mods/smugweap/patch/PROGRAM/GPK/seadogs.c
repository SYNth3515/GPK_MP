// mod "smugweap"
#include "GPK\mods\smugweap.c"
#event_handler("EventLoadLocation", "SW_OnLocation");
#event_handler("evntDialogStart", "SW_DlgStart");
#event_handler("evntDialogExit", "SW_DlgEnd");
