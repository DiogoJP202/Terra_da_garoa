// Terra da Garoa

#include "Prototype/TDGPrototypeDocument.h"

#define LOCTEXT_NAMESPACE "TDGPrototype"

ATDGPrototypeDocument::ATDGPrototypeDocument()
{
	InteractionText = LOCTEXT("TakeDocument", "Pegar documento");
}

void ATDGPrototypeDocument::Interact(AActor*)
{
	bTaken = true;
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
	OnTaken.Broadcast();
}

#undef LOCTEXT_NAMESPACE
