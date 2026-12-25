// Terra da Garoa

#pragma once

#include "Prototype/TDGPrototypeInteractable.h"
#include "TDGPrototypeDocument.generated.h"

DECLARE_MULTICAST_DELEGATE(FTDGOnDocumentTaken);

/** O documento que o jogador entra no prédio para buscar. Some ao ser pego. */
UCLASS()
class ATDGPrototypeDocument : public ATDGPrototypeInteractable
{
	GENERATED_BODY()

public:
	ATDGPrototypeDocument();

	virtual bool CanInteract() const override { return !bTaken; }
	virtual void Interact(AActor* Interactor) override;

	bool IsTaken() const { return bTaken; }

	FTDGOnDocumentTaken OnTaken;

private:
	bool bTaken = false;
};
