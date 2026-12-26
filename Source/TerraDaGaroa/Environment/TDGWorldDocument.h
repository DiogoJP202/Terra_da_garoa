// Terra da Garoa

#pragma once

#include "Interaction/TDGInteractableActor.h"
#include "TDGWorldDocument.generated.h"

class UTDGDocumentDefinition;

/** Um papel no mundo. Ler o põe entre os documentos do jogador, e por isso ele nunca precisa voltar. */
UCLASS()
class ATDGWorldDocument : public ATDGInteractableActor
{
	GENERATED_BODY()

public:
	ATDGWorldDocument();

	virtual bool CanInteract() const override { return Document && !bTaken; }
	virtual FText GetInteractionText() const override;

	bool IsTaken() const { return bTaken; }
	UTDGDocumentDefinition* GetDocument() const { return Document; }

	/** Usado por quem o cria em código. */
	void SetDocument(UTDGDocumentDefinition* InDocument) { Document = InDocument; }

protected:
	virtual FTDGInteractionResult HandleInteraction(AActor* Interactor) override;

private:
	UPROPERTY(EditAnywhere, Category = "TDG")
	TObjectPtr<UTDGDocumentDefinition> Document;

	/** Está preso à parede ou à mesa: o jogador lê e deixa. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	bool bStaysInPlace = false;

	bool bTaken = false;
};
