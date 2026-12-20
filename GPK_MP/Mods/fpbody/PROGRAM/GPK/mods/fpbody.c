// mod "fpbody": the control "LocationCamera" tells Location.dll (p81) to draw the hero in the first person view
void FPB_OnLocation()
{
	string sK = "VK_TAB";
	if (CheckAttribute(&objControlsState, "keygroups.PrimaryLand.ChrCamCameraSwitch"))
	{
		sK = objControlsState.keygroups.PrimaryLand.ChrCamCameraSwitch;
		if (sK == "") { sK = "VK_TAB"; }
	}
	int iK = CI_GetKeyCode(sK);
	if (iK < 0) { iK = CI_GetKeyCode("VK_TAB"); }
	DeleteAttribute(&objControlsState, "map.controls.LocationCamera");	// an old save brings the codes of its own run
	CI_CreateAndSetControls("PrimaryLand", "LocationCamera", iK, 0, false);
}
