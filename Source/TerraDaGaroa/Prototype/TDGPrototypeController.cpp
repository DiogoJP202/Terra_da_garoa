// Terra da Garoa

#include "Prototype/TDGPrototypeController.h"

#include "Camera/TDGCameraDirectorComponent.h"
#include "Character/TDGCharacter.h"
#include "Character/TDGLocomotionComponent.h"
#include "EnhancedInputComponent.h"

void ATDGPrototypeController::SetupInputComponent()
{
	Super::SetupInputComponent();

	UEnhancedInputComponent* Input = CastChecked<UEnhancedInputComponent>(InputComponent);
	Input->BindAction(SetupAAction, ETriggerEvent::Started, this, &ATDGPrototypeController::SetSetup, ETDGPrototypeSetup::A);
	Input->BindAction(SetupBAction, ETriggerEvent::Started, this, &ATDGPrototypeController::SetSetup, ETDGPrototypeSetup::B);
	Input->BindAction(SetupCAction, ETriggerEvent::Started, this, &ATDGPrototypeController::SetSetup, ETDGPrototypeSetup::C);
}

void ATDGPrototypeController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	ApplySetup();
}

void ATDGPrototypeController::SetSetup(ETDGPrototypeSetup InSetup)
{
	Setup = InSetup;
	ApplySetup();
}

void ATDGPrototypeController::ApplySetup()
{
	// As três opções são combinações de duas escolhas independentes. Nenhuma tem
	// código próprio de movimento ou de câmera.
	GetCameraDirector()->SetMode(Setup == ETDGPrototypeSetup::C ? ETDGCameraMode::ThirdPerson : ETDGCameraMode::FixedZones);
	if (const ATDGCharacter* Body = GetPawn<ATDGCharacter>())
	{
		Body->GetLocomotion()->SetScheme(Setup == ETDGPrototypeSetup::A ? ETDGMovementScheme::Tank : ETDGMovementScheme::CameraRelative);
	}
}
