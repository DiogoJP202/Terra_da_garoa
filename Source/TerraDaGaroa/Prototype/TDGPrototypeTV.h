// Terra da Garoa

#pragma once

#include "Prototype/TDGPrototypeInteractable.h"
#include "TDGPrototypeTV.generated.h"

class UPointLightComponent;

/** TV do protótipo. Ao ligar, chama a atenção; ligada, encobre o que acontece por perto. */
UCLASS()
class ATDGPrototypeTV : public ATDGPrototypeInteractable
{
	GENERATED_BODY()

public:
	ATDGPrototypeTV();

	virtual FText GetInteractionText() const override;
	virtual void Interact(AActor* Interactor) override;

	bool IsOn() const { return SourceId != 0; }

private:
	/** A imagem acesa. A malha e o material são definidos no Blueprint. */
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UStaticMeshComponent> Screen;

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UPointLightComponent> Glow;

	UPROPERTY(EditAnywhere, Category = "TDG")
	FText TurnOffText;

	/** Número da fonte de som enquanto ela está ligada. */
	int32 SourceId = 0;
};
