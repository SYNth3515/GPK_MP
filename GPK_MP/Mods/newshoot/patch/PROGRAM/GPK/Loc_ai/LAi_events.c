// mod "newshoot": the target of the hero on the line of the crosshair
void LAi_CharacterFire()
{
	aref attack = GetEventData();
	aref enemy = GetEventData();
	float kDist = GetEventData();	//0..1
	int isFindedEnemy = GetEventData();
	// mod "newshoot": the target on the line of the crosshair
	int iNSTarget = NS_FireTarget(attack);
	if (iNSTarget == -1) { isFindedEnemy = 0; }
	if (iNSTarget >= 0)
	{
		makearef(enemy, Characters[iNSTarget]);
		kDist = fNSKDist;
		isFindedEnemy = 1;
	}
	//Заряд персонажа
	if(!CheckAttribute(attack, "chr_ai.charge")) attack.chr_ai.charge = "0";
	float charge = stf(attack.chr_ai.charge) - 1.0;
	// boal gun bullet убираем пулю после выстрела -->
	TakeItemFromCharacter(attack, "bullet");
	// boal gun bullet убираем пулю после выстрела <--
	RemoveItems(attack, "GunPowder", 1); // Warship. Забираем порох
	if(charge <= 0.0)
	{
		charge = 0.0;
		attack.chr_ai.chargeprc = "1";
	}
	// boal fix любой выстрел врубает дозарядку! -->
	attack.chr_ai.chargeprc = "1";
	// boal <--
	attack.chr_ai.charge = charge;
	NetLand_ShotLate(attack);	// COOP: land duel (net\Land.c): the shot is announced by the fire key, this sends only if it was not
	//Если промахнулись, то ничего не делаем
	if(isFindedEnemy == 0)
	{
		//здесь можно поднимать тревогу в случае близкого выстрела
		return;
	}
	//Реакция груп на атаку
	LAi_group_Attack(attack, enemy);
	//Начисление повреждений
	LAi_ApplyCharacterFireDamage(attack, enemy, kDist);
	//Исполнение типа
	string func = attack.chr_ai.type;
	if(func == "") return;
	func = "LAi_type_" + func + "_Fire";
	call func(attack, enemy, kDist, isFindedEnemy != 0);
	//Обновим цель сразу
	LAi_group_UpdateTargets(enemy);
	func = enemy.chr_ai.type;
	if(func == "") return;
	func = "LAi_type_" + func + "_Attacked";
	call func(enemy, attack);
	func = "LAi_type_" + enemy.chr_ai.type + "_CharacterUpdate";
	call func(enemy, 0.0001);
}
