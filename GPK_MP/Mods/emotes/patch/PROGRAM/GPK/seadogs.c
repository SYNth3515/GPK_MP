// mod "emotes"
#include "GPK\mods\emotes.c"
#event_handler("EventLoadLocation", "Emo_OnLocation");
#event_handler("Control Activation", "Emo_CtrlOn");
#event_handler("Emo_PlayEv", "Emo_PlayEv");
#event_handler("Emo_Next", "Emo_Next");
#event_handler("Emo_Tick", "Emo_Tick");
#event_handler("Location_Character_EndAction", "Emo_EndAction");
