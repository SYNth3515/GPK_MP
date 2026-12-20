// COOP s75: a sailor of our crew on our deck (GPK\ShipWalk.c): the ship, his skills, dice / cards, stand / follow, the hire
void ProcessDialogEvent()
{
	ref NPChar, d;
	aref Link, Diag;
	string sMor, sFood, sMed, sRum;
	int iMor, iFood, iMed, iRum, iRate;

	DeleteAttribute(&Dialog, "Links");

	makeref(NPChar, CharacterRef);
	makearef(Link, Dialog.Links);
	makeref(d, Dialog);
	makearef(Diag, NPChar.Dialog);

	switch(Dialog.CurrentNode)
	{
		case "First time":
			Diag.TempNode = "First time";
			iMor = GetCharacterCrewMorale(pchar);
			if (iMor < 20) { dialog.text = RandPhraseSimple("Чего надо, капитан?.. Работаем, работаем.", "А, это вы... Ребята уже косо смотрят на корму, капитан."); }
			else
			{
				if (iMor < 45) { dialog.text = RandPhraseSimple("Слушаю, капитан.", "Да, капитан? Вахта идёт своим чередом."); }
				else
				{
					if (iMor < 75) { dialog.text = RandPhraseSimple("Слушаю, капитан! Чем могу служить?", "Капитан на палубе! Что прикажете?"); }
					else { dialog.text = RandPhraseSimple("Капитан! С вами хоть к чёрту на рога! Что прикажете?", "Рад вас видеть, капитан! Команда за вас горой."); }
				}
			}
			dialog.text = dialog.text + " (" + ShipWalk_SpecName(NPChar) + " " + GetFullName(NPChar) + ")";
			link.l1 = "Как обстановка на корабле?";
			link.l1.go = "Situation";
			link.l2 = "Что ты умеешь?";
			link.l2.go = "ShowParam_exit";
			link.l3 = "Сыграем в кости?";
			link.l3.go = "Dice_Game";
			link.l4 = "Перекинемся в карты?";
			link.l4.go = "Card_Game";
			if (iDlgCoopW >= 0) { DeleteAttribute(link, "l2"); }		// COOP s77: the skills window would open on the host; s78: the games run on the machine of the player		// COOP s77: a coop player talks for the host: these windows would open on the host
			link.l5 = "Слушай мой приказ!";
			link.l5.go = "stay_follow";
			if (FindFreeRandomOfficer() > 0)
			{
				link.l6 = "Не хочешь пойти ко мне офицером?";
				link.l6.go = "hire";
			}
			link.l9 = "Ничего. Вольно, " + ShipWalk_SpecName(NPChar) + ".";
			link.l9.go = "exit";
		break;

		// s86: the sailor saw the captain with a weapon in hand (LAi_citizen.c sets this node)
		case "CitizenNotBlade":
			dialog.text = RandPhraseSimple("Капитан, поосторожнее с оружием, тут все свои.", "Э, капитан, не в меня ли целитесь? Я ж из вашей команды!");
			link.l1 = "Не бойся, это я так, пристреливаюсь.";
			link.l1.go = "exit";
		break;

		case "exit":
			Diag.CurrentNode = Diag.TempNode;
			DialogExit();
		break;

		// ---------------------------------------------------------------- the ship
		case "Situation":
			iMor = GetCharacterCrewMorale(pchar);
			iFood = CalculateShipFood(pchar);
			iMed = GetCargoGoods(pchar, GOOD_MEDICAMENT);
			iRum = GetCargoGoods(pchar, GOOD_RUM);
			sMor = "";
			if (iMor < 20) { sMor = "Плохо дело, капитан. Ребята шепчутся по углам, того и гляди до бунта дойдёт. "; }
			else
			{
				if (iMor < 40) { sMor = "Команда недовольна, капитан. Ворчат, работают спустя рукава. "; }
				else
				{
					if (iMor < 60) { sMor = "Да как обычно, капитан. Служим, не жалуемся. "; }
					else
					{
						if (iMor < 80) { sMor = "Команда довольна, капитан. За вами ребята пойдут куда угодно. "; }
						else { sMor = "Лучше не бывает, капитан! Команда вас на руках носить готова. "; }
					}
				}
			}
			sFood = "";
			if (iFood < 1) { sFood = "Жрать нечего, в трюме ни крошки - ещё день-другой, и люди начнут падать. "; }
			else
			{
				if (iFood < 5) { sFood = "Провизии осталось дня на " + iFood + ", кок уже урезает пайки. "; }
				else
				{
					if (iFood < 15) { sFood = "Провизии хватит дней на " + iFood + ", но запас бы пополнить. "; }
					else { sFood = "Провизии вдоволь, на " + iFood + " дней хватит. "; }
				}
			}
			sMed = "";
			if (iMed < 1) { sMed = "Лекарств нет совсем: заболеет кто - сам себе лекарь. "; }
			else
			{
				if (iMed < 16) { sMed = "Лекарства на исходе, лекарь ругается. "; }
				else { sMed = "Лекарства есть, лекарь спокоен. "; }
			}
			sRum = "";
			if (iRum < 1) { sRum = "А рома-то нет, капитан... Тоскливо без чарки после вахты."; }
			else
			{
				iRate = CalculateShipRum(pchar);
				if (iRate < 3) { sRum = "Рома осталось на донышке - на пару дней от силы."; }
				else { sRum = "Ром есть - и за это вам спасибо, капитан!"; }
			}
			dialog.text = sMor + sFood + sMed + sRum;
			link.l1 = "Ясно. Свободен.";
			link.l1.go = "exit";
			link.l2 = "Ещё вопрос.";
			link.l2.go = "First time";
		break;

		// ---------------------------------------------------------------- the skills
		case "ShowParam_exit":
			Diag.CurrentNode = Diag.TempNode;
			DialogExit();
			PChar.SystemInfo.OnlyShowCharacter = true;
			LaunchCharacter(NPChar);
		break;

		// ---------------------------------------------------------------- stand / follow (on the deck only)
		case "stay_follow":
			dialog.text = "Слушаю, капитан!";
			link.l1 = "Стой здесь!";
			link.l1.go = "SW_Stay";
			link.l2 = "Следуй за мной!";
			link.l2.go = "SW_Follow";
			link.l3 = "Вольно, занимайся своими делами.";
			link.l3.go = "SW_Free";
		break;

		case "SW_Stay":
			Diag.CurrentNode = Diag.TempNode;
			DialogExit();
			LAi_SetStayType(NPChar);
		break;

		case "SW_Follow":
			Diag.CurrentNode = Diag.TempNode;
			DialogExit();
			LAi_SetFollowerType(NPChar);
		break;

		case "SW_Free":
			Diag.CurrentNode = Diag.TempNode;
			DialogExit();
			LAi_SetCitizenType(NPChar);
		break;

		// ---------------------------------------------------------------- the hire
		case "hire":
			dialog.text = "Офицером? Я?! Да я, капитан... за " + NPChar.quest.OfficerPrice + " пиастров подъёмных - хоть сейчас! Буду " + XI_ConvertString(NPChar.quest.officertype) + ", не пожалеете.";
			link.l1 = "Договорились.";
			link.l1.go = "hire_2";
			link.l2 = "Многовато просишь.";
			link.l2.go = "trade";
			link.l3 = "Покажи сначала, что умеешь.";
			link.l3.go = "ShowParam_exit";
			link.l4 = "Пожалуй, нет. Служи, где служишь.";
			link.l4.go = "exit";
		break;

		case "trade":
			if (GetSummonSkillFromNameToOld(pchar, SKILL_COMMERCE) >= Rand(12) && (sti(NPChar.quest.OfficerPrice) - GetCharacterSkillToOld(pchar, "commerce")*100) >= sti(NPChar.quest.OfficerLowPrice))
			{
				NPChar.quest.OfficerPrice = makeint(sti(NPChar.quest.OfficerPrice) - GetCharacterSkillToOld(pchar, "commerce")*100);
				dialog.text = "Ну... ладно, капитан, пусть будет " + NPChar.quest.OfficerPrice + ".";
				link.l1 = "Вот так-то лучше.";
				link.l1.go = "hire_2";
				link.l2 = "Всё равно дорого.";
				link.l2.go = "exit";
			}
			else
			{
				dialog.text = "Меньше никак, капитан. Офицерский пай - не матросская доля.";
				link.l1 = "Ладно, согласен.";
				link.l1.go = "hire_2";
				link.l2 = "Тогда служи матросом.";
				link.l2.go = "exit";
			}
		break;

		case "hire_2":
			if (FindFreeRandomOfficer() < 1)
			{
				dialog.text = "Так у вас же все офицерские места заняты, капитан.";
				link.l1 = "И то верно.";
				link.l1.go = "exit";
				break;
			}
			if (sti(pchar.money) < sti(NPChar.quest.OfficerPrice))
			{
				dialog.text = "Капитан, а подъёмные?.. Без них никак.";
				link.l1 = "Позже.";
				link.l1.go = "exit";
				break;
			}
			AddMoneyToCharacter(pchar, -sti(NPChar.quest.OfficerPrice));
			dialog.text = "Спасибо, капитан! Не подведу!";
			link.l1 = "Смотри у меня.";
			link.l1.go = "hire_exit";
		break;

		case "hire_exit":
			pchar.questTemp.SWHireIdx = NPChar.index;
			NPChar.Dialog.CurrentNode = "hired";
			AddDialogExitQuestFunction("ShipWalk_HireDone");
			DialogExit();
		break;

		// ---------------------------------------------------------------- dice
		case "Dice_Game":
			if (sti(NPChar.Money) < 120)
			{
				dialog.text = "Я пустой, капитан, всё до медяка спустил. После жалованья - с радостью.";
				link.l1 = "Ладно.";
				link.l1.go = "exit";
				break;
			}
			dialog.text = "В кости? С капитаном? Давайте! Только по-маленькой.";
			link.l1 = "По 20 монет за кубик.";
			link.l1.go = "Dice_20";
			link.l2 = "По 50 монет за кубик.";
			link.l2.go = "Dice_50";
			link.l3 = "Как играем?";
			link.l3.go = "Dice_Rule";
			link.l4 = "В другой раз.";
			link.l4.go = "exit";
		break;

		case "Dice_Rule":
			dialog.text = DICE_RULE;
			link.l1 = "По 20 за кубик.";
			link.l1.go = "Dice_20";
			link.l2 = "Нет, не сейчас.";
			link.l2.go = "exit";
		break;

		case "Dice_20":
			iRate = 20;
			if (!CheckDiceGameSmallRate()) { dialog.text = "Не, капитан, про вашу удачу в костях уже байки травят. Не буду."; link.l1 = "Как знаешь."; link.l1.go = "exit"; break; }
			if (Dialog_CoopMoney() < iRate * 6) { dialog.text = "Капитан, у вас самого-то монет нет!"; link.l1 = "Бывает."; link.l1.go = "exit"; break; }
			if (sti(NPChar.Money) < iRate * 6) { dialog.text = "У меня столько нет, капитан."; link.l1 = "Жаль."; link.l1.go = "exit"; break; }
			pchar.GenQuest.Dice.npcharIdx = NPChar.index;
			pchar.GenQuest.Dice.iRate = iRate;
			pchar.GenQuest.Dice.SitType = false;
			dialog.text = "Идёт, по 20!";
			link.l1 = "Бросай!";
			link.l1.go = "Dice_go";
		break;

		case "Dice_50":
			iRate = 50;
			if (!CheckDiceGameSmallRate()) { dialog.text = "Не, капитан, про вашу удачу в костях уже байки травят. Не буду."; link.l1 = "Как знаешь."; link.l1.go = "exit"; break; }
			if (Dialog_CoopMoney() < iRate * 6) { dialog.text = "Капитан, у вас самого-то монет нет!"; link.l1 = "Бывает."; link.l1.go = "exit"; break; }
			if (sti(NPChar.Money) < iRate * 6) { dialog.text = "Это мне не по карману, капитан. Давайте по 20."; link.l1 = "Давай по 20."; link.l1.go = "Dice_20"; link.l2 = "Нет, не буду."; link.l2.go = "exit"; break; }
			pchar.GenQuest.Dice.npcharIdx = NPChar.index;
			pchar.GenQuest.Dice.iRate = iRate;
			pchar.GenQuest.Dice.SitType = false;
			dialog.text = "Эх, гулять так гулять! По 50!";
			link.l1 = "Бросай!";
			link.l1.go = "Dice_go";
		break;

		case "Dice_go":
			Diag.CurrentNode = Diag.TempNode;
			DialogExit();
			LaunchDiceGame();
		break;

		// ---------------------------------------------------------------- cards
		case "Card_Game":
			if (sti(NPChar.Money) < 150)
			{
				dialog.text = "Я на мели, капитан. Не на что играть.";
				link.l1 = "Ладно.";
				link.l1.go = "exit";
				break;
			}
			dialog.text = "В карты? Можно! Колода у меня как раз с собой.";
			link.l1 = "По 50 монет.";
			link.l1.go = "Cards_50";
			link.l2 = "По 100 монет.";
			link.l2.go = "Cards_100";
			link.l3 = "Какие правила?";
			link.l3.go = "Cards_Rule";
			link.l4 = "В другой раз.";
			link.l4.go = "exit";
		break;

		case "Cards_Rule":
			dialog.text = CARDS_RULE;
			link.l1 = "По 50 монет.";
			link.l1.go = "Cards_50";
			link.l2 = "Нет, не сейчас.";
			link.l2.go = "exit";
		break;

		case "Cards_50":
			iRate = 50;
			if (!CheckCardsGameSmallRate()) { dialog.text = "С вами в карты? Не, капитан, говорят, вы шулер."; link.l1 = "Враньё."; link.l1.go = "exit"; break; }
			if (Dialog_CoopMoney() < iRate * 3) { dialog.text = "Капитан, у вас самого-то монет нет!"; link.l1 = "Бывает."; link.l1.go = "exit"; break; }
			if (sti(NPChar.Money) < iRate * 3) { dialog.text = "У меня столько нет, капитан."; link.l1 = "Жаль."; link.l1.go = "exit"; break; }
			pchar.GenQuest.Cards.npcharIdx = NPChar.index;
			pchar.GenQuest.Cards.iRate = iRate;
			pchar.GenQuest.Cards.SitType = false;
			dialog.text = "По 50, идёт.";
			link.l1 = "Сдавай!";
			link.l1.go = "Cards_go";
		break;

		case "Cards_100":
			iRate = 100;
			if (!CheckCardsGameSmallRate()) { dialog.text = "С вами в карты? Не, капитан, говорят, вы шулер."; link.l1 = "Враньё."; link.l1.go = "exit"; break; }
			if (Dialog_CoopMoney() < iRate * 3) { dialog.text = "Капитан, у вас самого-то монет нет!"; link.l1 = "Бывает."; link.l1.go = "exit"; break; }
			if (sti(NPChar.Money) < iRate * 3) { dialog.text = "Это мне не по карману. Давайте по 50."; link.l1 = "Давай по 50."; link.l1.go = "Cards_50"; link.l2 = "Нет, не буду."; link.l2.go = "exit"; break; }
			pchar.GenQuest.Cards.npcharIdx = NPChar.index;
			pchar.GenQuest.Cards.iRate = iRate;
			pchar.GenQuest.Cards.SitType = false;
			dialog.text = "По сотне! Ну, держитесь, капитан.";
			link.l1 = "Сдавай!";
			link.l1.go = "Cards_go";
		break;

		case "Cards_go":
			Diag.CurrentNode = Diag.TempNode;
			DialogExit();
			LaunchCardsGame();
		break;
	}
}
