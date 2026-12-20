// mod "freeblade": the hero may draw everywhere (the NPC keep the rules of the location)
bool LAi_tmpl_fight_IsFight(aref chr)
{
	if (sti(chr.index) == GetMainCharacterIndex()) return true;
	return LAi_LocationCanFight();
}
