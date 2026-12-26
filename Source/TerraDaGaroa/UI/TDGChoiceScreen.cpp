// Terra da Garoa

#include "UI/TDGChoiceScreen.h"

#include "Algo/Transform.h"
#include "Components/TextBlock.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UI/TDGEntryWidgets.h"
#include "UI/TDGInterfaceComponent.h"

#define LOCTEXT_NAMESPACE "TDGInterface"

void UTDGChoiceScreen::Open()
{
	Super::Open();
	Choices = FindChoices();
	Selected = 0;
	Asked = INDEX_NONE;
	Refresh();
}

FText UTDGChoiceScreen::GetSelected() const
{
	return Entries.IsValidIndex(Selected) ? Entries[Selected]->GetText() : FText::GetEmpty();
}

FText UTDGChoiceScreen::GetNote() const
{
	return Note->GetText();
}

void UTDGChoiceScreen::Refresh()
{
	TArray<FText> Lines;
	if (Asked != INDEX_NONE)
	{
		Lines = { LOCTEXT("No", "Não"), LOCTEXT("Yes", "Sim") };
	}
	else
	{
		Algo::Transform(Choices, Lines, &FTDGChoice::Text);
	}

	Fill<UTDGTextEntry>(*ListPanel, EntryClass, Entries, Lines.Num(), [this](UTDGTextEntry& Entry)
	{
		Entry.OnPointed.BindUObject(this, &UTDGChoiceScreen::Select);
		Entry.OnClicked.BindUObject(this, &UTDGChoiceScreen::Confirm);
	});
	for (int32 Index = 0; Index < Lines.Num(); ++Index)
	{
		Entries[Index]->SetText(Lines[Index]);
		Entries[Index]->SetSelected(Index == Selected);
	}
	Note->SetText(Asked != INDEX_NONE ? Choices[Asked].Warning : DescribeSituation());
}

bool UTDGChoiceScreen::HandleCommand(ETDGMenuCommand Command)
{
	const int32 Count = Asked != INDEX_NONE ? 2 : Choices.Num();
	switch (Command)
	{
	case ETDGMenuCommand::Up:
		Select(TDGMenuRules::Cycle(Selected, Count, -1));
		return true;
	case ETDGMenuCommand::Down:
		Select(TDGMenuRules::Cycle(Selected, Count, 1));
		return true;
	case ETDGMenuCommand::Confirm:
		Confirm(Selected);
		return true;
	case ETDGMenuCommand::Back:
		if (Asked == INDEX_NONE)
		{
			return !HasGameBehind();
		}
		GetInterface().PlayMove();
		Ask(INDEX_NONE);
		return true;
	case ETDGMenuCommand::Close:
		return !HasGameBehind();
	default:
		return false;
	}
}

void UTDGChoiceScreen::Select(int32 Index)
{
	if (Index != Selected)
	{
		Selected = Index;
		GetInterface().PlayMove();
		Refresh();
	}
}

void UTDGChoiceScreen::Confirm(int32 Index)
{
	const bool bAnswering = Asked != INDEX_NONE;
	const int32 Choice = bAnswering ? Asked : Index;
	if (bAnswering && Index == 0)
	{
		GetInterface().PlayMove();
		Ask(INDEX_NONE);
	}
	else if (!bAnswering && !Choices[Choice].Warning.IsEmpty())
	{
		GetInterface().PlayMove();
		Ask(Choice);
	}
	else
	{
		GetInterface().PlayConfirm();
		const TFunction<void()> Act = Choices[Choice].Act; // Agir pode refazer a lista.
		Act();
	}
}

void UTDGChoiceScreen::Ask(int32 Index)
{
	// O "não" vem aceso. Quem desiste volta para a resposta em que estava.
	Selected = Index == INDEX_NONE ? Asked : 0;
	Asked = Index;
	Refresh();
}

void UTDGChoiceScreen::Quit()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

#undef LOCTEXT_NAMESPACE
