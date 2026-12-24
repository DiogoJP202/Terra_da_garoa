// Terra da Garoa

#include "Character/TDGCharacter.h"

#include "Character/TDGLocomotionComponent.h"
#include "Combat/TDGCombatComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Controller.h"
#include "Interaction/TDGInteractionComponent.h"

ATDGCharacter::ATDGCharacter()
{
	Locomotion = CreateDefaultSubobject<UTDGLocomotionComponent>(TEXT("Locomotion"));

	Interaction = CreateDefaultSubobject<UTDGInteractionComponent>(TEXT("Interaction"));
	Interaction->SetupAttachment(GetCapsuleComponent());

	Combat = CreateDefaultSubobject<UTDGCombatComponent>(TEXT("Combat"));

	// Quem decide para onde o corpo olha é o Locomotion, não a rotação de controle.
	bUseControllerRotationYaw = false;

	// A câmera de terceira pessoa é outro ator. Sem isto, o braço dela colidiria com
	// o próprio corpo que está seguindo.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
}

void ATDGCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	// Ordem do quadro: controller lê o input, Combat e Locomotion interpretam, CharacterMovement move.
	Combat->AddTickPrerequisiteActor(NewController);
	Locomotion->AddTickPrerequisiteActor(NewController);
}

void ATDGCharacter::UnPossessed()
{
	Combat->RemoveTickPrerequisiteActor(GetController());
	Combat->SetAiming(false);
	Locomotion->RemoveTickPrerequisiteActor(GetController());
	Locomotion->SetMoveInput(FVector2D::ZeroVector, 0.f);

	Super::UnPossessed();
}
