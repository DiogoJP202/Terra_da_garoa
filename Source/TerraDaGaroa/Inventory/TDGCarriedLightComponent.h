// Terra da Garoa

#pragma once

#include "Components/SpotLightComponent.h"
#include "TDGCarriedLightComponent.generated.h"

class UTDGItemDefinition;

/** A luz de um item: acende enquanto ele está na mão. É o que dá sentido a equipar a lanterna. */
UCLASS(ClassGroup = (TDG), meta = (BlueprintSpawnableComponent))
class UTDGCarriedLightComponent : public USpotLightComponent
{
	GENERATED_BODY()

public:
	UTDGCarriedLightComponent();

	/** O item que acende. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	TObjectPtr<UTDGItemDefinition> Item;

protected:
	virtual void BeginPlay() override;

private:
	void Follow();
};
