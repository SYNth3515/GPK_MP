// mod "newshoot": the hero fires only while aiming
bool LAi_tmpl_player_IsFire(aref chr)
{	
	if (NS_BlockFire(chr)) { return false; }	// mod "newshoot": only while aiming
	return LAi_CharacterCanFrie(chr);
}
