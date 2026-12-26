// Terra da Garoa

#pragma once

#include "Interaction/TDGInteractableActor.h"
#include "Persistence/TDGPersistent.h"
#include "TDGWorldDocument.generated.h"

class UTDGDocumentDefinition;
class UTDGPersistentComponent;

/** Um papel no mundo. Ler o põe entre os documentos do jogador, e por isso ele nunca precisa voltar. */
UCLASS()
class ATDGWorldDocument : public ATDGInteractableActor, public ITDGPersistent
{
	GENERATED_BODY()

public:
	ATDGWorldDocument();

	virtual bool CanInteract() const override { return Document && !bTaken; }
	virtual FText GetInteractionText() const override;

	virtual void SaveState(FTDGObjectState& State) const override;
	virtual void LoadState(const FTDGObjectState& State) override;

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

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UTDGPersistentComponent> Persistent;

	bool bTaken = false;
};
