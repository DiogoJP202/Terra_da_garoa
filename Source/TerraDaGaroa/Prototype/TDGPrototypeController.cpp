// Terra da Garoa

#include "Prototype/TDGPrototypeController.h"

#include "Character/TDGCharacter.h"
#include "Character/TDGLocomotionComponent.h"
#include "EnhancedInputComponent.h"

void ATDGPrototypeController::SetupInputComponent()
{
	Super::SetupInputComponent();

	UEnhancedInputComponent* Input = CastChecked<UEnhancedInputComponent>(InputComponent);
	Input->BindAction(SetupAAction, ETriggerEvent::Started, this, &ATDGPrototypeController::SetSetup, ETDGPrototypeSetup::A);
	Input->BindAction(SetupBAction, ETriggerEvent::Started, this, &ATDGPrototypeController::SetSetup, ETDGPrototypeSetup::B);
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
	if (const ATDGCharacter* Body = GetPawn<ATDGCharacter>())
	{
		Body->GetLocomotion()->SetScheme(Setup == ETDGPrototypeSetup::A ? ETDGMovementScheme::Tank : ETDGMovementScheme::CameraRelative);
	}
}
