
#include "GPK\dialog_func.c"


#define EVENT_DIALOG_START		"evntDialogStart"
#define EVENT_DIALOG_EXIT		"evntDialogExit"

#event_handler("dlgReady", "StartDialogWithMainCharacter");
#event_handler("EmergencyDialogExit","DialogExit");
#event_handler("Dialog_CoopRemote", "Dialog_CoopRemote");
#event_handler("Dialog_CoopGuard", "Dialog_CoopGuard");		// COOP s77: net\coop\CoopHost.c CoopHost_DlgTick		// COOP s68: net\coop\CoopHost.c CoopHost_DlgReq
#event_handler("Dialog_CoopLastOff", "Dialog_CoopLastOff");		// COOP s69

extern void ProcessDialogEvent();
extern void ProcessCommonDialogEvent(ref NPChar, aref Link, aref NextDiag); // метод, содержащий ветку квест и др ветки конкрентого НПС

bool dialogDisable = false;
object	Dialog;
ref		CharacterRef;
bool	dialogRun = false;

bool	dialogSelf = false;

string  FullDialogPath;
string	PathDlgLngExtn = "";//fix
object oDlgCoopL;		// COOP s67: Dialog_CoopLater
string sDlgCoopText = "";
string sDlgCoopNode = "";
int iDlgCoopW = -1;		// COOP s68: the player (client) that talks in the name of the host now (no window here), -1 none
int iDlgCoopBy = -1;	// his officer (the NPC turns to him)
bool bDlgCoopLead = false;		// COOP s74: the remote dialog runs on the leader of an own location for another player (net\coop\CoopClient.c)
bool bDlgCoopGuardTold = false;	// COOP s77: Dialog_CoopGuard has told the log
int iDlgCoopLastW = -1;	// COOP s69: the player of the remote dialog that has just ended (the window it opens is his)

string dialogEditStrings[10];

void  ProcessCommonDialog(ref NPChar, aref Link, aref NextDiag)
{
    ProcessCommonDialogEvent(NPChar, Link, NextDiag);
}
//Инициализация
void DialogsInit()
{
	//Quest_Init();				//Инициализация начального состояния слухов и информации об NPC ------- Ренат
	Set_inDialog_Attributes(); // boal
}

//Начать диалог
bool DialogMain(ref Character)
{
	//Если диалог запущен, выходим
	if(dialogRun != false) return false;
	//Ссылка на главного персонажа
	ref mainChr = GetMainCharacter();
	//Если когото не заведено, выходим
	if(!IsEntity(mainChr)) return false;
	if(!IsEntity(Character)) return false;
	if(LAi_IsDead(mainChr)) return false;
	if(LAi_IsDead(Character)) return false;
	//Проверим на существование текущего нода
	if(!CheckAttribute(Character, "Dialog.CurrentNode"))
	{
		Trace("Dialog: Character <" + Character.id + "> can't have field Dialog.CurrentNode, exit from dialog!")
		return false;
	}
	//Если персонаж не готов говорить выходим
	if(!LAi_Character_CanDialog(mainChr, Character)) return false;
	//Если персонаж не готов говорить выходим
	if(!LAi_Character_CanDialog(Character, mainChr)) return false;
	//Сохраняем ссыклу на того с кем говорим
	CharacterRef = Character;
	// Попытка загрузить текст дилога
	if( !LoadDialogFiles(Character.Dialog.Filename) ) {
		// имеем ошибочный диалог
		if( !LoadDialogFiles("error_dialog.c") ) {
			return false;
		}
	}
	//Можем начинать диалог
	dialogRun = true;
	dialogSelf = false;
	iDlgCoopLastW = -1;		// COOP s69: the dialog of the host himself: his windows are his
	NetClient_CoopFxStart(255);		// COOP s74: a player of the coop in an own location: the money / the reputation of the host
	LAi_Character_StartDialog(mainChr, Character);
	LAi_Character_StartDialog(Character, mainChr);
	SendMessage(mainChr, "lsl", MSG_CHARACTER_EX_MSG, "InDialog", 1);
	SendMessage(Character, "lsl", MSG_CHARACTER_EX_MSG, "InDialog", 1);	
	//Запускаем диалог
	//Trace("Dialog: dialog path for character <" + Character.id + "> = " + FullDialogPath);
	Dialog.CurrentNode = CharacterRef.Dialog.CurrentNode;
	startDialogMainCounter = 0;
	SetEventHandler("frame", "StartDialogMain", 1);
	SetTimeScale(0.0);
	if (locCameraCurMode == LOCCAMERA_FOLLOW && !CheckAttribute(loadedLocation, "lockCamAngle") && mainChr.location.group != "sit") // для квестов
	{
		SetCameraDialogMode(Character);  // boal
	}
	return true;	
}

int startDialogMainCounter = 0;
int dialogWaitGreetingSound = 0;
string dialogGreetingSound = "";

void StartDialogMain()
{
	startDialogMainCounter++;
	if(startDialogMainCounter < 3) return;
	
	DelEventHandler("frame", "StartDialogMain");

	CreateEntity(&Dialog, "dialog");
	Dialog.headModel = CharacterRef.headModel;
	Dialog.gender = CharacterRef.sex;

	DeleteAttribute(&Dialog,"Links");
	DeleteAttribute(&Dialog,"Text");

	if(CheckAttribute(CharacterRef, "greeting"))
	{
		if(CharacterRef.greeting != "")
		{
			if (!CheckAttribute(CharacterRef, "greeting.minute"))
			{
				dialogGreetingSound = CharacterRef.greeting;
				dialogWaitGreetingSound = 0;
				SetEventHandler("frame", "DialogPlayGreeting", 1);
			}
			else
			{
				if (sti(CharacterRef.greeting.minute) != sti(Environment.date.min))
				{
					dialogGreetingSound = CharacterRef.greeting;
					dialogWaitGreetingSound = 0;
					SetEventHandler("frame", "DialogPlayGreeting", 1);
				}
			}
		}
	}

	object persRef = GetCharacterModel(Characters[GetMainCharacterIndex()]);
	SendMessage(&Dialog, "lii", 0, &Characters[GetMainCharacterIndex()], &persRef);

	object charRef = GetCharacterModel(Characters[makeint(CharacterRef.index)]);
	SendMessage(&Dialog, "lii", 1, &Characters[makeint(CharacterRef.index)], &charRef);

	LayerCreate("realize",1);
	LayerSetRealize("realize",1);
	LayerAddObject("realize",Dialog,-256);
	Set_inDialog_Attributes();
	ProcessDialogEvent();

	SetEventHandler("DialogEvent","ProcessDialogEvent",0);
	SetEventHandler("DialogEvent","Dialog_CoopEv",0);		// COOP s67: the dialog of the coop host goes to the chat of the players
	SetEventHandler("Dialog_CoopLater","Dialog_CoopLater",0);
	sDlgCoopText = "";
	DeleteAttribute(&oDlgCoopL, "");
	Dialog_CoopEv();
	//SetEventHandler("DialogCancel","DialogExit",0);

	Event(EVENT_DIALOG_START,"");
}

void DialogPlayGreeting()
{
	dialogWaitGreetingSound++;
	if(dialogWaitGreetingSound < 10) return;
	dialogWaitGreetingSound = 0;
	DelEventHandler("frame", "DialogPlayGreeting");
	//Dialog.greeting = LanguageGetLanguage() + " " + CharacterRef.greeting;
	Dialog.greeting = CharacterRef.greeting;
	CharacterRef.greeting.minute = GetMinute();
	//Dialog.greeting = "Gr_Barmen";
}

//Начать диалог с самим собой
void SelfDialog(ref Character)
{
	//Если диалог запущен, выходим
	if(dialogRun != false) return false;
	//Если когото не заведено, выходим
	if(!IsEntity(Character)) return false;
	//Проверим на существование текущего нода
	if(!CheckAttribute(Character, "Dialog.CurrentNode"))
	{
		Trace("SelfDialog: Character <" + Character.id + "> can't have field Dialog.CurrentNode, exit from dialog!")
		return false;
	}
	//Сохраняем ссыклу на того с кем говорим
	CharacterRef = Character;
	// Попытка загрузить текст дилога
	if( !LoadDialogFiles(Character.Dialog.Filename) ) {
		// имеем ошибочный диалог
		if( !LoadDialogFiles("error_dialog.c") ) {
			return false;
		}
	}
	//Если персонаж не готов говорить выходим
	LAi_Character_CanDialog(Character, Character);
	//Можем начинать диалог
	dialogRun = true;
	dialogSelf = true;
	SendMessage(Character, "lsl", MSG_CHARACTER_EX_MSG, "InDialog", 1);
	//Запускаем диалог
	Dialog.CurrentNode = CharacterRef.Dialog.CurrentNode;
	//Trace("SelfDialog: dialog path for self character <" + Character.id + "> = " + FullDialogPath);
	CreateEntity(&Dialog, "dialog");
	Dialog.headModel = Character.headModel;
	Dialog.gender = Character.sex;

	object persRef = GetCharacterModel(Characters[GetMainCharacterIndex()]);
	SendMessage(&Dialog, "lii", 0, Character, &persRef);
	SendMessage(&Dialog, "lii", 1, Character, &persRef);
	

	LayerCreate("realize",1);
	LayerSetRealize("realize",1);
	LayerAddObject("realize",Dialog,-256);
	Set_inDialog_Attributes();
	ProcessDialogEvent();

	SetEventHandler("DialogEvent","ProcessDialogEvent",0);
	SetEventHandler("DialogEvent","Dialog_CoopEv",0);		// COOP s67: the dialog of the coop host goes to the chat of the players
	SetEventHandler("Dialog_CoopLater","Dialog_CoopLater",0);
	sDlgCoopText = "";
	DeleteAttribute(&oDlgCoopL, "");
	Dialog_CoopEv();
	//SetEventHandler("DialogCancel","DialogExit",0);	

	Event(EVENT_DIALOG_START,"");
}

//Закончить диалог
void DialogExit()
{
	//Если диалога уже не ведётся, выйдем
	if(dialogRun == false) return;
	DelEventHandler("frame", "DialogPlayGreeting");
	//Освобождаем ресурсы
	if (iDlgCoopW < 0) { DeleteClass(&Dialog); }		// COOP s68: the remote dialog has no window
	if(FullDialogPath!="")
	{
		if (CheckAttribute(CharacterRef, "FileDialog2"))
		{
		    UnloadSegment(CharacterRef.FileDialog2);
		    // мешало выходу в сегменте DeleteAttribute(CharacterRef, "FileDialog2");
		    //DeleteAttribute(CharacterRef, "FileDialog2Ready");
		}
		UnloadSegment(FullDialogPath);
	}
	if(PathDlgLngExtn!="") UnloadSegment(PathDlgLngExtn);
	if(dialogSelf == false && iDlgCoopW >= 0)		// COOP s68: the remote dialog: the host was not in it
	{
		ref rDlgCoopBy = GetMainCharacter();
		if (iDlgCoopBy >= 0) { makeref(rDlgCoopBy, Characters[iDlgCoopBy]); }
		LAi_Character_EndDialog(rDlgCoopBy, CharacterRef);
		if (IsEntity(CharacterRef)) { SendMessage(CharacterRef, "lsl", MSG_CHARACTER_EX_MSG, "InDialog", 0); }		// COOP s70
	}
	else
	{
	if(dialogSelf == false)
	{
		//Ссылка на главного персонажа
		ref mainChr = GetMainCharacter();
		//Отметим, что персонажи освободились от диалога
		LAi_Character_EndDialog(mainChr, CharacterRef);
		LAi_Character_EndDialog(CharacterRef, mainChr);
		SendMessage(mainChr, "lsl", MSG_CHARACTER_EX_MSG, "InDialog", 0);
		SendMessage(CharacterRef, "lsl", MSG_CHARACTER_EX_MSG, "InDialog", 0);
		// boal
		if (locCameraCurMode != LOCCAMERA_FOLLOW)
		{
			locCameraTarget(mainChr);
			locCameraFollow();
		}
	}else{
		LAi_Character_EndDialog(CharacterRef, CharacterRef);
		SendMessage(CharacterRef, "lsl", MSG_CHARACTER_EX_MSG, "InDialog", 0);
	}
	}
	dialogRun = false;
	//Сообщим об окончании диалога
	PostEvent(EVENT_DIALOG_EXIT, 1, "l", sti(CharacterRef.index));
	if (iDlgCoopW >= 0)		// COOP s68: the player is told (net\coop\CoopHost.c CoopHost_DlgRemote)
	{
		int wDlgCoopEnd = iDlgCoopW;
		iDlgCoopW = -1;
		iDlgCoopBy = -1;
		iDlgCoopLastW = wDlgCoopEnd;		// COOP s69: LaunchStore / LaunchHireCrew / LaunchShipyard right after it are his
		PostEvent("Dialog_CoopLastOff", 1500);
		Dialog_CoopOut(wDlgCoopEnd, 2, "");
	}
}

//Это событие приходит от Player
void StartDialogWithMainCharacter()
{
	if(LAi_IsBoardingProcess()) return;
	if(dialogDisable) return;
	//С кем хотим говорить
	int person = GetEventData();
	//Сими с собой не беседуем
	if(person == GetMainCharacterIndex()) return;
	//С непрогруженными персонажами не беседуем
	if(!IsEntity(&Characters[person])) return;
	//Начинаем диалог
	DialogMain(&Characters[person]);	
	//Trace("Dialog: start dialog " + person + " whith main character");
}

bool LoadDialogFiles(string dialogPath)
{
	//FullDialogPath = "dialogs/" + dialogPath;
	FullDialogPath = "GPK\dialogs\" + LanguageGetLanguage() + "\" + dialogPath;

	// Выбор директории с языковыми файлами
	//string sLanguageDir = "GPK\dialogs\" + LanguageGetLanguage() + "\";
	//Путь до текста диалога
	/*int iTmp = strlen(dialogPath);
	if(iTmp<3)
	{
		Trace("Dialog: Missing dialog file: " + dialogPath);
		return false;
	}*/
	//PathDlgLngExtn = strcut(dialogPath,0,iTmp-2) + "h";

	//bool retVal = LoadSegment(PathDlgLngExtn);
	bool retVal;
	
	if( !LoadSegment(FullDialogPath) )
	{
		Trace("Dialog: Missing dialog file: " + FullDialogPath);
		retVal = false;
		// лишнее это UnloadSegment(FullDialogPath);
	} else {
		if(!retVal) {
			retVal = true;
			PathDlgLngExtn = "";
		}
	}

	return retVal;
}


string DText(string sString)
{
	return sString;
}

// boal -->
bool SetCameraDialogMode(ref chrRef)
{
	float x1,y1,z1, x2, y2, z2;
	if( false==GetCharacterPos(pchar,&x1,&y1,&z1) ) return false;
    if( false==GetCharacterPos(chrRef,&x2,&y2,&z2) ) return false;

    float a = 0.1;
    float len = GetDistance2D(x1,z1, x2,z2);
	float dx = x1*(1-a)+x2*a;
	float dz = z1*(1-a)+z2*a;
	len = 1;
	float s1 = (dx-x1)*len;
	float s2 = (dz-z1)*len;

    float xcam;
	float zcam;
	if (rand(1) == 0)
	{
		xcam = dx-s2;
		zcam = dz+s1;
	}
	else
	{
		xcam = dx+s2;
		zcam = dz-s1;
	}
	locCameraTarget(chrRef);
	float fH = 1.7;
	if (chrRef.location.group == "sit")
	{
	    fH = 1.15;
	}
	return locCameraToPos(xcam,y1+fH,zcam,false);
}
// boal <--

// COOP s67: the dialog of the coop host in the chat of the players (net\coop\CoopHost.c CoopHost_DlgEv): after every step the
// text of the NPC (when it is new) and the answer the host has chosen (the link of the last list that goes to the node now).
// Single player: InterfaceStates.CoopActive is not there, nothing (the globals are at the top of the file)

void Dialog_CoopEv()
{
	if (!CheckAttribute(&InterfaceStates, "CoopActive")) { return; }
	if (CheckAttribute(&Dialog, "CurrentNode")) { sDlgCoopNode = Dialog.CurrentNode; }
	PostEvent("Dialog_CoopLater", 1);
}

void Dialog_CoopLater()
{
	if (!CheckAttribute(&InterfaceStates, "CoopActive")) { return; }
	if (!dialogRun) { return; }
	aref arL, arO;
	makearef(arL, oDlgCoopL);
	int n = GetAttributesNum(arL);
	for (int i=0; i<n; i++)
	{
		arO = GetAttributeN(arL, i);
		if (!CheckAttribute(arO, "go")) { continue; }
		if (arO.go != sDlgCoopNode) { continue; }
		string sAns = GetAttributeValue(arO);
		if (sAns != "") { Event("CoopHost_DlgEvent", "lss", 0, GetFullName(pchar), sAns); }
		break;
	}
	sDlgCoopNode = "";
	DeleteAttribute(&oDlgCoopL, "");
	if (CheckAttribute(&Dialog, "Links"))
	{
		aref arD;
		makearef(arD, Dialog.Links);
		CopyAttributes(&oDlgCoopL, arD);
	}
	string sT = "";
	if (CheckAttribute(&Dialog, "Text")) { sT = Dialog.Text; }
	if (sT == "") { return; }
	if (sT == sDlgCoopText) { return; }
	sDlgCoopText = sT;
	string sWho = "NPC";
	if (CheckAttribute(CharacterRef, "id")) { sWho = GetFullName(CharacterRef); }
	Event("CoopHost_DlgEvent", "lss", 1, sWho, sT);
}

// COOP s68: a player of the coop game talks to an NPC of the location of the host in the name of the host (the switch of the
// server window "Игроки говорят за хоста"). The dialog runs here without a window and without the host: the host keeps playing,
// the texts and the answers go to the player (net\coop\CoopHost.c CoopHost_DlgRemote -> his window of single player), his
// choice comes back as the number of the link. The progress (quests, money, the things) is the one of the host.
//   act 1 start (arg = the NPC, by = the officer of the player), 2 the link number arg, 3 the end
void Dialog_CoopRemote()
{
	int iAct = GetEventData();
	int wID = GetEventData();
	int iArg = GetEventData();
	int iBy = GetEventData();
	if (iAct > 10) { iAct = iAct - 10; bDlgCoopLead = true; }		// COOP s74: 11..13 = the same acts on the leader of an own location
	else
	{
		if (!CheckAttribute(&InterfaceStates, "CoopActive")) { return; }
		bDlgCoopLead = false;
	}
	if (iAct == 1) { Dialog_CoopRStart(wID, iArg, iBy); return; }
	if (iDlgCoopW < 0) { return; }
	if (wID != iDlgCoopW) { return; }
	if (iAct == 2) { Dialog_CoopRPick(iArg); return; }
	if (iAct == 4)		// COOP s87: the start broke on a script error (net\coop\CoopHost.c CoopHost_DlgReq): free the host again
	{
		if (dialogRun) { Dialog_CoopRAbort(); Dialog_CoopOut(wID, 0, "Ошибка в разговоре, попробуй ещё раз"); }
		return;
	}
	if (iAct == 3)
	{
		if (dialogRun) { DialogExit(); }
		iDlgCoopW = -1;
		iDlgCoopBy = -1;
	}
}

void Dialog_CoopRStart(int wID, int iNpc, int iBy)
{
	string sWhy = "";
	ref mainChr = GetMainCharacter();
	if (dialogRun) { sWhy = "Хост сейчас сам в разговоре"; }
	if (sWhy == "") { if (iNpc < 0 || iNpc >= TOTAL_CHARACTERS) { sWhy = "Этого человека уже нет"; } }
	if (sWhy != "") { Dialog_CoopOut(wID, 0, sWhy); return; }
	ref chr = GetCharacter(iNpc);
	bool bDlgSolo = CheckAttribute(chr, "CoopSoloTalk");		// COOP s70: an NPC of the own location of the player (not loaded here)
	DeleteAttribute(chr, "CoopSoloTalk");
	if (!IsEntity(chr) && !bDlgSolo) { sWhy = "Этого человека уже нет"; }
	if (sWhy == "" && !bDlgSolo) { if (!IsEntity(mainChr)) { sWhy = "Хоста нет в локации"; } }		// COOP s77: a sailor of his deck while he sails
	if (sWhy == "" && !bDlgSolo) { if (LAi_IsDead(chr)) { sWhy = "Он мёртв"; } }
	if (sWhy == "") { if (LAi_IsDead(mainChr)) { sWhy = "Хост мёртв"; } }
	if (sWhy == "") { if (!CheckAttribute(chr, "Dialog.CurrentNode")) { sWhy = "С ним нельзя говорить"; } }
	if (sWhy == "" && !bDlgSolo) { if (!LAi_Character_CanDialog(mainChr, chr)) { sWhy = "Он сейчас не может говорить"; } }
	if (sWhy != "") { Dialog_CoopOut(wID, 0, sWhy); return; }
	CharacterRef = chr;
	if (!LoadDialogFiles(chr.Dialog.Filename))
	{
		if (!LoadDialogFiles("error_dialog.c")) { Dialog_CoopOut(wID, 0, "Нет файла разговора"); return; }
	}
	dialogRun = true;
	dialogSelf = false;
	iDlgCoopW = wID;
	iDlgCoopBy = -1;
	bDlgCoopGuardTold = false;
	ref rDlgBy = mainChr;
	if (iBy >= 0 && iBy < TOTAL_CHARACTERS)
	{
		if (IsEntity(&Characters[iBy])) { makeref(rDlgBy, Characters[iBy]); iDlgCoopBy = iBy; }
	}
	if (iDlgCoopBy >= 0) { LAi_Character_StartDialog(rDlgBy, chr); }		// the NPC turns to the officer of the player; COOP s77: not to the host
	if (IsEntity(chr)) { SendMessage(chr, "lsl", MSG_CHARACTER_EX_MSG, "InDialog", 1); }
	DeleteAttribute(&Dialog, "Links");
	DeleteAttribute(&Dialog, "Text");
	Dialog.CurrentNode = CharacterRef.Dialog.CurrentNode;
	Set_inDialog_Attributes();
	SetEventHandler("Dialog_CoopLater", "Dialog_CoopLater", 0);
	sDlgCoopText = "";
	DeleteAttribute(&oDlgCoopL, "");
	Trace("COOP s68: remote dialog of the player " + wID + " with " + chr.id + " (" + chr.Dialog.Filename + ", node " + Dialog.CurrentNode + ")");
	ProcessDialogEvent();
	Dialog_CoopEv();
	Dialog_CoopRSend(wID);
}

// COOP s87: a remote dialog whose start broke: dialogRun stayed true and every later dialog got "Хост сейчас сам в разговоре"
void Dialog_CoopRAbort()
{
	if (IsEntity(CharacterRef)) { SendMessage(CharacterRef, "lsl", MSG_CHARACTER_EX_MSG, "InDialog", 0); }
	if (iDlgCoopBy >= 0)
	{
		ref rDlgAbBy;
		makeref(rDlgAbBy, Characters[iDlgCoopBy]);
		LAi_Character_EndDialog(rDlgAbBy, CharacterRef);
	}
	dialogRun = false;
	iDlgCoopW = -1;
	iDlgCoopBy = -1;
	Trace("COOP s87: the broken remote dialog is dropped");
}

// the texts to the player while the dialog goes on (DialogExit tells the end itself)
void Dialog_CoopRSend(int wID)
{
	if (!dialogRun) { return; }
	if (iDlgCoopW != wID) { return; }
	Dialog_CoopOut(wID, 1, "");
}

// the link k (the order of Dialog.Links) as the window of single player chooses it: CurrentNode = its go, then the dialog
void Dialog_CoopRPick(int k)
{
	int wID = iDlgCoopW;
	if (!dialogRun) { return; }
	if (!CheckAttribute(&Dialog, "Links")) { Dialog_CoopRSend(wID); return; }
	aref arDcL;
	makearef(arDcL, Dialog.Links);
	if (k < 0 || k >= GetAttributesNum(arDcL)) { Dialog_CoopRSend(wID); return; }
	aref arDcO;
	arDcO = GetAttributeN(arDcL, k);
	string sGo = "";
	if (CheckAttribute(arDcO, "go")) { sGo = arDcO.go; }
	if (sGo == "") { Dialog_CoopRSend(wID); return; }
	Dialog.CurrentNode = sGo;
	Dialog_CoopEv();
	ProcessDialogEvent();
	Dialog_CoopRSend(wID);
}

// COOP s69: interface\interface.c LaunchStore / LaunchHireCrew / LaunchShipyard ask here: a window the remote dialog of a player
// opens goes to that player (net\coop\CoopHost.c CoopHost_RemoteIf: the store window on his machine, the crew and the
// shipyard as the next steps of his dialog). True = taken, the host gets no window. iKind 1 store (iArg its number),
// 2 the crew of the tavern, 3 the shipyard (iArg the shipyarder); s70: 4 the item trader (iArg the trader), 5 the cannons
// (iArg the store), 6 the emblem of the sails (iArg the shipyarder)
bool Dialog_CoopRIf(int iKind, int iArg)
{
	if (!CheckAttribute(&InterfaceStates, "CoopActive")) { return false; }
	int wIf = iDlgCoopW;
	if (wIf < 0) { wIf = iDlgCoopLastW; }
	if (wIf < 0) { return false; }
	DeleteAttribute(&InterfaceStates, "CoopIfTaken");
	Event("CoopHost_RemoteIf", "lll", wIf, iKind, iArg);
	if (!CheckAttribute(&InterfaceStates, "CoopIfTaken")) { return false; }
	DeleteAttribute(&InterfaceStates, "CoopIfTaken");
	iDlgCoopLastW = -1;
	return true;
}

void Dialog_CoopLastOff()
{
	iDlgCoopLastW = -1;
}

// COOP s74: the texts of a remote dialog: to the host (net\coop\CoopHost.c CoopHost_DlgRemote) or, on the leader of an own
// location, through the host to the player (net\coop\CoopClient.c NetClient_CoopLDlgOut)
void Dialog_CoopOut(int wID, int iK, string sWhy)
{
	if (bDlgCoopLead) { NetClient_CoopLDlgOut(wID, iK, sWhy); return; }
	Event("CoopHost_DlgRemote", "lls", wID, iK, sWhy);
}

// COOP s76: the keys of the host while a player talks in his name (iDlgCoopW): all but his own dialog and windows
bool Dialog_CoopHostFree(string sCtl)
{
	if (iDlgCoopW < 0) { return false; }
	if (bDlgCoopLead) { return false; }
	if (sCtl == "ChrAction") { return false; }
	if (sCtl == "Interface") { return false; }
	if (sCtl == "MainMenu") { return false; }
	if (sCtl == "MainMenuDouble") { return false; }
	if (sCtl == "QuickSave") { return false; }
	if (sCtl == "QuickLoad") { return false; }
	return true;
}

// COOP s77: while a player talks in the name of the host (iDlgCoopW) the hero of the host stays a free player: no dialog mark of the
// engine, the template of the player (net\coop\CoopHost.c CoopHost_DlgTick). What was wrong goes to the log once
void Dialog_CoopGuard()
{
	if (iDlgCoopW < 0) { return; }
	if (bDlgCoopLead) { return; }
	ref mc = GetMainCharacter();
	if (!IsEntity(mc)) { return; }
	string sTp = "";
	string sTm = "";
	if (CheckAttribute(mc, "chr_ai.type")) { sTp = mc.chr_ai.type; }
	if (CheckAttribute(mc, "chr_ai.tmpl")) { sTm = mc.chr_ai.tmpl; }
	SendMessage(mc, "lsl", MSG_CHARACTER_EX_MSG, "InDialog", 0);
	if (sTp == "player")
	{
		if (sTm != "player")
		{
			if (!bDlgCoopGuardTold) { Trace("COOP s77: the hero of the host had the template <" + sTm + "> in the dialog of a player: the player again"); }
			bDlgCoopGuardTold = true;
			LAi_tmpl_player_InitTemplate(mc);
		}
		return;
	}
	if (!bDlgCoopGuardTold) { Trace("COOP s77: the hero of the host has the type <" + sTp + "> / <" + sTm + "> in the dialog of a player"); }
	bDlgCoopGuardTold = true;
}

// COOP s78: the money a dialog checks: the own money of the player who talks for the host (the money of his officer,
// net\coop\CoopHost.c CoopHost_OffMoney), else the money of the host
int Dialog_CoopMoney()
{
	if (iDlgCoopW < 0) { return sti(pchar.money); }
	DeleteAttribute(&InterfaceStates, "CoopOffMoney");
	Event("CoopHost_OffMoney", "l", iDlgCoopW);
	if (!CheckAttribute(&InterfaceStates, "CoopOffMoney")) { return 0; }
	return sti(InterfaceStates.CoopOffMoney);
}
