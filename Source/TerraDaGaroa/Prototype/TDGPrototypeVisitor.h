// Terra da Garoa

#pragma once

#include "Prototype/TDGPrototypeCharacter.h"
#include "TDGPrototypeVisitor.generated.h"

class UTDGEarComponent;

/** Personagem do mapa da criatura: o mesmo dos outros protótipos, com um ouvido. */
UCLASS()
class ATDGPrototypeVisitor : public ATDGPrototypeCharacter
{
	GENERATED_BODY()

public:
	ATDGPrototypeVisitor();

private:
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UTDGEarComponent> Ear;
};
