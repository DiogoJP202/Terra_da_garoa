// Terra da Garoa

#include "Puzzles/TDGPuzzleComponent.h"

#include "Documents/TDGDocumentDefinition.h"
#include "Documents/TDGDocumentsComponent.h"
#include "Engine/World.h"
#include "Inventory/TDGInventoryComponent.h"
#include "Inventory/TDGItemDefinition.h"
#include "Kismet/GameplayStatics.h"
#include "Persistence/TDGPersistentComponent.h"
#include "Persistence/TDGSaveSubsystem.h"
#include "Puzzles/TDGReleasable.h"

#define LOCTEXT_NAMESPACE "TDGPuzzles"

namespace
{
	const FName SolvedName(TEXT("Solved"));
	const FName TriedName(TEXT("Tried"));
	const FName DisabledName(TEXT("Disabled"));

	bool Owns(const AActor& Who, const UTDGDefinition& Definition)
	{
		if (const UTDGItemDefinition* Item = Cast<UTDGItemDefinition>(&Definition))
		{
			const UTDGInventoryComponent* Inventory = Who.FindComponentByClass<UTDGInventoryComponent>();
			return Inventory && Inventory->Has(*Item);
		}
		const UTDGDocumentsComponent* Documents = Who.FindComponentByClass<UTDGDocumentsComponent>();
		return Documents && Documents->Has(Cast<UTDGDocumentDefinition>(&Definition));
	}

	bool IsInState(const AActor& Object, FName State)
	{
		const UTDGPersistentComponent* Persistent = Object.FindComponentByClass<UTDGPersistentComponent>();
		return Persistent && Persistent->Save().Get(State) != 0;
	}

	bool HasHappened(const UWorld& World, FName What)
	{
		const UTDGSaveSubsystem* Saves = UTDGSaveSubsystem::Find(World);
		return Saves && Saves->GetProgress(What) > 0;
	}
}

bool FTDGPuzzleCondition::IsMet(const AActor* Who, const UWorld& World) const
{
	if (Owned && !(Who && Owns(*Who, *Owned)))
	{
		return false;
	}
	if (Object)
	{
		return IsInState(*Object, Name);
	}
	return Name.IsNone() || HasHappened(World, Name);
}

void UTDGPuzzleComponent::Setup(FName Id, const FString& InAnswer, const TArray<FTDGPuzzleCondition>& InConditions, const TArray<AActor*>& InReleases, UTDGDocumentDefinition* InReveals)
{
	PuzzleId = Id;
	Answer = InAnswer;
	Conditions = InConditions;
	Releases = InReleases;
	Reveals = InReveals;
}

bool UTDGPuzzleComponent::CanTry(const AActor* Who, FText& OutWhyNot) const
{
	OutWhyNot = FText::GetEmpty();
	if (bSolved || bDisabled)
	{
		return false;
	}
	const FTDGPuzzleCondition* Lacking = Conditions.FindByPredicate([this, Who](const FTDGPuzzleCondition& Condition) { return !Condition.IsMet(Who, *GetWorld()); });
	if (Lacking)
	{
		OutWhyNot = Lacking->Missing.IsEmpty() ? LOCTEXT("SomethingMissing", "Falta alguma coisa.") : Lacking->Missing;
	}
	return !Lacking;
}

ETDGPuzzleState UTDGPuzzleComponent::GetState(const AActor* Who) const
{
	if (bSolved)
	{
		return ETDGPuzzleState::Solved;
	}
	if (bDisabled)
	{
		return ETDGPuzzleState::Disabled;
	}
	FText WhyNot;
	return !CanTry(Who, WhyNot) ? ETDGPuzzleState::Inactive : bTried ? ETDGPuzzleState::InProgress : ETDGPuzzleState::Available;
}

FTDGInteractionResult UTDGPuzzleComponent::Submit(const FString& Given, AActor* Who)
{
	FText WhyNot;
	if (!CanTry(Who, WhyNot))
	{
		return FTDGInteractionResult::Refused(WhyNot);
	}

	LastGiven = Given;
	bTried = true;
	if (Answer.IsEmpty() || !Given.Equals(Answer, ESearchCase::IgnoreCase))
	{
		OnMissed.Broadcast(Given);
		return FTDGInteractionResult::Refused(WrongText.IsEmpty() ? LOCTEXT("Wrong", "Não é isso.") : WrongText);
	}

	bSolved = true;
	if (UTDGSaveSubsystem* Saves = UTDGSaveSubsystem::Find(*GetWorld()))
	{
		Saves->SetProgress(PuzzleId, 1);
	}
	ReleaseAll();
	UTDGDocumentsComponent* Documents = Who ? Who->FindComponentByClass<UTDGDocumentsComponent>() : nullptr;
	if (Reveals && Documents)
	{
		Documents->Add(*Reveals);
	}
	if (SolvedSound)
	{
		UGameplayStatics::PlaySound2D(this, SolvedSound);
	}
	OnSolved.Broadcast(true);
	return FTDGInteractionResult::Done(SolvedText);
}

void UTDGPuzzleComponent::ReleaseAll()
{
	TArray<AActor*> Actors = { GetOwner() };
	Actors.Append(Releases);
	for (AActor* Actor : Actors)
	{
		if (!Actor)
		{
			continue;
		}
		if (ITDGReleasable* Releasable = Cast<ITDGReleasable>(Actor))
		{
			Releasable->Release();
		}
		for (UActorComponent* Component : Actor->GetComponents())
		{
			if (ITDGReleasable* Releasable = Cast<ITDGReleasable>(Component))
			{
				Releasable->Release();
			}
		}
	}
}

void UTDGPuzzleComponent::SaveState(FTDGObjectState& State) const
{
	State.Set(SolvedName, bSolved ? 1 : 0);
	State.Set(TriedName, bTried ? 1 : 0);
	State.Set(DisabledName, bDisabled ? 1 : 0);
}

void UTDGPuzzleComponent::LoadState(const FTDGObjectState& State)
{
	bSolved = State.Get(SolvedName) != 0;
	bTried = State.Get(TriedName) != 0;
	bDisabled = State.Get(DisabledName) != 0;
	if (bSolved)
	{
		// O que ele soltou também guarda o próprio estado. Pedir de novo cobre um objeto que entrou no mapa depois do save.
		ReleaseAll();
		OnSolved.Broadcast(false);
	}
}

#undef LOCTEXT_NAMESPACE
