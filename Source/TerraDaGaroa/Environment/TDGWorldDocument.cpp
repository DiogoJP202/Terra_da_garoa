// Terra da Garoa

#include "Environment/TDGWorldDocument.h"

#include "Documents/TDGDocumentDefinition.h"
#include "Documents/TDGDocumentsComponent.h"

#define LOCTEXT_NAMESPACE "TDGEnvironment"

FText ATDGWorldDocument::GetInteractionText() const
{
	return FText::Format(LOCTEXT("ReadDocument", "Ler: {0}"), Document ? Document->Title : FText::GetEmpty());
}

FTDGInteractionResult ATDGWorldDocument::Interact(AActor* Interactor)
{
	UTDGDocumentsComponent* Documents = Interactor ? Interactor->FindComponentByClass<UTDGDocumentsComponent>() : nullptr;
	if (!Documents || !CanInteract())
	{
		return FTDGInteractionResult::Refused(FText::GetEmpty());
	}
	Documents->Add(*Document);
	if (!bStaysInPlace)
	{
		bTaken = true;
		RemoveFromWorld();
	}
	return FTDGInteractionResult::Done(FText::GetEmpty(), Document);
}

#undef LOCTEXT_NAMESPACE
