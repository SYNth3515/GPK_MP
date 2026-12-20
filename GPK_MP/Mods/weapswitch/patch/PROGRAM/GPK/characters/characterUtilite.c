// mod "weapswitch": the musket for every hero (a model without a "_mush" twin: the animation file of the musketeer of its
// skeleton and the musket in the right hand), in taverns too; not where the location changes the animation (under water)
bool SetMainCharacterToMushketer(string sMushket, bool _ToMushketer)
{
	int iItem;
	string sLastGun = "";

	if(_ToMushketer && sMushket != "")
	{
		iItem = GetItemIndex(sMushket);
		if(iItem == -1) return false;
		if(CheckAttribute(PChar, "IsMushketer")) return false;
		if(!CanEquipMushketOnLocation(PChar.Location)) return false;

		sLastGun = GetCharacterEquipByGroup(PChar, GUN_ITEM_TYPE);
		WSw_SaveCharge();
		PChar.DefaultAnimation = PChar.model.Animation;
		PChar.IsMushketer = true;
		PChar.IsMushketer.MushketID = sMushket;
		PChar.IsMushketer.LastGunID = sLastGun;
		if(IsPCharHaveMushketerModel())
		{
			PChar.model = PChar.model + "_mush";
			PChar.IsMushketer.OldAnimFile = "";
			if(CheckAttribute(PChar, "model.animfile")) PChar.IsMushketer.OldAnimFile = PChar.model.animfile;
			PChar.model.animfile = "mushketer_mp";	// the dodges (parry_1..4)
			PChar.IsMushketer.TwinFile = true;
		}
		else
		{
			PChar.IsMushketer.NoTwin = true;
			PChar.IsMushketer.OldAnimFile = "";
			if(CheckAttribute(PChar, "model.animfile")) PChar.IsMushketer.OldAnimFile = PChar.model.animfile;
			string sMF = WSw_MushFile(PChar.DefaultAnimation);
			if(sMF == "") PChar.model.animfile = "mushketer_mp";	// the dodges (parry_1..4)
			else PChar.model.animfile = sMF;
		}
		PChar.model.animation = "mushketer";
		Characters_RefreshModel(PChar);
		EquipCharacterByItem(PChar, sMushket);
		WSw_LoadCharge(sMushket);
		PChar.Equip.TempGunID = sLastGun;
	}
	else
	{
		if(!CheckAttribute(PChar, "IsMushketer"))
		{
			WSw_Back();
			return true;
		}
		if(CheckAttribute(PChar, "IsMushketer.NoTwin") || CheckAttribute(PChar, "IsMushketer.TwinFile"))
		{
			DeleteAttribute(PChar, "model.animfile");
			if(CheckAttribute(PChar, "IsMushketer.OldAnimFile"))
			{
				if(PChar.IsMushketer.OldAnimFile != "") PChar.model.animfile = PChar.IsMushketer.OldAnimFile;
			}
		}
		if(CheckAttribute(PChar, "IsMushketer.NoTwin"))
		{
			if(CheckAttribute(PChar, "IsMushketer.OldAnimFile"))
			{
				if(PChar.IsMushketer.OldAnimFile != "") PChar.model.animfile = PChar.IsMushketer.OldAnimFile;
			}
		}
		else
		{
			PChar.model = FindStringBeforeChar(PChar.model, "_mush");
		}
		PChar.model.Animation = PChar.DefaultAnimation;
		Characters_RefreshModel(PChar);
		WSw_SaveCharge();
		RemoveCharacterEquip(PChar, GUN_ITEM_TYPE);
		if(PChar.IsMushketer.LastGunID != "" && GetCharacterItem(PChar, PChar.IsMushketer.LastGunID) > 0)
		{
			EquipCharacterByItem(PChar, PChar.IsMushketer.LastGunID);
			WSw_LoadCharge(PChar.IsMushketer.LastGunID);
		}
		DeleteAttribute(PChar, "IsMushketer");
		DeleteAttribute(PChar, "Equip.TempGunID");
	}

	WSw_Back();
	WSw_HandStart();
	return true;
}

// s80m: the items window while the musket is held: a pistol (not a musket) can be picked as the pistol on the belt
// 0 = not this case, 1 = can be picked, 2 = it is the pistol on the belt now
int WSw_ItemsGunState(ref chr, ref itm)
{
	if (sti(chr.index) != GetMainCharacterIndex()) { return 0; }
	if (!CheckAttribute(chr, "IsMushketer")) { return 0; }
	if (!CheckAttribute(itm, "groupID")) { return 0; }
	if (itm.groupID != GUN_ITEM_TYPE) { return 0; }
	if (WSw_IsMushItem(itm.id)) { return 0; }
	if (CheckAttribute(chr, "IsMushketer.LastGunID"))
	{
		if (chr.IsMushketer.LastGunID == itm.id) { return 2; }
	}
	return 1;
}

// s80m: the saber of the hero can be taken off: the fists (the item "unarmed" of the game) instead
bool WSw_ItemsBladeCanOff(ref chr, ref itm)
{
	if (sti(chr.index) != GetMainCharacterIndex()) { return false; }
	if (CheckAttribute(chr, "IsMushketer")) { return false; }
	if (!CheckAttribute(itm, "groupID")) { return false; }
	if (itm.groupID != BLADE_ITEM_TYPE) { return false; }
	if (itm.id == "unarmed") { return false; }
	return true;
}

bool WSw_ItemsBladeOff(ref chr, ref itm)
{
	if (!WSw_ItemsBladeCanOff(chr, itm)) { return false; }
	if (!IsEquipCharacterByItem(chr, itm.id)) { return false; }
	if (GetCharacterItem(chr, "unarmed") < 1) { GiveItem2Character(chr, "unarmed"); }
	EquipCharacterByItem(chr, "unarmed");
	sWSwBackSig = "";
	Trace("WSW: the saber off, the fists");
	return true;
}

void WSw_ItemsBladeOn(ref chr, ref itm)
{
	if (sti(chr.index) != GetMainCharacterIndex()) { return; }
	if (!CheckAttribute(itm, "groupID")) { return; }
	if (itm.groupID != BLADE_ITEM_TYPE) { return; }
	if (itm.id == "unarmed") { return; }
	if (GetCharacterItem(chr, "unarmed") > 0) { TakeItemFromCharacter(chr, "unarmed"); }
	Trace("WSW: the saber on <" + itm.id + ">");
}

bool WSw_ItemsGunPress(ref chr, ref itm)
{
	int iSt = WSw_ItemsGunState(chr, itm);
	if (iSt == 0) { return false; }
	if (iSt == 2) { chr.IsMushketer.LastGunID = ""; }
	else { chr.IsMushketer.LastGunID = itm.id; }
	chr.Equip.TempGunID = chr.IsMushketer.LastGunID;
	sWSwBackSig = "";		// the belt is tied again by the next tick
	Trace("WSW: pistol on the belt <" + chr.IsMushketer.LastGunID + ">");
	return true;
}

bool CanEquipMushketOnLocation(string LocationID)
{
	int iLocation = FindLocation(LocationID);
	if(iLocation == -1) return false;
	if(CheckAttribute(&Locations[iLocation], "changeAnimation")) return false;
	if(IsPCharHaveMushketerModel()) return true;
	string sA = PChar.model.animation;
	if(CheckAttribute(PChar, "IsMushketer") && CheckAttribute(PChar, "DefaultAnimation")) sA = PChar.DefaultAnimation;
	if(WSw_MushFile(sA) == "-") return false;
	return true;
}
