// Terra da Garoa

#include "Environment/TDGWorldDocument.h"

#include "Components/StaticMeshComponent.h"
#include "Documents/TDGDocumentDefinition.h"
#include "Documents/TDGDocumentsComponent.h"
#include "Interaction/TDGInteractionChannel.h"

#define LOCTEXT_NAMESPACE "TDGEnvironment"

ATDGWorldDocument::ATDGWorldDocument()
{
	InteractionPriority = 0.2f;
	InteractionLift = 25.f;
	Mesh->SetCollisionResponseToChannel(TDGInteractionChannel, ECR_Ignore);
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
