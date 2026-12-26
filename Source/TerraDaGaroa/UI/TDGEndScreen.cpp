// Terra da Garoa

#include "UI/TDGEndScreen.h"

#include "Persistence/TDGSaveSubsystem.h"

#define LOCTEXT_NAMESPACE "TDGInterface"

TArray<FTDGChoice> UTDGEndScreen::FindChoices()
{
	TArray<FTDGChoice> Answers;
	if (UTDGSaveSubsystem* Saves = UTDGSaveSubsystem::Find(*GetWorld()))
	{
		Answers.Add({ LOCTEXT("ReturnToTitle", "Voltar ao início"), FText::GetEmpty(), [Saves]() { Saves->ReturnToTitle(); } });
	}
	Answers.Add({ LOCTEXT("Quit", "Sair do jogo"), FText::GetEmpty(), [this]() { Quit(); } });
	return Answers;
}

#undef LOCTEXT_NAMESPACE
