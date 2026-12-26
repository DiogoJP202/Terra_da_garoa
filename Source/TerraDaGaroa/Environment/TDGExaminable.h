// Terra da Garoa

#pragma once

#include "Interaction/TDGInteractableActor.h"
#include "TDGExaminable.generated.h"

class UTDGObjectDefinition;

/** Um objeto do cenário que se olha de perto e não se leva. */
UCLASS()
class ATDGExaminable : public ATDGInteractableActor
{
	GENERATED_BODY()

public:
	virtual bool CanInteract() const override { return Object != nullptr; }
	virtual FText GetInteractionText() const override;
	virtual FTDGInteractionResult Interact(AActor* Interactor) override;
	virtual void OnConstruction(const FTransform& Transform) override;

private:
	UPROPERTY(EditAnywhere, Category = "TDG")
	TObjectPtr<UTDGObjectDefinition> Object;
};
