// Terra da Garoa

#pragma once

#include "Interaction/TDGInteractableActor.h"
#include "TDGPrototypeNote.generated.h"

class UTDGDocumentDefinition;

DECLARE_MULTICAST_DELEGATE(FTDGOnNoteRead);

/**
 * Um papel para ler. O texto aparece na tela, porque na textura de um objeto distante ninguém
 * o leria. Quem se afasta ou se vira para de ler, e relê nos documentos do personagem.
 */
UCLASS()
class ATDGPrototypeNote : public ATDGInteractableActor
{
	GENERATED_BODY()

public:
	ATDGPrototypeNote();

	virtual FText GetInteractionText() const override { return bBeingRead ? StopReadingText : InteractionText; }
	virtual void SetFocused(bool bFocused) override;

	bool IsBeingRead() const { return bBeingRead; }
	const FText& GetContents() const { return Contents; }

	FTDGOnNoteRead OnRead;

protected:
	virtual FTDGInteractionResult HandleInteraction(AActor* Interactor) override;

private:
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (MultiLine = "true"))
	FText Contents;

	UPROPERTY(EditAnywhere, Category = "TDG")
	FText StopReadingText;

	/** O mesmo texto, para reler depois. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	TObjectPtr<UTDGDocumentDefinition> Document;

	bool bBeingRead = false;
};
