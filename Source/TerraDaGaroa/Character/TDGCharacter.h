// Terra da Garoa

#pragma once

#include "GameFramework/Character.h"
#include "TDGCharacter.generated.h"

class UTDGInteractionComponent;
class UTDGLocomotionComponent;

/**
 * Corpo do jogador. Só reúne componentes: cada comportamento vive no seu.
 * Não tem câmera, porque a visão pertence ao jogador e não ao corpo.
 */
UCLASS()
class ATDGCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ATDGCharacter();

	UTDGLocomotionComponent* GetLocomotion() const { return Locomotion; }
	UTDGInteractionComponent* GetInteraction() const { return Interaction; }

	virtual void PossessedBy(AController* NewController) override;
	virtual void UnPossessed() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UTDGLocomotionComponent> Locomotion;

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UTDGInteractionComponent> Interaction;
};
