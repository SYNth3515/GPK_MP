// Mod "emotes": the window of the animations (GPK\mods\emotes.c Emo_Open). A segment: no #include, no default:, no arrays.
void InitInterface(string iniName)
{
	GameInterface.title = "";
	SendMessage(&GameInterface, "ls", MSG_INTERFACE_INIT, iniName);
	SetEventHandler("exitCancel", "EmoW_Cancel", 0);
	SetEventHandler("OnCancel", "EmoW_Cancel", 0);
	SetEventHandler("EmoPick0", "EmoW_P0", 0);
	SetEventHandler("EmoPick1", "EmoW_P1", 0);
	SetEventHandler("EmoPick2", "EmoW_P2", 0);
	SetEventHandler("EmoPick3", "EmoW_P3", 0);
	SetEventHandler("EmoPick4", "EmoW_P4", 0);
	SetEventHandler("EmoPick5", "EmoW_P5", 0);
	SetEventHandler("EmoPick6", "EmoW_P6", 0);
	SetEventHandler("EmoPick7", "EmoW_P7", 0);
	SetEventHandler("EmoPick8", "EmoW_P8", 0);
	SetEventHandler("EmoPick9", "EmoW_P9", 0);
	SetEventHandler("EmoPick10", "EmoW_P10", 0);
	SetEventHandler("EmoPick11", "EmoW_P11", 0);
	SetEventHandler("EmoPick12", "EmoW_P12", 0);
	SetEventHandler("EmoPick13", "EmoW_P13", 0);
	SetEventHandler("EmoPick14", "EmoW_P14", 0);
	SetEventHandler("EmoPick15", "EmoW_P15", 0);
	SetEventHandler("EmoPick16", "EmoW_P16", 0);
	SetEventHandler("EmoPick17", "EmoW_P17", 0);
	SetEventHandler("EmoPick18", "EmoW_P18", 0);
	SetEventHandler("EmoPick19", "EmoW_P19", 0);
	SetEventHandler("EmoPick20", "EmoW_P20", 0);
	SetEventHandler("EmoPick21", "EmoW_P21", 0);
	SetEventHandler("EmoPick22", "EmoW_P22", 0);
	int iFirst = -1;
	for (int i = 0; i < 23; i++)
	{
		SendMessage(&GameInterface, "lsls", MSG_INTERFACE_MSG_TO_NODE, "BTN_EMO_" + i, 0, "#" + Emo_Name(i));
		if (Emo_Can(i))
		{
			if (iFirst < 0) { iFirst = i; }
		}
		else
		{
			SetSelectable("BTN_EMO_" + i, false);
		}
	}
	if (iFirst >= 0) { SetCurrentNode("BTN_EMO_" + iFirst); }
}

void EmoW_Exit(int iPick)
{
	DelEventHandler("exitCancel", "EmoW_Cancel");
	DelEventHandler("OnCancel", "EmoW_Cancel");
	DelEventHandler("EmoPick0", "EmoW_P0");
	DelEventHandler("EmoPick1", "EmoW_P1");
	DelEventHandler("EmoPick2", "EmoW_P2");
	DelEventHandler("EmoPick3", "EmoW_P3");
	DelEventHandler("EmoPick4", "EmoW_P4");
	DelEventHandler("EmoPick5", "EmoW_P5");
	DelEventHandler("EmoPick6", "EmoW_P6");
	DelEventHandler("EmoPick7", "EmoW_P7");
	DelEventHandler("EmoPick8", "EmoW_P8");
	DelEventHandler("EmoPick9", "EmoW_P9");
	DelEventHandler("EmoPick10", "EmoW_P10");
	DelEventHandler("EmoPick11", "EmoW_P11");
	DelEventHandler("EmoPick12", "EmoW_P12");
	DelEventHandler("EmoPick13", "EmoW_P13");
	DelEventHandler("EmoPick14", "EmoW_P14");
	DelEventHandler("EmoPick15", "EmoW_P15");
	DelEventHandler("EmoPick16", "EmoW_P16");
	DelEventHandler("EmoPick17", "EmoW_P17");
	DelEventHandler("EmoPick18", "EmoW_P18");
	DelEventHandler("EmoPick19", "EmoW_P19");
	DelEventHandler("EmoPick20", "EmoW_P20");
	DelEventHandler("EmoPick21", "EmoW_P21");
	DelEventHandler("EmoPick22", "EmoW_P22");
	interfaceResultCommand = RC_INTERFACE_NET_DUMP;
	EndCancelInterface(true);
	if (iPick >= 0) { PostEvent("Emo_PlayEv", 100, "l", iPick); }
}

void EmoW_Cancel() { EmoW_Exit(-1); }
void EmoW_P0() { EmoW_Exit(0); }
void EmoW_P1() { EmoW_Exit(1); }
void EmoW_P2() { EmoW_Exit(2); }
void EmoW_P3() { EmoW_Exit(3); }
void EmoW_P4() { EmoW_Exit(4); }
void EmoW_P5() { EmoW_Exit(5); }
void EmoW_P6() { EmoW_Exit(6); }
void EmoW_P7() { EmoW_Exit(7); }
void EmoW_P8() { EmoW_Exit(8); }
void EmoW_P9() { EmoW_Exit(9); }
void EmoW_P10() { EmoW_Exit(10); }
void EmoW_P11() { EmoW_Exit(11); }
void EmoW_P12() { EmoW_Exit(12); }
void EmoW_P13() { EmoW_Exit(13); }
void EmoW_P14() { EmoW_Exit(14); }
void EmoW_P15() { EmoW_Exit(15); }
void EmoW_P16() { EmoW_Exit(16); }
void EmoW_P17() { EmoW_Exit(17); }
void EmoW_P18() { EmoW_Exit(18); }
void EmoW_P19() { EmoW_Exit(19); }
void EmoW_P20() { EmoW_Exit(20); }
void EmoW_P21() { EmoW_Exit(21); }
void EmoW_P22() { EmoW_Exit(22); }
