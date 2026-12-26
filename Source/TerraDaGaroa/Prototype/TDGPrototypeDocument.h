// Terra da Garoa

#pragma once

#include "Interaction/TDGInteractableActor.h"
#include "TDGPrototypeDocument.generated.h"

class UTDGDocumentDefinition;

DECLARE_MULTICAST_DELEGATE(FTDGOnDocumentTaken);

/** O documento que o jogador entra no prédio para buscar. Some ao ser pego e vai para os documentos dele. */
UCLASS()
class ATDGPrototypeDocument : public ATDGInteractableActor
{
	GENERATED_BODY()

public:
	ATDGPrototypeDocument();

	virtual bool CanInteract() const override { return !bTaken; }

	bool IsTaken() const { return bTaken; }

	const UTDGDocumentDefinition* GetDocument() const { return Document; }

	FTDGOnDocumentTaken OnTaken;

protected:
	virtual FTDGInteractionResult HandleInteraction(AActor* Interactor) override;

private:
	UPROPERTY(EditAnywhere, Category = "TDG")
	TObjectPtr<UTDGDocumentDefinition> Document;

	bool bTaken = false;
};
