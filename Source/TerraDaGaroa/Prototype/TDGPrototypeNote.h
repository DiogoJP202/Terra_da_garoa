// Terra da Garoa

#pragma once

#include "Prototype/TDGPrototypeInteractable.h"
#include "TDGPrototypeNote.generated.h"

DECLARE_MULTICAST_DELEGATE(FTDGOnNoteRead);

/**
 * Um papel para ler. O texto aparece na tela, porque na textura de um objeto distante ninguém
 * o leria. Quem se afasta ou se vira para de ler.
 */
UCLASS()
class ATDGPrototypeNote : public ATDGPrototypeInteractable
{
	GENERATED_BODY()

public:
	ATDGPrototypeNote();

	virtual FText GetInteractionText() const override { return bBeingRead ? StopReadingText : InteractionText; }
	virtual FVector GetInteractionLocation() const override;
	virtual void Interact(AActor* Interactor) override;
	virtual void SetFocused(bool bFocused) override;

	bool IsBeingRead() const { return bBeingRead; }
	const FText& GetContents() const { return Contents; }

	FTDGOnNoteRead OnRead;

private:
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (MultiLine = "true"))
	FText Contents;

	UPROPERTY(EditAnywhere, Category = "TDG")
	FText StopReadingText;

	bool bBeingRead = false;
};
