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
	virtual bool CanInteract() const override { return Document && !bTaken; }
	virtual FText GetInteractionText() const override;

	/** Um palmo acima do papel. Do peito, a quina de um balcão esconde o que está deitado nele. */
	virtual FVector GetInteractionLocation() const override { return Super::GetInteractionLocation() + FVector(0.0, 0.0, 25.0); }

	virtual FTDGInteractionResult Interact(AActor* Interactor) override;

	bool IsTaken() const { return bTaken; }
	UTDGDocumentDefinition* GetDocument() const { return Document; }

	/** Usado por quem o cria em código. */
	void SetDocument(UTDGDocumentDefinition* InDocument) { Document = InDocument; }

private:
	UPROPERTY(EditAnywhere, Category = "TDG")
	TObjectPtr<UTDGDocumentDefinition> Document;

	/** Está preso à parede ou à mesa: o jogador lê e deixa. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	bool bStaysInPlace = false;

	bool bTaken = false;
};
