void NetClient_DeleteRiggingEnvironment()
{
	DeleteClass(&NCSail);
	DeleteClass(&NCRope);
	DeleteClass(&NCFlag);
	DeleteClass(&NCVant);

	DelEventHandler("NetClient_GetSailTextureData", "NetClient_procGetSailTextureData");
	DelEventHandler("NetClient_GetRiggingData", "NetClient_procGetRiggingData");
	DelEventHandler("NetClient_OnShipSailDamageSound", "NetClient_OnShipSailDamageSound");
}

void NetClient_CreateRiggingEnvironment(int iMsg)
{
	NCSail.Server = false;
	CreateEntity(&NCSail, "NetSail");
	LayerAddObject("net_execute", &NCSail, iClientShipPriorityExecute + 1);
	LayerAddObject("net_realize", &NCSail, iClientShipPriorityRealize + 1);
	LayerAddObject("sea_reflection", &NCSail, 3);
	LayerAddObject("sails_trace", &NCSail, 10);
	NCSail.MinSpeed = 0.05;

	NCRope.Server = false;
	CreateEntity(&NCRope, "NetRope");
	LayerAddObject("net_execute", &NCRope, iClientShipPriorityExecute + 2);
	LayerAddObject("net_realize", &NCRope, iClientShipPriorityRealize + 2);

	NCFlag.Server = false;
	CreateEntity(&NCFlag, "NetFlag");
	LayerAddObject("net_execute", &NCFlag, iClientShipPriorityExecute + 3);
	LayerAddObject("net_realize", &NCFlag, iClientShipPriorityRealize + 3);
	LayerAddObject("sea_reflection", &NCFlag, 3);

	NCVant.Server = false;
	CreateEntity(&NCVant, "NetVant");
	LayerAddObject("net_execute", &NCVant, iClientShipPriorityExecute + 4);
	LayerAddObject("net_realize", &NCVant, iClientShipPriorityRealize + 4);

	SetEventHandler("NetClient_GetSailTextureData", "NetClient_procGetSailTextureData", 0);
	SetEventHandler("NetClient_GetRiggingData", "NetClient_procGetRiggingData", 0);
	SetEventHandler("NetClient_OnShipSailDamageSound", "NetClient_OnShipSailDamageSound", 0);
}

ref NetClient_procGetSailTextureData()
{
	int st, i, sq;
	ref shref;
	aref arEmbl, arSail;
	string attrName;
	int iGerOk = 0;		// COOP s66

	aref arClient = GetEventData();

	DeleteAttribute(&BI_objRetValue, "");
	// sails upgrade
	if (sti(arClient.ship.Upgrades.Sails) == 4)
	{
		// Dedicated Flying Dutchman sail texture; deliberately skip national emblems below.
		BI_objRetValue.normalTex = "ships\parus_common_torn.tga";
	}
	else
	{
		BI_objRetValue.normalTex = "ships\parus_" + NetShipSailUpgrade[sti(arClient.ship.Upgrades.Sails) - 1].str + ".tga";
	}

	BI_objRetValue.sailscolor = argb(255,255,255,255);
	//BI_objRetValue.geraldTex = "Net\Sails\france.tga";
	//BI_objRetValue.geraldTexPointer = 0; // (IDirect3DTexture8*)

	string nationFileName = "ships\parus_common.tga";
	string tmpStr;

	if( CheckAttribute(&arClient,"ship.sails.color") ) {
		BI_objRetValue.sailscolor = sti(arClient.ship.sails.color);
	}

	st = sti(arClient.Ship.Type);
	if (st!=SHIP_NOTUSED)
	{
		shref = Net_GetShipByIndex(st);
		BI_objRetValue.maxSP = shref.sp;

		// s61: no gerald when its texture is not there (the ships of the coop sea: _emptysail_ is no file, the sails with the
		// gerald showed a missing texture)
		int iGerTex = 0;
		if (CheckAttribute(&arClient, "UserData.Sail.Texture")) { iGerTex = sti(arClient.UserData.Sail.Texture); }
		if (iGerTex != 0) { if (!NetClient_SailOk(arClient)) { iGerTex = 0; } }		// COOP s66: its file has to be there
		if (iGerTex != 0) { iGerOk = 1; }
		if (sti(arClient.ship.Upgrades.Sails) != 4 && iGerTex != 0)
		{
			if (CheckAttribute(shref, "GeraldSails"))
			{
				makearef(arEmbl, shref.GeraldSails);
			}
			else
			{
				makearef(arEmbl, shref.NetGeraldSails);
			}

			sq = GetAttributesNum(arEmbl);
			for(i=0; i<sq; i++)
			{
				arSail = GetAttributeN(arEmbl,i);
				attrName = GetAttributeName(arSail);
				tmpStr = GetAttributeValue(arSail);
				if(tmpStr=="1")	{BI_objRetValue.(attrName) = nationFileName;}
				else	{BI_objRetValue.(attrName) = tmpStr;}
			}
		}
	}
	// проставляем гербовый знак (в текстуре или при помощи поинтера на текстуру)
	//BI_objRetValue.geraldTex = "ships\gerald\8ball1.tga";
	//BI_objRetValue.geraldTexPointer = 0; // (IDirect3DTexture8*)

	if (sti(arClient.ship.Upgrades.Sails) == 4) { BI_objRetValue.geraldTexPointer = 0; }
	else
	{
		if (iGerOk) { BI_objRetValue.geraldTexPointer = arClient.UserData.Sail.Texture; }
		else { BI_objRetValue.geraldTexPointer = 0; }		// COOP s66
	}

	return &BI_objRetValue;
}

ref NetClient_procGetRiggingData()
{
	int i,n;

	int retVal = 0;

	string datName = GetEventData();
	
	if(datName=="GetFlagTexNum")
	{
		i = GetEventData();
		n = GetEventData();
		if(i==true)
		{
			switch(n)
			{
			case ENGLAND: retVal = 1; break;
			case FRANCE: retVal = 2; break;
			case SPAIN: retVal = 4; break;
			case PIRATE: retVal = 5; break;
			case HOLLAND: retVal = 0; break;
			}
		}
		else
		{
			switch(n)
			{
			case ENGLAND: retVal = 1; break;
			case FRANCE: retVal = 2; break;
			case SPAIN: retVal = 4; break;
			case PIRATE: retVal = 5; break;
			case HOLLAND: retVal = 0; break;
			}
		}
	}
	if(datName=="GetFlagTexPointer")
	{
		aref arClient = GetEventData();
		retVal = sti(arClient.UserData.Flag.Texture);
	}
	return &retVal;
}

void NetClient_OnShipSailDamageSound()
{
	float x = GetEventData();
	float y = GetEventData();
	float z = GetEventData();

	Play3DSound("ball2sail", x, y, z);
}

void NetClient_OnShipSailDamage(int iMsg)
{
	int wOurClientID = NMGetClientID(iMsg);
	int iSailIndex = NMGetDword(iMsg);		// OPTIMIZATION
	int iSailState = NMGetDword(iMsg);

	SendMessage(&NCSail, "lslll", MSG_SAIL_SCRIPT_PROCESSING, "SailMakeHole", wOurClientID, iSailIndex, iSailState);
}

// COOP s66: the gerald of a profile is drawn only when resource\textures\net\sails\<name>.tga.tx is there (_emptysail_ and the
// names of other games are not: NFGetTexture gave a texture id for them too); the answer is kept for the name
bool NetClient_SailOk(aref rC)
{
	string sN = "";
	if (CheckAttribute(rC, "UserData.Sail")) { sN = rC.UserData.Sail; }
	if (sN == "" || sN == "_emptysail_") { return false; }
	if (CheckAttribute(rC, "UserData.SailChk"))
	{
		if (rC.UserData.SailChk == sN) { return sti(rC.UserData.SailOk); }
	}
	rC.UserData.SailChk = sN;
	rC.UserData.SailOk = 0;
	if (NFExist("resource\textures\" + sUserSailsPath + sN + ".tga.tx") != 0) { rC.UserData.SailOk = 1; }
	if (!sti(rC.UserData.SailOk)) { Trace("COOP s66: no gerald file for <" + sN + ">"); }
	return sti(rC.UserData.SailOk);
}
