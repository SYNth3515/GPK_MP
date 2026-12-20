// mod "freeblade": the residence lock of the fight mode (locations_loader.c) lifted after the load
void FBl_OnLocation()
{
	if (!IsEntity(loadedLocation)) return;
	if (!CheckAttribute(loadedLocation, "type")) return;
	if (loadedLocation.type != "residence") return;
	if (bNetLandActive || bNetClientConnected) return;
	LAi_LockFightMode(pchar, false);
}
