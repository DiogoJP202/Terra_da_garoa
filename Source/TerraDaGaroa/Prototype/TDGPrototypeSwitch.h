// Terra da Garoa

#pragma once

#include "Prototype/TDGPrototypeInteractable.h"
#include "TDGPrototypeSwitch.generated.h"

class ALight;

DECLARE_MULTICAST_DELEGATE_OneParam(FTDGOnSwitchToggled, bool /*bIsOn*/);

/** Interruptor do protótipo: liga e desliga luzes do mapa. */
UCLASS()
class ATDGPrototypeSwitch : public ATDGPrototypeInteractable
{
	GENERATED_BODY()

public:
	ATDGPrototypeSwitch();

	virtual void Interact(AActor* Interactor) override;

	bool IsOn() const { return bOn; }

	FTDGOnSwitchToggled OnToggled;

private:
	UPROPERTY(EditInstanceOnly, Category = "TDG")
	TArray<TObjectPtr<ALight>> Lights;

	UPROPERTY(EditAnywhere, Category = "TDG")
	bool bOn = true;
};
