// Terra da Garoa

#pragma once

#include "Interaction/TDGInteractableActor.h"
#include "TDGPrototypeSwitch.generated.h"

class ALight;

DECLARE_MULTICAST_DELEGATE_OneParam(FTDGOnSwitchToggled, bool /*bIsOn*/);

/** Interruptor do protótipo: liga e desliga luzes do mapa. */
UCLASS()
class ATDGPrototypeSwitch : public ATDGInteractableActor
{
	GENERATED_BODY()

public:
	ATDGPrototypeSwitch();

	bool IsOn() const { return bOn; }

	FTDGOnSwitchToggled OnToggled;

protected:
	virtual FTDGInteractionResult HandleInteraction(AActor* Interactor) override;

private:
	UPROPERTY(EditInstanceOnly, Category = "TDG")
	TArray<TObjectPtr<ALight>> Lights;

	UPROPERTY(EditAnywhere, Category = "TDG")
	bool bOn = true;
};
