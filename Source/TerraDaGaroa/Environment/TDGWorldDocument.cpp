// Terra da Garoa

#include "Environment/TDGWorldDocument.h"

#include "Components/StaticMeshComponent.h"
#include "Documents/TDGDocumentDefinition.h"
#include "Documents/TDGDocumentsComponent.h"
#include "Interaction/TDGInteractionChannel.h"
#include "Persistence/TDGPersistentComponent.h"

#define LOCTEXT_NAMESPACE "TDGEnvironment"

ATDGWorldDocument::ATDGWorldDocument()
{
	InteractionPriority = 0.2f;
	InteractionLift = 25.f;
	Mesh->SetCollisionResponseToChannel(TDGInteractionChannel, ECR_Ignore);
	Persistent = CreateDefaultSubobject<UTDGPersistentComponent>(TEXT("Persistent"));
}

void ATDGWorldDocument::SaveState(FTDGObjectState& State) const
{
	State.Set(TDGState::Taken, bTaken ? 1 : 0);
}

void ATDGWorldDocument::LoadState(const FTDGObjectState& State)
{
	bTaken = State.Get(TDGState::Taken) != 0;
	if (bTaken)
	{
		RemoveFromWorld();
	}
}

FText ATDGWorldDocument::GetInteractionText() const
{
	return FText::Format(LOCTEXT("ReadDocument", "Ler: {0}"), Document ? Document->Title : FText::GetEmpty());
}

FTDGInteractionResult ATDGWorldDocument::HandleInteraction(AActor* Interactor)
{
	UTDGDocumentsComponent* Documents = Interactor ? Interactor->FindComponentByClass<UTDGDocumentsComponent>() : nullptr;
	if (!Documents)
	{
		return FTDGInteractionResult::Refused(FText::GetEmpty());
	}
	Documents->Add(*Document);
	if (!bStaysInPlace)
	{
		bTaken = true;
		RemoveFromWorld();
		OnStateChanged.Broadcast(TDGState::Taken);
	}
	return FTDGInteractionResult::Done(FText::GetEmpty(), Document);
}

#undef LOCTEXT_NAMESPACE
