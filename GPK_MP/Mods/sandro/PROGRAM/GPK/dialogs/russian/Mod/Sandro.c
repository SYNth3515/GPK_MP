// Mod "sandro": Sandro Thorn, the trainer of Bermuda (the constants and prices: GPK\mods\sandro.c)
void ProcessDialogEvent()
{
	ref NPChar, rOff;
	aref Link, NextDiag;
	string sNode, sArg, sAttr, sSkill, sType, sTypeName;
	int i, n, iIdx, iVal, iPrice, iCrew, iMoney;
	float fExp;
	bool bOk;

	DeleteAttribute(&Dialog,"Links");

	makeref(NPChar,CharacterRef);
	makearef(Link, Dialog.Links);
	makearef(NextDiag, NPChar.Dialog);

	// the nodes with an argument: CrewT_<type>, OffP_<character index>, SkP_<skill number>
	sNode = Dialog.CurrentNode;
	sArg = "";
	string sRep = "";		// s83: the node name of "one more lesson" (a link to the node shown now ended the dialog)
	if (findsubstr(sNode, "CrewT_", 0) == 0)
	{
		sArg = strcut(sNode, 6, strlen(sNode) - 1);
		sNode = "CrewT";
		sRep = "CrewR_";
	}
	if (findsubstr(sNode, "CrewR_", 0) == 0)
	{
		sArg = strcut(sNode, 6, strlen(sNode) - 1);
		sNode = "CrewT";
		sRep = "CrewT_";
	}
	if (findsubstr(sNode, "OffP_", 0) == 0)
	{
		sArg = strcut(sNode, 5, strlen(sNode) - 1);
		sNode = "OffP";
	}
	if (findsubstr(sNode, "SkP_", 0) == 0)
	{
		sArg = strcut(sNode, 4, strlen(sNode) - 1);
		sNode = "SkP";
		sRep = "SkR_";
	}
	if (findsubstr(sNode, "SkR_", 0) == 0)
	{
		sArg = strcut(sNode, 4, strlen(sNode) - 1);
		sNode = "SkP";
		sRep = "SkP_";
	}
	iMoney = sti(pchar.money);

	switch(sNode)
	{
		case "Exit":
			NextDiag.CurrentNode = NextDiag.TempNode;
			DialogExit();
		break;

		case "First time":
			if (CheckAttribute(NPChar, "ModSandro.Met"))
			{
				NextDiag.TempNode = "Main";
				n = rand(2);
				if (n == 0) dialog.text = "А, капитан " + pchar.name + "! Рад тебя видеть. С чем пожаловал" + GetSexPhrase("", "а") + "?";
				if (n == 1) dialog.text = "Здравствуй, капитан! Всегда рад старому ученику. Чем займёмся?";
				if (n == 2) dialog.text = "Капитан " + pchar.name + "! Заходи, заходи. Опять мои уроки понадобились?";
				link.l1 = "Хочу, чтобы ты погонял мою команду.";
				link.l1.go = "Crew";
				link.l2 = "Нужно подучить одного из моих офицеров.";
				link.l2.go = "OffList";
				link.l3 = "Как дела, Сандро?";
				link.l3.go = "Talk";
				link.l4 = "Ничего, просто проходил" + GetSexPhrase("", "а") + " мимо.";
				link.l4.go = "Exit";
			}
			else
			{
			NextDiag.TempNode = "First time";
			dialog.text = "Разрази меня гром! Капитан " + pchar.name + "?! Не верю своим глазам! Последний раз я видел тебя на нижней палубе, когда учил держать саблю... Ну, рассказывай, как твои дела?";
			link.l1 = "Сандро! Рад" + GetSexPhrase("", "а") + " тебя видеть, старый морской волк. Дела идут неплохо: корабль на плаву, команда сыта.";
			link.l1.go = "Meet_good";
			link.l2 = "Бывало и лучше, Сандро. Море ошибок не прощает.";
			link.l2.go = "Meet_bad";
			}
		break;

		case "Meet_good":
			dialog.text = "Вот это я понимаю! Я всегда говорил, что из тебя выйдет толк. Не зря я с тобой тогда возился.";
			link.l1 = "А ты-то как здесь оказался?";
			link.l1.go = "Meet_2";
		break;

		case "Meet_bad":
			dialog.text = "Выше нос, капитан! Шторма проходят, а хороший капитан остаётся. Глядишь, и я чем помогу.";
			link.l1 = "А ты-то как здесь оказался?";
			link.l1.go = "Meet_2";
		break;

		case "Meet_2":
			dialog.text = "Осел я на Бермудах. Глава поселения дозволил мне гонять салаг - за деньги, само собой. Матросов научу ставить паруса, канониров - класть ядра в борт, абордажников - рубиться на чужой палубе. А офицерам вобью в голову любую науку, какую скажешь. Только учти: чем больше человек знает, тем дороже ему каждый новый урок.";
			link.l1 = "Отличная новость. Обязательно воспользуюсь.";
			link.l1.go = "Main";
			NPChar.ModSandro.Met = true;
			NextDiag.TempNode = "Main";
		break;

		case "Main":
			NextDiag.TempNode = "Main";
			dialog.text = "Капитан " + pchar.name + "! Чем займёмся сегодня?";
			link.l1 = "Хочу, чтобы ты погонял мою команду.";
			link.l1.go = "Crew";
			link.l2 = "Нужно подучить одного из моих офицеров.";
			link.l2.go = "OffList";
			link.l3 = "Как дела, Сандро?";
			link.l3.go = "Talk";
			link.l4 = "Ничего, просто проходил" + GetSexPhrase("", "а") + " мимо.";
			link.l4.go = "Exit";
		break;

		case "Talk":
			n = rand(2);
			if (n == 0) dialog.text = "Не жалуюсь! Салаги нынче пошли бестолковые, зато платят исправно. А ты как, капитан? Слышал, о тебе уже по тавернам болтают.";
			if (n == 1) dialog.text = "Потихоньку. Спина по утрам ноет, но рука ещё твёрдая - любого новичка за пять минут на палубу уложу. А у тебя как, всё ли ладно в море?";
			if (n == 2) dialog.text = "Лучше, чем на той посудине, где мы с тобой познакомились, это уж точно! Ну а ты, капитан? Не обижают тебя испанцы с англичанами?";
			link.l1 = "Всё путём, Сандро. Держусь на плаву.";
			link.l1.go = "Talk_2";
			link.l2 = "Всякое бывает. Но я не жалуюсь.";
			link.l2.go = "Talk_2";
		break;

		case "Talk_2":
			dialog.text = "Вот и славно. Захочешь подтянуть своих людей - ты знаешь, где меня найти.";
			link.l1 = "Тогда к делу.";
			link.l1.go = "Main";
			link.l2 = "Бывай, Сандро.";
			link.l2.go = "Exit";
		break;

		// ---- the crew of the hero's ship ----
		case "Crew":
			bOk = true;
			if (sti(pchar.Ship.Type) == SHIP_NOTUSED) bOk = false;
			iCrew = 0;
			if (bOk) iCrew = GetCrewQuantity(pchar);
			if (iCrew < 1)
			{
				dialog.text = "Учить-то кого, капитан? Обзаведись сперва кораблём и командой, тогда и приводи своих ребят.";
				link.l1 = "Ладно, вернусь с командой.";
				link.l1.go = "Main";
			}
			else
			{
			dialog.text = "На твоём корабле " + iCrew + " чел. Опыт сейчас: матросы " + makeint(GetCrewExp(pchar, "Sailors")) + ", канониры " + makeint(GetCrewExp(pchar, "Cannoners")) + ", абордажники " + makeint(GetCrewExp(pchar, "Soldiers")) + " (из 100). За один урок прибавлю " + makeint(SANDRO_CREW_STEP) + ". Кого будем гонять?";
			for (i = 1; i <= 3; i++)
			{
				if (i == 1) { sType = "Sailors"; sTypeName = "Матросов"; }
				if (i == 2) { sType = "Cannoners"; sTypeName = "Канониров"; }
				if (i == 3) { sType = "Soldiers"; sTypeName = "Абордажников"; }
				fExp = GetCrewExp(pchar, sType);
				sAttr = "l" + i;
				if (fExp >= 100.0)
				{
					Link.(sAttr) = sTypeName + " (" + makeint(fExp) + ") - учить больше нечему";
				}
				else
				{
					Link.(sAttr) = sTypeName + " (" + makeint(fExp) + ") - " + FindRussianMoneyString(Sandro_CrewPrice(iCrew, fExp));
				}
				Link.(sAttr).go = "CrewT_" + sType;
			}
			link.l4 = "Пожалуй, в другой раз.";
			link.l4.go = "Main";
			}
		break;

		case "CrewT":
			sType = sArg;
			iCrew = 0;
			if (sti(pchar.Ship.Type) != SHIP_NOTUSED) iCrew = GetCrewQuantity(pchar);
			sTypeName = "матросы";
			if (sType == "Cannoners") sTypeName = "канониры";
			if (sType == "Soldiers") sTypeName = "абордажники";
			fExp = GetCrewExp(pchar, sType);
			iPrice = 0;
			if (iCrew > 0) iPrice = Sandro_CrewPrice(iCrew, fExp);
			n = 0;
			if (iCrew < 1) n = 1;
			if (n == 0 && fExp >= 100.0) n = 2;
			if (n == 0 && iMoney < iPrice) n = 3;
			if (n == 1)
			{
				dialog.text = "А команда-то где, капитан?";
				link.l1 = "И то верно.";
				link.l1.go = "Main";
			}
			if (n == 2)
			{
				dialog.text = "Твои " + sTypeName + " и так лучшие на Карибах. Мне их учить нечему.";
				link.l1 = "Тогда займёмся другими.";
				link.l1.go = "Crew";
				link.l2 = "Хорошо. Бывай.";
				link.l2.go = "Exit";
			}
			if (n == 3)
			{
				dialog.text = "Урок для такой оравы стоит " + FindRussianMoneyString(iPrice) + ", капитан. Бесплатно не учу даже старых знакомых.";
				link.l1 = "Понял" + GetSexPhrase("", "а") + ", загляну, когда будут деньги.";
				link.l1.go = "Main";
			}
			if (n == 0)
			{
			AddMoneyToCharacter(pchar, -iPrice);
			fExp = ChangeCrewExp(pchar, sType, SANDRO_CREW_STEP);
			dialog.text = "Погонял их до седьмого пота! Теперь твои " + sTypeName + " знают своё дело лучше: опыт " + makeint(fExp) + " из 100.";
			if (fExp < 100.0)
			{
				link.l1 = "Ещё урок (" + FindRussianMoneyString(Sandro_CrewPrice(iCrew, fExp)) + ")";
				link.l1.go = sRep + sType;
			}
			link.l2 = "Займёмся другими.";
			link.l2.go = "Crew";
			link.l3 = "Хватит на сегодня.";
			link.l3.go = "Exit";
			}
		break;

		// ---- the officers (passengers that are not prisoners) ----
		case "OffList":
			dialog.text = "Кого из твоих людей будем учить?";
			n = 0;
			for (i = 0; i < GetPassengersQuantity(pchar); i++)
			{
				iIdx = GetPassenger(pchar, i);
				if (iIdx < 0) continue;
				rOff = GetCharacter(iIdx);
				if (CheckAttribute(rOff, "prisoned"))
				{
					if (sti(rOff.prisoned) == true) continue;
				}
				n++;
				sAttr = "l" + n;
				Link.(sAttr) = GetFullName(rOff) + " (ур. " + sti(rOff.rank) + ")";
				Link.(sAttr).go = "OffP_" + iIdx;
			}
			if (n == 0)
			{
				dialog.text = "Да у тебя и офицеров-то нет, капитан. Найми кого-нибудь в таверне - потом приводи.";
			}
			n++;
			sAttr = "l" + n;
			Link.(sAttr) = "Пожалуй, в другой раз.";
			Link.(sAttr).go = "Main";
		break;

		case "OffP":
			NPChar.ModSandro.Off = sArg;
			rOff = GetCharacter(sti(sArg));
			dialog.text = "Чему учить " + GetFullName(rOff) + "? Каждый урок - одно очко навыка, и каждый следующий дороже предыдущего.";
			for (i = 1; i <= 14; i++)
			{
				sSkill = GetSkillNameByIdx(i);
				iVal = GetSkillValue(rOff, "Skill", sSkill);
				sAttr = "l" + i;
				if (iVal >= SKILL_MAX)
				{
					Link.(sAttr) = XI_ConvertString(sSkill) + " (" + iVal + ") - учить больше нечему";
				}
				else
				{
					Link.(sAttr) = XI_ConvertString(sSkill) + " (" + iVal + ") - " + FindRussianMoneyString(Sandro_SkillPrice(iVal));
				}
				Link.(sAttr).go = "SkP_" + i;
			}
			link.l15 = "Другого офицера.";
			link.l15.go = "OffList";
			link.l16 = "Пожалуй, в другой раз.";
			link.l16.go = "Main";
		break;

		case "SkP":
			iIdx = sti(NPChar.ModSandro.Off);
			rOff = GetCharacter(iIdx);
			sSkill = GetSkillNameByIdx(sti(sArg));
			iVal = GetSkillValue(rOff, "Skill", sSkill);
			iPrice = Sandro_SkillPrice(iVal);
			n = 0;
			if (iVal >= SKILL_MAX) n = 1;
			if (n == 0 && iMoney < iPrice) n = 2;
			if (n == 1)
			{
				dialog.text = XI_ConvertString(sSkill) + "? Тут " + GetFullName(rOff) + " и меня самого научит.";
				link.l1 = "Тогда другой навык.";
				link.l1.go = "OffP_" + iIdx;
				link.l2 = "Хватит на сегодня.";
				link.l2.go = "Exit";
			}
			if (n == 2)
			{
				dialog.text = "Этот урок стоит " + FindRussianMoneyString(iPrice) + ", капитан. Чем больше знаешь, тем дороже наука.";
				link.l1 = "Тогда другой навык.";
				link.l1.go = "OffP_" + iIdx;
				link.l2 = "Загляну, когда будут деньги.";
				link.l2.go = "Main";
			}
			if (n == 0)
			{
			AddMoneyToCharacter(pchar, -iPrice);
			iVal = AddCharacterSkill(rOff, sSkill, SANDRO_SKILL_STEP);
			dialog.text = "Готово! " + GetFullName(rOff) + " теперь знает больше: " + XI_ConvertString(sSkill) + " - " + iVal + ".";
			if (iVal < SKILL_MAX)
			{
				link.l1 = "Ещё урок (" + FindRussianMoneyString(Sandro_SkillPrice(iVal)) + ")";
				link.l1.go = sRep + sArg;
			}
			link.l2 = "Другой навык.";
			link.l2.go = "OffP_" + iIdx;
			link.l3 = "Другого офицера.";
			link.l3.go = "OffList";
			link.l4 = "Хватит на сегодня.";
			link.l4.go = "Exit";
			}
		break;
	}
}
