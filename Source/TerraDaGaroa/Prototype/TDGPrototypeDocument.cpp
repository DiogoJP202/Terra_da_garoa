// Terra da Garoa

#include "Prototype/TDGPrototypeDocument.h"

#include "Documents/TDGDocumentsComponent.h"

#define LOCTEXT_NAMESPACE "TDGPrototype"

ATDGPrototypeDocument::ATDGPrototypeDocument()
{
	InteractionText = LOCTEXT("TakeDocument", "Pegar documento");
}

FTDGInteractionResult ATDGPrototypeDocument::HandleInteraction(AActor* Interactor)
{
	UTDGDocumentsComponent* Documents = Interactor ? Interactor->FindComponentByClass<UTDGDocumentsComponent>() : nullptr;
	if (Documents && Document)
	{
		Documents->Add(*Document);
	}
	bTaken = true;
	RemoveFromWorld();
	OnTaken.Broadcast();
	return FTDGInteractionResult::Done();
}

#undef LOCTEXT_NAMESPACE
