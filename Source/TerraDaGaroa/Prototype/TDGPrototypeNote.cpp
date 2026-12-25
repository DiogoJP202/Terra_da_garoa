// Terra da Garoa

#include "Prototype/TDGPrototypeNote.h"

#define LOCTEXT_NAMESPACE "TDGPrototype"

ATDGPrototypeNote::ATDGPrototypeNote()
{
	InteractionText = LOCTEXT("ReadNote", "Ler o bilhete");
	StopReadingText = LOCTEXT("StopReading", "Parar de ler");
}

FVector ATDGPrototypeNote::GetInteractionLocation() const
{
	// O alcance é medido do peito, e de lá a quina de um balcão esconde o papel deitado nele.
	// Quem lê olha de cima, então o ponto fica um palmo acima do papel.
	return Super::GetInteractionLocation() + FVector(0.0, 0.0, 25.0);
}

void ATDGPrototypeNote::Interact(AActor*)
{
	bBeingRead = !bBeingRead;
	if (bBeingRead)
	{
		OnRead.Broadcast();
	}
}

void ATDGPrototypeNote::SetFocused(bool bFocused)
{
	Super::SetFocused(bFocused);
	bBeingRead = false;
}

#undef LOCTEXT_NAMESPACE
