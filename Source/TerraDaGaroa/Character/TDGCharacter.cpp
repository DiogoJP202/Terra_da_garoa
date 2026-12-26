// Terra da Garoa

#include "Character/TDGCharacter.h"

#include "Character/TDGLocomotionComponent.h"
#include "Combat/TDGCombatComponent.h"
#include "Components/CapsuleComponent.h"
#include "Documents/TDGDocumentsComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "Health/TDGHealthComponent.h"
#include "Interaction/TDGInteractionComponent.h"
#include "Inventory/TDGInventoryComponent.h"

ATDGCharacter::ATDGCharacter()
{
	Locomotion = CreateDefaultSubobject<UTDGLocomotionComponent>(TEXT("Locomotion"));

	Interaction = CreateDefaultSubobject<UTDGInteractionComponent>(TEXT("Interaction"));
	Interaction->SetupAttachment(GetCapsuleComponent());

	Combat = CreateDefaultSubobject<UTDGCombatComponent>(TEXT("Combat"));
	Inventory = CreateDefaultSubobject<UTDGInventoryComponent>(TEXT("Inventory"));
	Documents = CreateDefaultSubobject<UTDGDocumentsComponent>(TEXT("Documents"));
	Health = CreateDefaultSubobject<UTDGHealthComponent>(TEXT("Health"));

	// Quem decide para onde o corpo olha é o Locomotion, não a rotação de controle.
	bUseControllerRotationYaw = false;
}

void ATDGCharacter::BeginPlay()
{
	Super::BeginPlay();
	Health->OnIncapacitated.AddDynamic(this, &ATDGCharacter::HandleIncapacitated);
}

void ATDGCharacter::HandleIncapacitated(bool bIncapacitated)
{
	ReleaseControls();
	if (bIncapacitated)
	{
		GetCharacterMovement()->StopMovementImmediately(); // Sem isto, a velocidade ficaria a de antes, e ele andaria no lugar.
		GetCharacterMovement()->DisableMovement();
	}
	else
	{
		GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	}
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
	Locomotion->RemoveTickPrerequisiteActor(GetController());
	ReleaseControls();

	Super::UnPossessed();
}

void ATDGCharacter::ReleaseControls()
{
	Combat->SetAiming(false);
	Locomotion->SetMoveInput(FVector2D::ZeroVector, 0.f);
	Locomotion->SetRunning(false);
	Locomotion->SetSoftStep(false);
}
