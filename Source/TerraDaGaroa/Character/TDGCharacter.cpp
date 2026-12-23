// Terra da Garoa

#include "Character/TDGCharacter.h"

#include "Character/TDGLocomotionComponent.h"
#include "GameFramework/Controller.h"

ATDGCharacter::ATDGCharacter()
{
	Locomotion = CreateDefaultSubobject<UTDGLocomotionComponent>(TEXT("Locomotion"));

	// Quem decide para onde o corpo olha é o Locomotion, não a rotação de controle.
	bUseControllerRotationYaw = false;
}

void ATDGCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	// Ordem do quadro: controller lê o input, Locomotion interpreta, CharacterMovement move.
	Locomotion->AddTickPrerequisiteActor(NewController);
}

void ATDGCharacter::UnPossessed()
{
	Locomotion->RemoveTickPrerequisiteActor(GetController());
	Locomotion->SetMoveInput(FVector2D::ZeroVector, 0.f);

	Super::UnPossessed();
}
