// Terra da Garoa

#include "Player/TDGPlayerController.h"

#include "Camera/TDGCameraDirectorComponent.h"
#include "Character/TDGCharacter.h"
#include "Character/TDGLocomotionComponent.h"
#include "Combat/TDGCombatComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputActionValue.h"
#include "Interaction/TDGInteractionComponent.h"
#include "TerraDaGaroa.h"

ATDGPlayerController::ATDGPlayerController()
{
	CameraDirector = CreateDefaultSubobject<UTDGCameraDirectorComponent>(TEXT("CameraDirector"));

	// Por padrão a Unreal devolve a visão ao personagem sempre que ele é assumido.
	// Aqui quem escolhe a visão é o diretor.
	bAutoManageActiveCameraTarget = false;
}

void ATDGPlayerController::BeginPlay()
{
	Super::BeginPlay();

	CameraDirector->OnCameraCut.AddUObject(this, &ATDGPlayerController::HandleCameraCut);

	UEnhancedInputLocalPlayerSubsystem* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (Input && InputMapping)
	{
		Input->AddMappingContext(InputMapping, 0);
	}
}

void ATDGPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (!InputMapping || !MoveAction || !RunAction || !LookAction || !InteractAction || !AimAction || !AttackAction)
	{
		UE_LOG(LogTDG, Error, TEXT("%s está sem assets de input. Use o Blueprint derivado, não a classe C++."), *GetName());
		return;
	}

	// Triggered repete a cada quadro com a tecla pressionada. Completed avisa uma
	// vez, com valor zero, quando ela é solta.
	UEnhancedInputComponent* Input = CastChecked<UEnhancedInputComponent>(InputComponent);
	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ATDGPlayerController::HandleMove);
	Input->BindAction(MoveAction, ETriggerEvent::Completed, this, &ATDGPlayerController::HandleMove);
	Input->BindAction(RunAction, ETriggerEvent::Started, this, &ATDGPlayerController::HandleRun);
	Input->BindAction(RunAction, ETriggerEvent::Completed, this, &ATDGPlayerController::HandleRun);
	Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &ATDGPlayerController::HandleLook);
	Input->BindAction(InteractAction, ETriggerEvent::Started, this, &ATDGPlayerController::HandleInteract);
	Input->BindAction(AimAction, ETriggerEvent::Started, this, &ATDGPlayerController::HandleAim);
	Input->BindAction(AimAction, ETriggerEvent::Completed, this, &ATDGPlayerController::HandleAim);
	Input->BindAction(AttackAction, ETriggerEvent::Started, this, &ATDGPlayerController::HandleAttack);
}

void ATDGPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime); // Lê o input deste quadro.

	const ATDGCharacter* Body = GetPawn<ATDGCharacter>();
	if (Body && Body->GetCombat()->IsAiming() && CameraDirector->GetMode() == ETDGCameraMode::ThirdPerson)
	{
		Body->GetCombat()->SetAimPoint(CameraDirector->GetAimPoint());
	}
}

void ATDGPlayerController::SetAiming(bool bAiming)
{
	const ATDGCharacter* Body = GetPawn<ATDGCharacter>();
	if (!Body)
	{
		return;
	}
	Body->GetCombat()->SetAimMode(CameraDirector->GetMode() == ETDGCameraMode::ThirdPerson ? ETDGAimMode::FreePoint : ETDGAimMode::LockOn);
	Body->GetCombat()->SetAiming(bAiming);
	CameraDirector->SetAiming(bAiming);
}

void ATDGPlayerController::HandleMove(const FInputActionValue& Value)
{
	if (const ATDGCharacter* Body = GetPawn<ATDGCharacter>())
	{
		Body->GetLocomotion()->SetMoveInput(Value.Get<FVector2D>(), CameraDirector->GetViewYaw());
	}
}

void ATDGPlayerController::HandleRun(const FInputActionValue& Value)
{
	if (const ATDGCharacter* Body = GetPawn<ATDGCharacter>())
	{
		Body->GetLocomotion()->SetRunning(Value.Get<bool>());
	}
}

void ATDGPlayerController::HandleLook(const FInputActionValue& Value)
{
	// Com câmera fixa não há o que girar.
	if (CameraDirector->GetMode() == ETDGCameraMode::ThirdPerson)
	{
		const ATDGCharacter* Body = GetPawn<ATDGCharacter>();
		const float Scale = Body && Body->GetCombat()->IsAiming() ? AimLookScale : 1.f;
		const FVector2D Look = Value.Get<FVector2D>() * LookSensitivity * Scale;
		AddYawInput(Look.X);
		AddPitchInput(-Look.Y);
	}
}

void ATDGPlayerController::HandleInteract()
{
	if (const ATDGCharacter* Body = GetPawn<ATDGCharacter>())
	{
		Body->GetInteraction()->TryInteract();
	}
}

void ATDGPlayerController::HandleAim(const FInputActionValue& Value)
{
	SetAiming(Value.Get<bool>());
}

void ATDGPlayerController::HandleAttack()
{
	if (const ATDGCharacter* Body = GetPawn<ATDGCharacter>())
	{
		Body->GetCombat()->Attack();
	}
}

void ATDGPlayerController::HandleCameraCut(float PreviousYaw, float NewYaw)
{
	if (const ATDGCharacter* Body = GetPawn<ATDGCharacter>())
	{
		Body->GetLocomotion()->HandleCameraCut(PreviousYaw);
	}
}
