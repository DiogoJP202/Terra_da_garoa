// Terra da Garoa

#pragma once

#include "Character/TDGCharacter.h"
#include "TDGPrototypeCharacter.generated.h"

class UStaticMeshComponent;

/** Personagem provisório: um corpo simples com a frente marcada, para ler a orientação sem animação. */
UCLASS()
class ATDGPrototypeCharacter : public ATDGCharacter
{
	GENERATED_BODY()

public:
	ATDGPrototypeCharacter();

private:
	/** Malhas e materiais são definidos no Blueprint. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TDG", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TDG", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> FrontMarker;
};
