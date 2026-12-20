object	NCShipCamera, NCDeckCamera;

// COOP s34: the colours of the crosshair of the deck camera (alpha 0 as before: the technique "Crosshair" does not use it)
#define NET_CROSS_DEFAULT	16776960	// argb(0, 255, 255, 0): yellow, nothing under the crosshair
#define NET_CROSS_NEUTRAL	10526880	// argb(0, 160, 160, 160): grey, a neutral ship
bool bNetCrossNeutral = false;

void NetClient_DeleteCamerasEnvironment()
{
	DeleteClass(&NCDeckCamera);
	DeleteClass(&NCShipCamera);

	DelEventHandler("NetClient_DeckCameraUpdate", "NetClient_DeckCameraUpdate");
	DelEventHandler("NetClient_SetDieCameraEvent", "NetClient_SetDieCameraEvent");
}

void NetClient_CreateCamerasEnvironment(int iMsg)
{
	// for init
	NCDeckCamera.Perspective = 1.285;

	NCDeckCamera.Server = false;
	NCShipCamera.Server = false;
	CreateEntity(&NCDeckCamera, "NetDeckCamera");
	CreateEntity(&NCShipCamera, "NetShipCamera");

	LayerAddObject("net_execute", &NCDeckCamera, iClientShipPriorityExecute - 5);
	LayerAddObject("net_realize", &NCDeckCamera, 1000000);

	LayerAddObject("net_execute", &NCShipCamera, iClientShipPriorityExecute + 5);
	LayerAddObject("net_realize", &NCShipCamera, 1000000);

	// DeckCamera paramerets
	NCDeckCamera.Perspective = 1.285;
	NCDeckCamera.ZoomPerspective = 0.2;
	NCDeckCamera.SensivityDistance = 0.01;
	NCDeckCamera.SensivityHeightAngle = 0.0015;
	NCDeckCamera.SensivityAzimuthAngle = 0.0015;
	NCDeckCamera.StepUp = 0.5;
	NCDeckCamera.StepMin = 0.01;
	NCDeckCamera.h_max = 2.0;
	NCDeckCamera.h_min = 0.5;
	NCDeckCamera.h_step = 0.1;
	NCDeckCamera.h_def = 1.6;
	NCDeckCamera.MaxAngleX = 1.5;
	NCDeckCamera.MinAngleX = -1.5;
	NCDeckCamera.RockingX = 0.8;
	NCDeckCamera.RockingZ = 0.8;
	NCDeckCamera.CurrentTargetRelation = 0;

	NCDeckCamera.Crosshair.Texture = "crosshair\crosshair.tga";
	NCDeckCamera.Crosshair.Size = 0.05;
	NCDeckCamera.Crosshair.Technique = "Crosshair";
	NCDeckCamera.Crosshair.SubTexX = 1;
	NCDeckCamera.Crosshair.SubTexY = 1;
	NCDeckCamera.Crosshair.Colors.Default = NET_CROSS_DEFAULT;		// COOP s34: yellow (was white, it looked grey)
	NCDeckCamera.Crosshair.Colors.Enemy = argb(0, 255, 0, 0);
	NCDeckCamera.Crosshair.Colors.Friend = argb(0, 0, 255, 0);
	NCDeckCamera.Crosshair.Colors.Neutral = NET_CROSS_NEUTRAL;		// net.dll does not read it: see NetClient_OnCamera
	bNetCrossNeutral = false;

	NCDeckCamera.Telescope.Texture = "Eye_BestTub.tga";
	NCDeckCamera.Telescope.Technique = "Telescope";

	NCDeckCamera.Pos.x = 0.0;
	NCDeckCamera.Pos.y = 0.0;
	NCDeckCamera.Pos.z = 0.0;
	NCDeckCamera.Dir.x = 0.0;
	NCDeckCamera.Dir.y = 1.0;
	NCDeckCamera.Dir.z = 0.0;
	NCDeckCamera.IsCanFire = 0;

	// ShipCamera paramerets
	NCShipCamera.Perspective = 1.285;
	NCShipCamera.SensivityDistance = 30.0;
	NCShipCamera.SensivityHeightAngle = 0.02;
	NCShipCamera.SensivityHeightAngleOnShip = 0.005;
	NCShipCamera.SensivityAzimuthAngle = 0.04;
	NCShipCamera.MaxAngleX = 0.07;
	NCShipCamera.MinAngleX = -1.4;
	NCShipCamera.Distance = 69.0;
	NCShipCamera.MinDistance = 25.0;
	NCShipCamera.MaxDistance = 90.0;
	NCShipCamera.MinHeightOnSea = 1.0;
	NCShipCamera.MaxHeightOnShip = 16.0;
	NCShipCamera.InvertMouseX = 1.0;
	NCShipCamera.InvertMouseY = -1.0;

	SetEventHandler("NetClient_DeckCameraUpdate", "NetClient_DeckCameraUpdate", 0);
	PostEvent("NetClient_DeckCameraUpdate", 100);

	NetClient_CamerasSetNetID(wClientID);
	NetClient_CamerasSetActive(true);
	NetClient_SetDeckCameraOn();
}

void NetClient_CamerasSetNetID(int wNetID)
{
	NCDeckCamera.NetID = wNetID;
	NCShipCamera.NetID = wNetID;
}

void NetClient_DeckCameraUpdate()
{
	if (sti(NCDeckCamera.On) && sti(NCDeckCamera.Active))
	{
		int iSMsg = NMCreate();
		NMAddClientID(iSMsg, wClientID);
		NMAddByte(iSMsg, NC_CAMERA);
		NMAddByte(iSMsg, NSC_DECK_CAMERA_UPDATE);
		NMAddFloat(iSMsg, stf(NCDeckCamera.Dir.x));
		NMAddFloat(iSMsg, stf(NCDeckCamera.Dir.y));
		NMAddFloat(iSMsg, stf(NCDeckCamera.Dir.z));
		NetClient_SendMessage(iSMsg, false);
		NMDelete(iSMsg);
	}
	if (NetClient_CoopSeaOn()) { NCDeckCamera.IsCanFire = NetClient_CoopCanFire(); NetClient_CoopCrossRel(); }		// COOP s50v: a coop host does not answer: the crosshair

	PostEvent("NetClient_DeckCameraUpdate", 250);
}

void NetClient_OnCamera(int iSMsg)
{
	int iSubCode = NMGetByte(iSMsg);

	switch (iSubCode)
	{
		case NSC_DECK_CAMERA_UPDATE: 
			NCDeckCamera.IsCanFire = NMGetByte(iSMsg);
			// COOP s34: 3 = a neutral ship. net.dll knows 0 / 1 / 2 only: the colour "Default" turns grey for it
			int iCamRel = NMGetByte(iSMsg);
			bool bCamNeutral = (iCamRel == 3);
			if (bCamNeutral != bNetCrossNeutral)
			{
				bNetCrossNeutral = bCamNeutral;
				if (bCamNeutral) { NCDeckCamera.Crosshair.Colors.Default = NET_CROSS_NEUTRAL; }
				else { NCDeckCamera.Crosshair.Colors.Default = NET_CROSS_DEFAULT; }
			}
			if (iCamRel < 0 || iCamRel > 2) { iCamRel = 0; }
			NCDeckCamera.CurrentTargetRelation = iCamRel;
		break;
	}
}

// s54: the colour of the crosshair on the sea of the coop host (no server answers NSC_DECK_CAMERA_UPDATE there): the ship
// along the camera and its side as the host sent it (CoopSeaRel: 0 the host and his companions, 1 an enemy, 2 the others)
void NetClient_CoopCrossRel()
{
	int iRel = 0;
	if (sti(NCDeckCamera.On))
	{
		int wCr = NetClient_CoopShipAim(14.0);		// s59: where the ball of this elevation falls (s58: the view ray, it was green far too high)
		if (wCr >= 0)
		{
			ref rCr = NetClient_GetClient(wCr);
			int iSide = 2;
			if (CheckAttribute(rCr, "CoopSeaRel")) { iSide = sti(rCr.CoopSeaRel); }
			if (iSide == 0) { iRel = 1; }
			if (iSide == 1) { iRel = 2; }
			if (iSide == 2) { iRel = 3; }
		}
		else
		{
			// s56: the fort of the coop sea (its side comes with the spyglass data of the host, NetClient_CoopSpyFort)
			ref rCrF = NetClient_GetClient(NET_FORTCLIENT);
			if (CheckAttribute(rCrF, "CoopFort.Rel"))
			{
				if (NetClient_CoopFortAim())		// s62: the fall of the ball (it was the view ray of the spyglass)
				{
					int iFSide = sti(rCrF.CoopFort.Rel);
					if (iFSide == 0) { iRel = 1; }
					if (iFSide == 1) { iRel = 2; }
					if (iFSide == 2) { iRel = 3; }
				}
			}
		}
	}
	bool bCrN = (iRel == 3);
	if (bCrN != bNetCrossNeutral)
	{
		bNetCrossNeutral = bCrN;
		if (bCrN) { NCDeckCamera.Crosshair.Colors.Default = NET_CROSS_NEUTRAL; }
		else { NCDeckCamera.Crosshair.Colors.Default = NET_CROSS_DEFAULT; }
	}
	if (iRel == 3) { iRel = 0; }
	NCDeckCamera.CurrentTargetRelation = iRel;
}

void NetClient_CamerasSetActive(bool bActive)
{
	NCDeckCamera.Active = bActive;
	NCShipCamera.Active = bActive;
}

void NetClient_SetDieCameraEvent()
{
	DelEventHandler("NetClient_SetDieCameraEvent", "NetClient_SetDieCameraEvent");

	int wKillerID = GetEventData();
	// COOP s27: the ship of the killer may be deleted by now (sunk long ago): the camera of net.dll asserts on a missing ship
	if (wKillerID < 0 || wKillerID >= NET_MAXCLIENTS) { return; }
	if (!COOP_CliSlotLive(wKillerID)) { return; }
	if (!IsEntity(&NCClients[wKillerID])) { return; }
	NCShipCamera.NetID = wKillerID;
}

void NetClient_SetDieCamera(int wKillerID)
{
	SetEventHandler("NetClient_SetDieCameraEvent", "NetClient_SetDieCameraEvent", 0);
	PostEvent("NetClient_SetDieCameraEvent", 10000, "l", wKillerID);
	
	NetClient_SetShipCameraOn();
}

void NetClient_SetDeckCameraOn()
{
	NCShipCamera.On = false;
	NCDeckCamera.On = true;
	NetClient_SailorsDeck(true);
}

void NetClient_SetShipCameraOn()
{
	NCDeckCamera.On = false;
	NCShipCamera.On = true;
	NetClient_SailorsDeck(false);
}

void NetClient_CameraSwitch()
{
	ref rClient = NetClient_GetClient(wClientID);

	if (NetClient_IsClientDead(rClient))
	{
		DelEventHandler("NetClient_SetDieCameraEvent", "NetClient_SetDieCameraEvent");
		NetClient_SetShipCameraOn();
		// find next ClientID
		return;
	}

	if (sti(NCDeckCamera.On))
		{ 
			Telescope_Off();
			NetClient_SetShipCameraOn(); 
		}
	else
		{ NetClient_SetDeckCameraOn(); }
}

// s58: the reach of the cannons of our main ship of the coop sea (the host sends it: NSC_COOP_SEAHUD), 1500 m unknown
float NetClient_CoopFireMax()
{
	int wM = NetBI_MainID();
	if (wM < 0 || wM >= NET_MAXCLIENTS) { return 1500.0; }
	ref rM = NetClient_GetClient(wM);
	float fM = 0.0;
	float fB;
	if (CheckAttribute(rM, "Ship.Cannons.Borts.cannonl.MaxFireDistance")) { fB = stf(rM.Ship.Cannons.Borts.cannonl.MaxFireDistance); if (fB > fM) { fM = fB; } }
	if (CheckAttribute(rM, "Ship.Cannons.Borts.cannonr.MaxFireDistance")) { fB = stf(rM.Ship.Cannons.Borts.cannonr.MaxFireDistance); if (fB > fM) { fM = fB; } }
	if (CheckAttribute(rM, "Ship.Cannons.Borts.cannonf.MaxFireDistance")) { fB = stf(rM.Ship.Cannons.Borts.cannonf.MaxFireDistance); if (fB > fM) { fM = fB; } }
	if (CheckAttribute(rM, "Ship.Cannons.Borts.cannonb.MaxFireDistance")) { fB = stf(rM.Ship.Cannons.Borts.cannonb.MaxFireDistance); if (fB > fM) { fM = fB; } }
	if (fM < 50.0) { return 1500.0; }
	return fM * 1.1;
}
