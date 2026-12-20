// COOP: Y window = input line + the full chat history (NCChatHist, see client/OnChat.c)
int iChatHistOffset = 0;	// how many lines the view is scrolled up from the newest one

void InitInterface(string iniName)
{
	GameInterface.title = "";

	SendMessage(&GameInterface, "ls", MSG_INTERFACE_INIT, iniName);
	SetEventHandler("OnCancel", "ICancelProcedure", 0);
	SetEventHandler("EditExit", "ChatS_Enter", 0);
	SetEventHandler("OnSend", "ChatS_OnSend", 0);
	SetEventHandler("OnHistUp", "ChatS_HistUp", 0);
	SetEventHandler("OnHistDown", "ChatS_HistDown", 0);
	SetEventHandler("NCEvent_ChatHistory", "ChatS_HistNew", 0);

	iChatHistOffset = 0;
	ChatS_HistoryUpdate();

	// set string say mode
	SetFormatedText("CAPTION_STRING", XI_ConvertString("NetSay_Mode_" + NCSay.Mode));

	FreezeGroupControls("BattleInterfaceControls", true);
	ChatS_Talk(true);		// s87
}

// s87: while the chat line is open on land (no fight, alive) the hero talks: the idles are the talk ones; a step ends them
// (the run plays), the close of the line gives the old idles back. Here (an interface compiles from disk): an old save of
// the host has no new main functions
void ChatS_Talk(bool bOn)
{
	ref mc = GetMainCharacter();
	aref arSrc, arDst;
	if (!bOn)
	{
		if (!CheckAttribute(mc, "ChatTalkIdle")) { return; }
		DeleteAttribute(mc, "actions.idle");
		mc.actions.idle = "";
		makearef(arDst, mc.actions.idle);
		makearef(arSrc, mc.ChatTalkIdle);
		CopyAttributes(arDst, arSrc);
		DeleteAttribute(mc, "ChatTalkIdle");
		mc.actions = "";
		return;
	}
	if (CheckAttribute(mc, "ChatTalkIdle")) { return; }
	if (!IsEntity(mc)) { return; }
	if (!IsEntity(loadedLocation)) { return; }
	if (LAi_IsDead(mc)) { return; }
	if (LAi_IsFightMode(mc)) { return; }
	if (!CheckAttribute(mc, "actions.idle")) { return; }
	if (CheckAttribute(mc, "ModWSw.idle")) { return; }
	if (CheckAttribute(mc, "location"))
	{
		if (findSubStr(mc.location, "UnderWater", 0) >= 0) { return; }
	}
	mc.ChatTalkIdle = "";
	makearef(arDst, mc.ChatTalkIdle);
	makearef(arSrc, mc.actions.idle);
	CopyAttributes(arDst, arSrc);
	DeleteAttribute(mc, "actions.idle");
	mc.actions.idle.i1 = "dialog_stay2";
	mc.actions.idle.i2 = "dialog_stay3";
	mc.actions.idle.i3 = "dialog_stay4";
	mc.actions.idle.i4 = "dialog_stay5";
	mc.actions = "";
}

void IDoExit(int exitCode)
{
	DelEventHandler("OnCancel", "ICancelProcedure");
	DelEventHandler("EditExit", "ChatS_Enter");
	DelEventHandler("OnSend", "ChatS_OnSend");
	DelEventHandler("OnHistUp", "ChatS_HistUp");
	DelEventHandler("OnHistDown", "ChatS_HistDown");
	DelEventHandler("NCEvent_ChatHistory", "ChatS_HistNew");
	ChatS_Talk(false);		// s87

	interfaceResultCommand = exitCode;
	EndCancelInterface(true);
}

void ICancelProcedure()
{
	IDoExit( RC_INTERFACE_NET_CHATSTRING );
}

void ChatS_OnSend()
{
	string sMessage = GameInterface.EDITBOX_STRING.str;
	if (sMessage == "") 
	{
		ICancelProcedure();
		return;
	}
	// COOP s49g: "/size N": the chat N times bigger (1..4), on this machine
	if (ChatS_SizeCmd(sMessage))
	{
		ICancelProcedure();
		return;
	}
	// COOP: the commands of this machine (net\Land.c), they do not go to the chat
	if (NetLand_ChatCmd(sMessage))
	{
		ICancelProcedure();
		return;
	}
	// COOP s49g: the coop host is no client of his server: his line goes to the officers from his server (net\coop\CoopHost.c)
	if (CheckAttribute(&InterfaceStates, "CoopActive") && !bNetClientConnected)
	{
		InterfaceStates.CoopSay = sMessage;
		Event("CoopHost_SayEvent");
		ICancelProcedure();
		return;
	}

	int iSMsg = NMCreate();
	NMAddClientID(iSMsg, wClientID);
	NMAddByte(iSMsg, NC_SAY);
	switch (NCSay.Mode)
	{
		case "Say":			NMAddByte(iSMsg, NSC_SAY_CHAT); break;
		case "Team_Say":	NMAddByte(iSMsg, NSC_SAY_TEAM); break;
		case "Person_Say":	NMAddByte(iSMsg, NSC_SAY_PERSON); break;
	}
	NMAddString(iSMsg, sMessage, 128);
	NetClient_SendMessage(iSMsg, false);
	NMDelete(iSMsg);

	ICancelProcedure();
}

// COOP s49g: "/size" = 1 ... "/size 5" (s49j: x1, x1.5, x2, x3, x4)
bool ChatS_SizeCmd(string sMsg)
{
	if (findSubStr(sMsg, "/size", 0) != 0) { return false; }
	int iLen = strlen(sMsg);
	int iN = 0;
	bool bAny = false;
	for (int i=5; i<iLen; i++)
	{
		string sD = strcut(sMsg, i, i);
		int iDig = findSubStr("0123456789", sD, 0);
		if (iDig < 0)
		{
			if (bAny) { break; }
			continue;
		}
		iN = iN * 10 + iDig;
		bAny = true;
	}
	if (!bAny) { iN = 1; }
	if (iN < 1) { iN = 1; }
	if (iN > 5) { iN = 5; }
	InterfaceStates.ChatStep = iN;
	// s49j: the steps x1, x1.5, x2, x3, x4 (the old /size 2 is 3 now)
	float fChatK = 1.0;
	if (iN == 2) { fChatK = 1.5; }
	if (iN == 3) { fChatK = 2.0; }
	if (iN == 4) { fChatK = 3.0; }
	if (iN == 5) { fChatK = 4.0; }
	NCSay.FontScale = fChatK;
	int iLines = makeint(11.0 / fChatK);
	if (iLines < 3) { iLines = 3; }
	NCSay.ChatLines = iLines;
	object oCs;
	oCs.Step = iN;
	Net_SaveFile(false, &oCs, "ChatSize.nsv");
	Log_SetStringToLog("Размер чата: " + iN + " из 5");
	Trace("COOP s49j: the chat size step " + iN);
	return true;
}

void ChatS_Enter()
{
	string sEditControl = GetEventData();
	if (sEditControl != "EDITBOX_STRING") return;

	ChatS_OnSend();
}

void ChatS_HistoryUpdate()
{
	int i;

	if (!CheckAttribute(&NCChatHist, "Num"))
	{
		SetFormatedText("TEXT_HISTORY", "");
		return;
	}

	int iNum = sti(NCChatHist.Num);
	int iBase = sti(NCChatHist.First);

	int iMaxOffset = iNum - iBase - iNetChatHistPage;
	if (iMaxOffset < 0) { iMaxOffset = 0; }
	if (iChatHistOffset > iMaxOffset) { iChatHistOffset = iMaxOffset; }
	if (iChatHistOffset < 0) { iChatHistOffset = 0; }

	int iLast = iNum - iChatHistOffset;
	// s76: from the newest line back while the lines of the window last (a long line takes several: ~46 letters a line)
	int iFirst = iLast;
	int iRows = 0;
	int iRowsMax = 21;
	while (iFirst > iBase)
	{
		string sAtR = "l" + (iFirst - 1);
		int iLen = 1;
		if (CheckAttribute(&NCChatHist, "Lines." + sAtR)) { iLen = strlen(NCChatHist.Lines.(sAtR)); }
		int iR = 1 + iLen / 46;
		if (iRows + iR > iRowsMax && iRows > 0) { break; }
		iRows = iRows + iR;
		iFirst = iFirst - 1;
	}
	if (iFirst < iBase) { iFirst = iBase; }

	string sText = "";
	for (i=iFirst; i<iLast; i++)
	{
		string sAttr = "l" + i;
		string sLine = NCChatHist.Lines.(sAttr);
		if (sText != "") { sText = sText + "\n"; }
		sText = sText + sLine;
	}

	SetFormatedText("TEXT_HISTORY", sText);
}

// scroll to older / newer lines (buttons and mouse wheel / arrow keys on the input line)
void ChatS_HistUp()
{
	iChatHistOffset = iChatHistOffset + 4;
	ChatS_HistoryUpdate();
}

void ChatS_HistDown()
{
	iChatHistOffset = iChatHistOffset - 4;
	ChatS_HistoryUpdate();
}

// a new line came while the window is open: keep the scrolled position, the newest lines stay at the bottom
void ChatS_HistNew()
{
	if (iChatHistOffset > 0) { iChatHistOffset++; }
	ChatS_HistoryUpdate();
}
