// Terra da Garoa

#pragma once

#include "Prototype/TDGPrototypeCharacter.h"
#include "TDGPrototypeVisitor.generated.h"

class UTDGEarComponent;
class UTDGFootstepComponent;

/** Personagem do mapa da criatura: o mesmo dos outros protótipos, com passos que fazem ruído e um ouvido. */
UCLASS()
class ATDGPrototypeVisitor : public ATDGPrototypeCharacter
{
	GENERATED_BODY()

public:
	ATDGPrototypeVisitor();

private:
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UTDGFootstepComponent> Footsteps;

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UTDGEarComponent> Ear;
};
