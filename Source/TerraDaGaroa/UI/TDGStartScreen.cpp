// Terra da Garoa

#include "UI/TDGStartScreen.h"

#include "Persistence/TDGSaveGame.h"
#include "Persistence/TDGSaveSubsystem.h"
#include "UI/TDGInterfaceComponent.h"

#define LOCTEXT_NAMESPACE "TDGInterface"

bool UTDGStartScreen::HandleCommand(ETDGMenuCommand Command)
{
	// Atrás desta tela ainda não há partida para onde voltar.
	return Super::HandleCommand(Command) || Command == ETDGMenuCommand::Back || Command == ETDGMenuCommand::Close;
}

FText UTDGStartScreen::Describe(const TDGSaveFile::FFound& Found)
{
	switch (Found.Status)
	{
	case ETDGSaveStatus::Missing:
		return FText::GetEmpty();
	case ETDGSaveStatus::Ready:
	{
		const FText When = FText::Format(LOCTEXT("LastRecord", "Último registro:\n{0}."), FText::FromString(Found.Save->When.ToString(TEXT("%d/%m/%Y, %H:%M"))));
		return Found.bOtherIsDamaged ? FText::Format(LOCTEXT("OlderRecord", "Um registro está danificado. Vale o que está inteiro.\n{0}"), When) : When;
	}
	case ETDGSaveStatus::TooNew:
		return LOCTEXT("TooNew", "O registro é de uma versão mais nova do jogo e não pode ser aberto nesta.");
	case ETDGSaveStatus::MapMissing:
		return LOCTEXT("MapMissing", "O lugar do último registro não existe mais nesta versão do jogo.");
	default:
		return LOCTEXT("Damaged", "O registro está danificado e não pode ser aberto.");
	}
}

TArray<FTDGChoice> UTDGStartScreen::FindChoices()
{
	UTDGSaveSubsystem* Saves = UTDGSaveSubsystem::Find(*GetWorld());
	const TDGSaveFile::FFound Found = Saves->FindSave();
	Situation = Describe(Found);

	TArray<FTDGChoice> Answers;
	FText Warning;
	if (Found.Save)
	{
		Answers.Add({ LOCTEXT("Continue", "Continuar"), FText::GetEmpty(), [Saves]() { Saves->Continue(); } });
		Warning = LOCTEXT("WillBeReplaced", "Começar do zero? O registro que existe será trocado quando você bater o ponto na partida nova.");
	}
	Answers.Add({ LOCTEXT("NewGame", "Novo jogo"), Warning, [this, Saves]()
	{
		Saves->StartHere();
		GetInterface().Close();
	} });
	Answers.Add({ LOCTEXT("Quit", "Sair do jogo"), FText::GetEmpty(), [this]() { Quit(); } });
	return Answers;
}

#undef LOCTEXT_NAMESPACE
