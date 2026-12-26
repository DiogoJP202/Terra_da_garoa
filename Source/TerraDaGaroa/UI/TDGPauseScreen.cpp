// Terra da Garoa

#include "UI/TDGPauseScreen.h"

#include "Persistence/TDGSaveSubsystem.h"
#include "UI/TDGInterfaceComponent.h"

#define LOCTEXT_NAMESPACE "TDGInterface"

FText UTDGPauseScreen::DescribeSituation() const
{
	return GetInterface().GetObjective();
}

TArray<FTDGChoice> UTDGPauseScreen::FindChoices()
{
	UTDGSaveSubsystem* Saves = UTDGSaveSubsystem::Find(*GetWorld());
	const bool bHasRecord = Saves && Saves->HasRecord();
	const FText WillLose = bHasRecord ? LOCTEXT("LoseSinceRecord", "O que você fez depois do último registro será perdido.") : LOCTEXT("LoseEverything", "Você ainda não registrou nada. Tudo o que fez será perdido.");

	TArray<FTDGChoice> Answers;
	Answers.Add({ LOCTEXT("Resume", "Voltar ao jogo"), FText::GetEmpty(), [this]() { GetInterface().Close(); } });
	if (bHasRecord)
	{
		Answers.Add({ LOCTEXT("ReturnToRecord", "Voltar ao último registro"), WillLose, [Saves]() { Saves->ReturnToRecord(); } });
	}
	if (Saves)
	{
		Answers.Add({ LOCTEXT("StartOver", "Começar de novo"), LOCTEXT("WillStartOver", "Voltar ao começo? O último registro só é trocado quando você bater o ponto de novo."), [Saves]() { Saves->StartOver(); } });
	}
	Answers.Add({ LOCTEXT("Quit", "Sair do jogo"), WillLose, [this]() { Quit(); } });
	return Answers;
}

#undef LOCTEXT_NAMESPACE
