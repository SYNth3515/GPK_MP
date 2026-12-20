// mod "smugweap": the courier of the smugglers on the shore
void ProcessDialogEvent()
{
	ref NPChar;
	aref Link, NextDiag;

	DeleteAttribute(&Dialog,"Links");

	makeref(NPChar,CharacterRef);
	makearef(Link, Dialog.Links);
	makearef(NextDiag, NPChar.Dialog);

	switch(Dialog.CurrentNode)
	{
		case "First time":
			NextDiag.TempNode = "First time";
			dialog.text = SW_CourierText();
			link.l1 = "Подождите, я скоро вернусь с деньгами.";
			link.l1.go = "exit";
			if (SW_CanPay())
			{
				link.l1 = "Вот деньги. Давай товар.";
				link.l1.go = "pay";
				link.l2 = "Подождите, я скоро вернусь.";
				link.l2.go = "exit";
			}
		break;

		case "pay":
			SW_Complete();
			dialog.text = "Приятно иметь дело. Если что понадобится — ты знаешь, где нас искать.";
			link.l1 = "Бывай.";
			link.l1.go = "exit_done";
		break;

		case "exit_done":
			NextDiag.TempNode = "Gone";
			NextDiag.CurrentNode = "Gone";
			DialogExit();
		break;

		case "Gone":
			NextDiag.TempNode = "Gone";
			dialog.text = "Сделка закрыта. Шёл бы ты отсюда, пока патруль не нагрянул.";
			link.l1 = "...";
			link.l1.go = "exit";
		break;

		case "exit":
			NextDiag.CurrentNode = NextDiag.TempNode;
			DialogExit();
		break;
	}
}
