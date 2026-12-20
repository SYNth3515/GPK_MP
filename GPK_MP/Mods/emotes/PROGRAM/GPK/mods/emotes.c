// Mod "emotes": N = the window of the animations of the hero (GPK\mods\EmotesWnd.c), the hero plays them as an actor.
// Made by Versions\_tools\modloader\mods_src\emotes_make.py
#define EMO_N			23
#define EMO_KEY_DEF		"KEY_N"
#define EMO_STAGE_MAX	8.0		// s: a start / end action that sends no end goes on anyway

bool bEmoOn = false;		// an animation runs (the hero is an actor of the mod)
int iEmoCur = -1;
int iEmoStage = 0;			// 1 the start action, 2 the loop, 3 the end action (stand up)
string sEmoStart = "";
string sEmoLoop = "";
string sEmoEnd = "";
int iEmoGen = 0;
float fEmoHp = 0.0;
float fEmoStageT = 0.0;
bool bEmoSit = false;		// sitting on a chair locator: back to the place it stood on at the end
float fEmoX = 0.0;
float fEmoY = 0.0;
float fEmoZ = 0.0;

bool Emo_Has(string sAni, string sAct)
{
	string sL = "";
	if (sAct == "afraid") { sL = "|Danielle|armor|man|man2|man_kvl2|skeleton|swim|towngirl|towngirl2|towngirl3|whore|woman|"; }
	if (sAct == "Barman_idle") { sL = "|armor|man|man2|man_kvl2|skeleton|swim|towngirl3|whore|"; }
	if (sAct == "Barman_lean") { sL = "|armor|man|man2|man_kvl2|skeleton|swim|towngirl3|whore|"; }
	if (sAct == "Barman_look_around") { sL = "|armor|man|man2|man_kvl2|skeleton|swim|towngirl3|whore|"; }
	if (sAct == "Barman_stand_back") { sL = "|armor|man|man2|man_kvl2|skeleton|swim|towngirl3|whore|"; }
	if (sAct == "bow") { sL = "|armor|man|skeleton|swim|whore|"; }
	if (sAct == "dialog_stay1") { sL = "|Angellica|Danielle|YokoDias|armor|jessika|man|man2|man_kvl2|mush_Angellica|mush_Danielle|mush_Jessika|mush_YokoDias|mush_man2|mush_man_kvl2|mush_towngirl2|mush_whore|mush_woman|mushketer|mushketer_mp|skeleton|swim|test|towngirl|towngirl2|whore|woman|"; }
	if (sAct == "dialog_stay10") { sL = "|Angellica|Danielle|YokoDias|armor|man|man2|man_kvl2|mush_Angellica|mush_Danielle|mush_Jessika|mush_YokoDias|mush_man2|mush_man_kvl2|mush_towngirl2|mush_whore|mush_woman|mushketer|mushketer_mp|skeleton|swim|test|whore|"; }
	if (sAct == "dialog_stay11") { sL = "|Angellica|Danielle|YokoDias|armor|man|man2|man_kvl2|mush_Angellica|mush_Danielle|mush_Jessika|mush_YokoDias|mush_man2|mush_man_kvl2|mush_towngirl2|mush_whore|mush_woman|mushketer|mushketer_mp|skeleton|swim|test|whore|"; }
	if (sAct == "dialog_stay12") { sL = "|Angellica|Danielle|YokoDias|armor|man|man2|man_kvl2|mush_Angellica|mush_Danielle|mush_Jessika|mush_YokoDias|mush_man2|mush_man_kvl2|mush_towngirl2|mush_whore|mush_woman|mushketer|mushketer_mp|skeleton|swim|test|whore|"; }
	if (sAct == "dialog_stay13") { sL = "|Angellica|Danielle|YokoDias|armor|man|man2|man_kvl2|mush_Angellica|mush_Danielle|mush_Jessika|mush_YokoDias|mush_man2|mush_man_kvl2|mush_towngirl2|mush_whore|mush_woman|mushketer|mushketer_mp|skeleton|swim|test|whore|"; }
	if (sAct == "dialog_stay14") { sL = "|Angellica|Danielle|YokoDias|armor|man|man2|man_kvl2|mush_Angellica|mush_Danielle|mush_Jessika|mush_YokoDias|mush_man2|mush_man_kvl2|mush_towngirl2|mush_whore|mush_woman|mushketer|mushketer_mp|skeleton|swim|test|whore|"; }
	if (sAct == "dialog_stay15") { sL = "|Angellica|Danielle|YokoDias|armor|man|man2|man_kvl2|mush_Angellica|mush_Danielle|mush_Jessika|mush_YokoDias|mush_man2|mush_man_kvl2|mush_towngirl2|mush_whore|mush_woman|mushketer|mushketer_mp|skeleton|swim|test|whore|"; }
	if (sAct == "dialog_stay2") { sL = "|Angellica|Danielle|YokoDias|armor|jessika|man|man2|man_kvl2|mush_Angellica|mush_Danielle|mush_Jessika|mush_YokoDias|mush_man2|mush_man_kvl2|mush_towngirl2|mush_whore|mush_woman|mushketer|mushketer_mp|skeleton|swim|test|towngirl|towngirl2|towngirl3|whore|woman|"; }
	if (sAct == "dialog_stay3") { sL = "|Angellica|Danielle|YokoDias|armor|jessika|man|man2|man_kvl2|mush_Angellica|mush_Danielle|mush_Jessika|mush_YokoDias|mush_man2|mush_man_kvl2|mush_towngirl2|mush_whore|mush_woman|mushketer|mushketer_mp|skeleton|swim|test|towngirl|towngirl2|towngirl3|whore|woman|"; }
	if (sAct == "dialog_stay4") { sL = "|Angellica|Danielle|YokoDias|armor|jessika|man|man2|man_kvl2|mush_Angellica|mush_Danielle|mush_Jessika|mush_YokoDias|mush_man2|mush_man_kvl2|mush_towngirl2|mush_whore|mush_woman|mushketer|mushketer_mp|skeleton|swim|test|towngirl|towngirl2|towngirl3|whore|woman|"; }
	if (sAct == "dialog_stay5") { sL = "|Angellica|Danielle|YokoDias|armor|jessika|man|man2|man_kvl2|mush_Angellica|mush_Danielle|mush_Jessika|mush_YokoDias|mush_man2|mush_man_kvl2|mush_towngirl2|mush_whore|mush_woman|mushketer|mushketer_mp|skeleton|swim|test|towngirl|towngirl2|towngirl3|whore|woman|"; }
	if (sAct == "dialog_stay6") { sL = "|Angellica|Danielle|YokoDias|armor|man|man2|man_kvl2|mush_Angellica|mush_Danielle|mush_Jessika|mush_YokoDias|mush_man2|mush_man_kvl2|mush_towngirl2|mush_whore|mush_woman|mushketer|mushketer_mp|skeleton|swim|test|towngirl|whore|woman|"; }
	if (sAct == "dialog_stay7") { sL = "|Angellica|Danielle|YokoDias|armor|man|man2|man_kvl2|mush_Angellica|mush_Danielle|mush_Jessika|mush_YokoDias|mush_man2|mush_man_kvl2|mush_towngirl2|mush_whore|mush_woman|mushketer|mushketer_mp|skeleton|swim|test|towngirl|whore|woman|"; }
	if (sAct == "dialog_stay8") { sL = "|Angellica|Danielle|YokoDias|armor|man|man2|man_kvl2|mush_Angellica|mush_Danielle|mush_Jessika|mush_YokoDias|mush_man2|mush_man_kvl2|mush_towngirl2|mush_whore|mush_woman|mushketer|mushketer_mp|skeleton|swim|test|towngirl|whore|woman|"; }
	if (sAct == "dialog_stay9") { sL = "|Angellica|Danielle|YokoDias|armor|man|man2|man_kvl2|mush_Angellica|mush_Danielle|mush_Jessika|mush_YokoDias|mush_man2|mush_man_kvl2|mush_towngirl2|mush_whore|mush_woman|mushketer|mushketer_mp|skeleton|swim|test|towngirl|whore|woman|"; }
	if (sAct == "Gov_Dialog_1") { sL = "|armor|man|man_kvl2|skeleton|swim|whore|"; }
	if (sAct == "Gov_Dialog_2") { sL = "|armor|man|man_kvl2|skeleton|swim|whore|"; }
	if (sAct == "Gov_Dialog_3") { sL = "|armor|man|man_kvl2|skeleton|swim|whore|"; }
	if (sAct == "Gov_LegOnLeg") { sL = "|Angellica|YokoDias|armor|man|man2|man_kvl2|skeleton|swim|test|whore|"; }
	if (sAct == "Gov_Look_Around") { sL = "|Angellica|YokoDias|armor|man|man2|man_kvl2|skeleton|swim|test|whore|"; }
	if (sAct == "Gov_ObserveHands") { sL = "|Angellica|YokoDias|armor|man|man2|man_kvl2|skeleton|swim|test|whore|"; }
	if (sAct == "Gov_think_1") { sL = "|Angellica|YokoDias|armor|man|man2|man_kvl2|skeleton|swim|test|whore|"; }
	if (sAct == "Gov_think_2") { sL = "|Angellica|YokoDias|armor|man|man2|man_kvl2|skeleton|swim|test|whore|"; }
	if (sAct == "Ground_Afraid") { sL = "|armor|man|man2|skeleton|swim|whore|"; }
	if (sAct == "Ground_Beg") { sL = "|armor|man|man2|skeleton|swim|whore|"; }
	if (sAct == "Ground_look_around") { sL = "|armor|man|man2|skeleton|swim|whore|"; }
	if (sAct == "Ground_Scratch") { sL = "|armor|man|man2|skeleton|swim|whore|"; }
	if (sAct == "Ground_SitDown") { sL = "|armor|man|man2|skeleton|swim|whore|"; }
	if (sAct == "Ground_sitting") { sL = "|Angellica|YokoDias|armor|man|man2|man_kvl2|skeleton|swim|test|whore|"; }
	if (sAct == "Ground_StandUp") { sL = "|armor|man|man2|skeleton|swim|whore|"; }
	if (sAct == "idle_1") { sL = "|Angellica|Danielle|YokoDias|armor|jessika|man|man2|man_kvl2|mush_Angellica|mush_Danielle|mush_Jessika|mush_YokoDias|mush_man2|mush_man_kvl2|mush_towngirl2|mush_whore|mush_woman|mushketer|mushketer_mp|skeleton|swim|test|towngirl|towngirl2|towngirl3|whore|woman|"; }
	if (sAct == "idle_10") { sL = "|Angellica|Danielle|YokoDias|armor|jessika|man|man2|man_kvl2|mush_Angellica|mush_Danielle|mush_Jessika|mush_YokoDias|mush_man2|mush_man_kvl2|mush_towngirl2|mush_whore|mush_woman|mushketer|mushketer_mp|skeleton|swim|test|towngirl|towngirl2|towngirl3|whore|woman|"; }
	if (sAct == "idle_11") { sL = "|Angellica|Danielle|YokoDias|armor|man|man2|man_kvl2|mush_Angellica|mush_Danielle|mush_Jessika|mush_YokoDias|mush_man2|mush_man_kvl2|mush_towngirl2|mush_whore|mush_woman|mushketer|mushketer_mp|skeleton|swim|test|towngirl|whore|woman|"; }
	if (sAct == "idle_2") { sL = "|Angellica|Danielle|YokoDias|armor|jessika|man|man2|man_kvl2|mush_Angellica|mush_Danielle|mush_Jessika|mush_YokoDias|mush_man2|mush_man_kvl2|mush_towngirl2|mush_whore|mush_woman|mushketer|mushketer_mp|skeleton|swim|test|towngirl|towngirl2|towngirl3|whore|woman|"; }
	if (sAct == "idle_3") { sL = "|Angellica|Danielle|YokoDias|armor|jessika|man|man2|man_kvl2|mush_Angellica|mush_Danielle|mush_Jessika|mush_YokoDias|mush_man2|mush_man_kvl2|mush_towngirl2|mush_whore|mush_woman|mushketer|mushketer_mp|skeleton|swim|test|towngirl|towngirl2|towngirl3|whore|woman|"; }
	if (sAct == "idle_4") { sL = "|Angellica|Danielle|YokoDias|armor|jessika|man|man2|man_kvl2|mush_Angellica|mush_Danielle|mush_Jessika|mush_YokoDias|mush_man2|mush_man_kvl2|mush_towngirl2|mush_whore|mush_woman|mushketer|mushketer_mp|skeleton|swim|test|towngirl|towngirl2|towngirl3|whore|woman|"; }
	if (sAct == "idle_5") { sL = "|Angellica|Danielle|YokoDias|armor|jessika|man|man2|man_kvl2|mush_Angellica|mush_Danielle|mush_Jessika|mush_YokoDias|mush_man2|mush_man_kvl2|mush_towngirl2|mush_whore|mush_woman|mushketer|mushketer_mp|skeleton|swim|test|towngirl|towngirl2|towngirl3|whore|woman|"; }
	if (sAct == "idle_6") { sL = "|Angellica|Danielle|YokoDias|armor|jessika|man|man2|man_kvl2|mush_Angellica|mush_Danielle|mush_Jessika|mush_YokoDias|mush_man2|mush_man_kvl2|mush_towngirl2|mush_whore|mush_woman|mushketer|mushketer_mp|skeleton|swim|test|towngirl|towngirl2|towngirl3|whore|woman|"; }
	if (sAct == "idle_7") { sL = "|Angellica|Danielle|YokoDias|armor|jessika|man|man2|man_kvl2|mush_Angellica|mush_Danielle|mush_Jessika|mush_YokoDias|mush_man2|mush_man_kvl2|mush_towngirl2|mush_whore|mush_woman|mushketer|mushketer_mp|skeleton|swim|test|towngirl|towngirl2|towngirl3|whore|woman|"; }
	if (sAct == "idle_8") { sL = "|Angellica|Danielle|YokoDias|armor|jessika|man|man2|man_kvl2|mush_Angellica|mush_Danielle|mush_Jessika|mush_YokoDias|mush_man2|mush_man_kvl2|mush_towngirl2|mush_whore|mush_woman|mushketer|mushketer_mp|skeleton|swim|test|towngirl|towngirl2|towngirl3|whore|woman|"; }
	if (sAct == "idle_9") { sL = "|Angellica|Danielle|YokoDias|armor|jessika|man|man2|man_kvl2|mush_Angellica|mush_Danielle|mush_Jessika|mush_YokoDias|mush_man2|mush_man_kvl2|mush_towngirl2|mush_whore|mush_woman|mushketer|mushketer_mp|skeleton|swim|test|towngirl|towngirl2|towngirl3|whore|woman|"; }
	if (sAct == "knicksen") { sL = "|Danielle|towngirl|woman|"; }
	if (sAct == "lay_1") { sL = "|Danielle|armor|man|man2|man_kvl2|skeleton|swim|towngirl|towngirl2|towngirl3|whore|woman|"; }
	if (sAct == "lay_2") { sL = "|Danielle|armor|man|man2|man_kvl2|skeleton|swim|towngirl|towngirl2|whore|woman|"; }
	if (sAct == "Merchant_invite") { sL = "|armor|man|skeleton|swim|whore|"; }
	if (sAct == "Poklon") { sL = "|armor|man|skeleton|swim|whore|"; }
	if (sAct == "Sit2_Idle01") { sL = "|armor|man|man_kvl2|skeleton|swim|whore|"; }
	if (sAct == "Sit2_Idle02") { sL = "|armor|man|man_kvl2|skeleton|swim|whore|"; }
	if (sAct == "Sit2_Idle03") { sL = "|armor|man|man_kvl2|skeleton|swim|whore|"; }
	if (sAct == "Sit2_Idle04") { sL = "|armor|man|man_kvl2|skeleton|swim|whore|"; }
	if (sAct == "Sit2_Idle05") { sL = "|armor|man|man_kvl2|skeleton|swim|whore|"; }
	if (sAct == "Sit2_Idle06") { sL = "|armor|man|man_kvl2|skeleton|swim|whore|"; }
	if (sAct == "Sit2_Idle07") { sL = "|armor|man|man_kvl2|skeleton|swim|whore|"; }
	if (sAct == "Sit_Dialog0") { sL = "|Angellica|Danielle|YokoDias|armor|man|man_kvl2|skeleton|swim|test|whore|"; }
	if (sAct == "Sit_Dialog1") { sL = "|Angellica|Danielle|YokoDias|armor|man|man_kvl2|skeleton|swim|test|whore|"; }
	if (sAct == "Sit_Dialog2") { sL = "|Angellica|Danielle|YokoDias|armor|man|man_kvl2|skeleton|swim|test|whore|"; }
	if (sAct == "Sit_Idle01") { sL = "|Angellica|Danielle|YokoDias|armor|jessika|man|man2|man_kvl2|skeleton|swim|test|whore|"; }
	if (sAct == "Sit_Idle02") { sL = "|Angellica|Danielle|YokoDias|armor|jessika|man|man2|man_kvl2|skeleton|swim|test|whore|"; }
	if (sAct == "Sit_Idle03") { sL = "|Angellica|Danielle|YokoDias|armor|man|man_kvl2|skeleton|swim|test|whore|"; }
	if (sAct == "Sit_Idle04") { sL = "|Angellica|Danielle|YokoDias|armor|man|man_kvl2|skeleton|swim|test|whore|"; }
	if (sAct == "Sit_Idle05") { sL = "|Angellica|Danielle|YokoDias|armor|man|man_kvl2|skeleton|swim|test|whore|"; }
	if (sAct == "Sit_Idle06") { sL = "|Angellica|Danielle|YokoDias|armor|man|man_kvl2|skeleton|swim|test|whore|"; }
	if (sAct == "Sit_Look_Around") { sL = "|Angellica|Danielle|YokoDias|armor|jessika|man|man2|man_kvl2|skeleton|swim|test|whore|"; }
	if (sAct == "Sit_Lower_head") { sL = "|Angellica|Danielle|YokoDias|armor|jessika|man|man2|man_kvl2|skeleton|swim|test|whore|"; }
	if (sL == "") { return false; }
	if (findsubstr(sL, "|" + sAni + "|", 0) >= 0) { return true; }
	return false;
}

string Emo_StartL(int i)
{
	if (i == 0) { return "Ground_SitDown"; }
	if (i == 1) { return "Ground_SitDown"; }
	if (i == 2) { return ""; }
	if (i == 3) { return "bow,knicksen"; }
	if (i == 4) { return ""; }
	if (i == 5) { return ""; }
	if (i == 6) { return ""; }
	if (i == 7) { return "Merchant_invite"; }
	if (i == 8) { return ""; }
	if (i == 9) { return ""; }
	if (i == 10) { return ""; }
	if (i == 11) { return ""; }
	if (i == 12) { return ""; }
	if (i == 13) { return ""; }
	if (i == 14) { return "Poklon"; }
	if (i == 15) { return ""; }
	if (i == 16) { return ""; }
	if (i == 17) { return ""; }
	if (i == 18) { return ""; }
	if (i == 19) { return ""; }
	if (i == 20) { return ""; }
	if (i == 21) { return ""; }
	if (i == 22) { return ""; }
	return "";
}

string Emo_LoopL(int i)
{
	if (i == 0) { return "Ground_sitting,Ground_sitting,Ground_look_around,Ground_Scratch"; }
	if (i == 1) { return "Ground_Beg"; }
	if (i == 2) { return "dialog_stay1,dialog_stay2,dialog_stay3,dialog_stay4,dialog_stay5,dialog_stay6,dialog_stay7,dialog_stay8,dialog_stay9"; }
	if (i == 3) { return ""; }
	if (i == 4) { return "Gov_think_1,Gov_think_2"; }
	if (i == 5) { return "Gov_ObserveHands"; }
	if (i == 6) { return "Gov_Look_Around,Barman_look_around"; }
	if (i == 7) { return ""; }
	if (i == 8) { return "afraid"; }
	if (i == 9) { return "idle_2,idle_3,idle_4"; }
	if (i == 10) { return "Gov_Dialog_1,Gov_Dialog_2,Gov_Dialog_3"; }
	if (i == 11) { return "dialog_stay10,dialog_stay11,dialog_stay12,dialog_stay13,dialog_stay14,dialog_stay15"; }
	if (i == 12) { return "Barman_lean,Barman_idle"; }
	if (i == 13) { return "Barman_stand_back"; }
	if (i == 14) { return ""; }
	if (i == 15) { return "idle_1,idle_5,idle_6,idle_7,idle_8,idle_9,idle_10,idle_11"; }
	if (i == 16) { return "Ground_Afraid"; }
	if (i == 17) { return "lay_1"; }
	if (i == 18) { return "lay_2"; }
	if (i == 19) { return "Sit_Idle01,Sit_Idle02,Sit_Idle03,Sit_Idle04,Sit_Idle05,Sit_Idle06,Sit_Look_Around,Sit_Lower_head"; }
	if (i == 20) { return "Sit_Dialog0,Sit_Dialog1,Sit_Dialog2"; }
	if (i == 21) { return "Sit2_Idle01,Sit2_Idle02,Sit2_Idle03,Sit2_Idle04,Sit2_Idle05,Sit2_Idle06,Sit2_Idle07"; }
	if (i == 22) { return "Gov_LegOnLeg"; }
	return "";
}

string Emo_EndL(int i)
{
	if (i == 0) { return "Ground_StandUp"; }
	if (i == 1) { return "Ground_StandUp"; }
	if (i == 2) { return ""; }
	if (i == 3) { return ""; }
	if (i == 4) { return ""; }
	if (i == 5) { return ""; }
	if (i == 6) { return ""; }
	if (i == 7) { return ""; }
	if (i == 8) { return ""; }
	if (i == 9) { return ""; }
	if (i == 10) { return ""; }
	if (i == 11) { return ""; }
	if (i == 12) { return ""; }
	if (i == 13) { return ""; }
	if (i == 14) { return ""; }
	if (i == 15) { return ""; }
	if (i == 16) { return "Ground_StandUp"; }
	if (i == 17) { return "Ground_StandUp"; }
	if (i == 18) { return "Ground_StandUp"; }
	if (i == 19) { return ""; }
	if (i == 20) { return ""; }
	if (i == 21) { return ""; }
	if (i == 22) { return ""; }
	return "";
}

bool Emo_IsSit(int i)
{
	if (i == 19) { return true; }
	if (i == 20) { return true; }
	if (i == 21) { return true; }
	if (i == 22) { return true; }
	return false;
}
string Emo_Name(int i)
{
	if (i == 0) { return "Сесть на землю"; }
	if (i == 1) { return "Просить милостыню"; }
	if (i == 2) { return "Разговаривать"; }
	if (i == 3) { return "Поклон"; }
	if (i == 4) { return "Задуматься"; }
	if (i == 5) { return "Осмотреть руки"; }
	if (i == 6) { return "Оглядеться"; }
	if (i == 7) { return "Пригласить жестом"; }
	if (i == 8) { return "Испуг"; }
	if (i == 9) { return "Ждать, переминаясь"; }
	if (i == 10) { return "Жестикулировать"; }
	if (i == 11) { return "Беседовать"; }
	if (i == 12) { return "Облокотиться"; }
	if (i == 13) { return "Стоять спиной"; }
	if (i == 14) { return "Глубокий поклон"; }
	if (i == 15) { return "Стоять, потягиваясь"; }
	if (i == 16) { return "Сжаться от страха"; }
	if (i == 17) { return "Лечь"; }
	if (i == 18) { return "Прилечь на бок"; }
	if (i == 19) { return "Сесть на стул"; }
	if (i == 20) { return "Сидя беседовать"; }
	if (i == 21) { return "Сидеть вальяжно"; }
	if (i == 22) { return "Нога на ногу"; }
	return "";
}

// the actions of a list the animation of the hero has ("a,b,c" -> "a,c")
string Emo_Filter(string sList, string sAni)
{
	if (sList == "") { return ""; }
	string sOut = "";
	string sA;
	int iN = Emo_Count(sList);
	for (int i = 0; i < iN; i++)
	{
		sA = GetSubStringByNum(sList, i);
		if (Emo_Has(sAni, sA))
		{
			if (sOut != "") { sOut = sOut + ","; }
			sOut = sOut + sA;
		}
	}
	return sOut;
}

int Emo_Count(string sList)
{
	if (sList == "") { return 0; }
	int iN = 1;
	int iP = findsubstr(sList, ",", 0);
	while (iP >= 0)
	{
		iN++;
		iP = findsubstr(sList, ",", iP + 1);
	}
	return iN;
}

string Emo_Ani()
{
	ref mc = GetMainCharacter();
	if (!CheckAttribute(mc, "model.animation")) { return ""; }
	return mc.model.animation;
}

// can the hero play the emote i (the window greys the others)
bool Emo_Can(int i)
{
	string sAni = Emo_Ani();
	if (sAni == "") { return false; }
	string sS = Emo_StartL(i);
	string sL = Emo_LoopL(i);
	if (sS != "" && Emo_Filter(sS, sAni) == "") { return false; }
	if (sL != "" && Emo_Filter(sL, sAni) == "") { return false; }
	return true;
}

void Emo_ApplyKeys()
{
	string sKey = EMO_KEY_DEF;
	if (CheckAttribute(&objControlsState, "keygroups.PrimaryLand.ModEmotes"))
	{
		sKey = objControlsState.keygroups.PrimaryLand.ModEmotes;
		if (sKey == "") { sKey = EMO_KEY_DEF; }
	}
	int iKey = CI_GetKeyCode(sKey);
	if (iKey < 0) { sKey = EMO_KEY_DEF; iKey = CI_GetKeyCode(EMO_KEY_DEF); }
	DeleteAttribute(&objControlsState, "map.controls.ModEmotes");	// an old save brings the control code of its own run
	CI_CreateAndSetControls("PrimaryLand", "ModEmotes", iKey, 0, true);
	Trace("EMO: key " + sKey);
}

void Emo_OnLocation()
{
	if (bEmoOn)
	{
		// a save made while an animation ran: the hero is the player again
		bEmoOn = false;
		iEmoGen++;
		ref mc = GetMainCharacter();
		if (mc.chr_ai.type == LAI_TYPE_ACTOR) { LAi_SetPlayerType(mc); }
	}
	Emo_ApplyKeys();
}

void Emo_Open()
{
	if (sti(InterfaceStates.Launched)) { return; }
	if (!IsEntity(&loadedLocation)) { return; }
	// s86 (user): in the net games too: the hero is an actor of the mod, net\Land.c sends the names of his animation, the copies play them
	ref mc = GetMainCharacter();
	if (LAi_IsDead(mc)) { return; }
	if (LAi_IsFightMode(mc)) { Log_Info("Анимации: уберите оружие"); return; }
	if (mc.chr_ai.type != LAI_TYPE_PLAYER) { return; }
	Interfaces[INTERFACE_NET_DUMP].SectionName = "GPK\mods\EmotesWnd.c";
	Interfaces[INTERFACE_NET_DUMP].IniFile = "RESOURCE\INI\INTERFACES\mods\Emotes.ini";
	if (procInterfacePrepare(INTERFACE_NET_DUMP))
	{
		nPrevInterface = -1;
		CurrentInterface = INTERFACE_NET_DUMP;
		InitInterface(Interfaces[CurrentInterface].IniFile);
	}
}

// the window picked i (after it closed)
void Emo_PlayEv()
{
	int i = GetEventData();
	Emo_Play(i);
}

void Emo_Play(int i)
{
	if (bEmoOn) { return; }
	if (i < 0 || i >= EMO_N) { return; }
	ref mc = GetMainCharacter();
	if (LAi_IsDead(mc) || LAi_IsFightMode(mc)) { return; }
	if (mc.chr_ai.type != LAI_TYPE_PLAYER) { return; }
	if (!Emo_Can(i)) { Log_Info("У этой модели нет такой анимации"); return; }
	string sAni = Emo_Ani();
	string sSit = "";
	if (Emo_IsSit(i))
	{
		sSit = Emo_FindSit(mc);
		// s83: no chair near = the animation as it is, where the hero stands
	}
	sEmoStart = Emo_Filter(Emo_StartL(i), sAni);
	sEmoLoop = Emo_Filter(Emo_LoopL(i), sAni);
	sEmoEnd = Emo_Filter(Emo_EndL(i), sAni);
	bEmoOn = true;
	iEmoCur = i;
	fEmoHp = LAi_GetCharacterHP(mc);
	LAi_SetActorTypeNoGroup(mc);
	bEmoSit = false;
	if (sSit != "")
	{
		float fSx, fSy, fSz;
		GetCharacterPos(mc, &fSx, &fSy, &fSz);
		fEmoX = fSx;
		fEmoY = fSy;
		fEmoZ = fSz;
		bEmoSit = true;
		TeleportCharacterToLocator(mc, "sit", sSit);
	}
	if (sEmoStart != "")
	{
		Emo_Stage(1);
		Emo_Act(GetSubStringByNum(sEmoStart, 0));
	}
	else
	{
		Emo_Stage(2);
		Emo_Act(GetRandSubString(sEmoLoop));
	}
	iEmoGen++;
	PostEvent("Emo_Tick", 300, "l", iEmoGen);
	Trace("EMO: play " + i + " on " + sAni);
}

// the nearest free sit locator within 2.5 m, or ""
string Emo_FindSit(ref mc)
{
	float x, y, z;
	GetCharacterPos(mc, &x, &y, &z);
	string sL = LAi_FindNearestFreeLocator("sit", x, y, z);
	if (sL == "") { return ""; }
	if (!CheckAttribute(&loadedLocation, "locators.sit." + sL + ".x")) { return ""; }
	float dx = stf(loadedLocation.locators.sit.(sL).x) - x;
	float dy = stf(loadedLocation.locators.sit.(sL).y) - y;
	float dz = stf(loadedLocation.locators.sit.(sL).z) - z;
	if (dx*dx + dy*dy + dz*dz > 6.25) { return ""; }
	return sL;
}

void Emo_Stage(int iSt)
{
	iEmoStage = iSt;
	fEmoStageT = 0.0;
}

void Emo_Act(string sAct)
{
	ref mc = GetMainCharacter();
	LAi_ActorAnimation(mc, sAct, "", -1.0);
}

// bNow: no standing up (a hit, the hero taken by something else)
void Emo_Stop(bool bNow)
{
	if (!bEmoOn) { return; }
	if (!bNow)
	{
		if (iEmoStage == 3) { return; }
		if (sEmoEnd != "")
		{
			Emo_Stage(3);
			Emo_Act(GetSubStringByNum(sEmoEnd, 0));
			return;
		}
	}
	Emo_Finish();
}

void Emo_Finish()
{
	bEmoOn = false;
	iEmoGen++;
	ref mc = GetMainCharacter();
	if (mc.chr_ai.type == LAI_TYPE_ACTOR) { LAi_SetPlayerType(mc); }
	if (bEmoSit)
	{
		bEmoSit = false;
		TeleportCharacterToPos(mc, fEmoX, fEmoY, fEmoZ);
	}
	Trace("EMO: end");
}

// the next action when one ended (the next frame: the template of the game ends it first)
void Emo_Next()
{
	int iG = GetEventData();
	if (iG != iEmoGen) { return; }
	if (!bEmoOn) { return; }
	if (iEmoStage == 1)
	{
		if (sEmoLoop != "")
		{
			Emo_Stage(2);
			Emo_Act(GetRandSubString(sEmoLoop));
			return;
		}
		Emo_Finish();
		return;
	}
	if (iEmoStage == 2)
	{
		Emo_Act(GetRandSubString(sEmoLoop));
		return;
	}
	Emo_Finish();
}

void Emo_EndAction()
{
	aref chr = GetEventData();
	if (!bEmoOn) { return; }
	if (sti(chr.index) != GetMainCharacterIndex()) { return; }
	PostEvent("Emo_Next", 0, "l", iEmoGen);
}

void Emo_Tick()
{
	int iG = GetEventData();
	if (iG != iEmoGen) { return; }
	if (!bEmoOn) { return; }
	ref mc = GetMainCharacter();
	if (LAi_IsDead(mc)) { bEmoOn = false; iEmoGen++; return; }
	if (mc.chr_ai.type != LAI_TYPE_ACTOR) { bEmoOn = false; iEmoGen++; Trace("EMO: taken by the game"); return; }
	if (LAi_GetCharacterHP(mc) < fEmoHp - 0.1) { Emo_Stop(true); return; }
	fEmoStageT = fEmoStageT + 0.3;
	if (iEmoStage != 2 && fEmoStageT > EMO_STAGE_MAX)
	{
		Emo_Stage(iEmoStage);
		PostEvent("Emo_Next", 0, "l", iEmoGen);
	}
	PostEvent("Emo_Tick", 300, "l", iEmoGen);
}

void Emo_CtrlOn()
{
	string sCtl = GetEventData();
	if (sCtl == "ModEmotes")
	{
		if (bEmoOn) { Emo_Stop(false); return; }
		Emo_Open();
		return;
	}
	if (!bEmoOn) { return; }
	if (sCtl == "ChrForward" || sCtl == "ChrBackward" || sCtl == "ChrStrafeLeft" || sCtl == "ChrStrafeRight") { Emo_Stop(false); return; }
	if (sCtl == "ChrFightMode") { Emo_Stop(true); }
}
