// Terra da Garoa

#include "Prototype/TDGPrototypeNote.h"

#include "Documents/TDGDocumentsComponent.h"

#define LOCTEXT_NAMESPACE "TDGPrototype"

ATDGPrototypeNote::ATDGPrototypeNote()
{
	InteractionText = LOCTEXT("ReadNote", "Ler o bilhete");
	StopReadingText = LOCTEXT("StopReading", "Parar de ler");
	InteractionLift = 25.f; // Quem lê olha de cima.
}

FTDGInteractionResult ATDGPrototypeNote::HandleInteraction(AActor* Interactor)
{
	bBeingRead = !bBeingRead;
	if (bBeingRead)
	{
		UTDGDocumentsComponent* Documents = Interactor ? Interactor->FindComponentByClass<UTDGDocumentsComponent>() : nullptr;
		if (Documents && Document)
		{
			Documents->Add(*Document);
			Documents->MarkRead(Document);
		}
		OnRead.Broadcast();
	}
	return FTDGInteractionResult::Done();
}

void ATDGPrototypeNote::SetFocused(bool bFocused)
{
	Super::SetFocused(bFocused);
	bBeingRead = false;
}

#undef LOCTEXT_NAMESPACE
