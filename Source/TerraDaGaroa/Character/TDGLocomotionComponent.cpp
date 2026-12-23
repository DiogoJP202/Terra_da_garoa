// Terra da Garoa

#include "Character/TDGLocomotionComponent.h"

#include "Character/TDGLocomotionConfig.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

UTDGLocomotionComponent::UTDGLocomotionComponent()
{
	// O giro do tanque é contínuo, então este é um dos poucos casos de Tick.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UTDGLocomotionComponent::BeginPlay()
{
	Super::BeginPlay();

	Character = CastChecked<ACharacter>(GetOwner());

	// O CharacterMovement consome o input acumulado no quadro. Sem esta ordem,
	// metade dos quadros usaria o input do quadro anterior.
	Character->GetCharacterMovement()->AddTickPrerequisiteComponent(this);

	ApplyConfig();
}

void UTDGLocomotionComponent::SetMoveInput(const FVector2D& Input, float InViewYaw)
{
	MoveInput = Input;
	ViewYaw = InViewYaw;
}

void UTDGLocomotionComponent::SetScheme(ETDGMovementScheme InScheme)
{
	Scheme = InScheme;
	CutLatch.Reset();
	ApplyConfig();
}

void UTDGLocomotionComponent::HandleCameraCut(float PreviousYaw)
{
	// No tanque a direção é a do corpo, e o corte não a afeta.
	if (Scheme == ETDGMovementScheme::CameraRelative)
	{
		CutLatch.Engage(PreviousYaw, MoveInput);
	}
}

void UTDGLocomotionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const UTDGLocomotionConfig& Settings = GetConfig();
	const bool bTank = Scheme == ETDGMovementScheme::Tank;
	const bool bTankBackward = bTank && MoveInput.Y < 0.0;

	// Correr de costas não existe: para trás vale sempre a velocidade de caminhada.
	Character->GetCharacterMovement()->MaxWalkSpeed = bRunning && !bTankBackward ? Settings.RunSpeed : Settings.WalkSpeed;

	if (bTank)
	{
		Character->AddActorWorldRotation(FRotator(0.0, MoveInput.X * Settings.TankTurnRate * DeltaTime, 0.0));
		Character->AddMovementInput(Character->GetActorForwardVector(), MoveInput.Y * (bTankBackward ? Settings.TankBackwardScale : 1.f));
	}
	else
	{
		const float Yaw = CutLatch.Resolve(MoveInput, ViewYaw, Settings.CutReleaseAngle);
		Character->AddMovementInput(TDGMovementRules::ToWorldDirection(MoveInput, Yaw));
	}
}

const UTDGLocomotionConfig& UTDGLocomotionComponent::GetConfig() const
{
	return Config ? *Config : *GetDefault<UTDGLocomotionConfig>();
}

void UTDGLocomotionComponent::ApplyConfig()
{
	if (!Character)
	{
		return; // Antes do BeginPlay. Ele chama esta função de novo.
	}

	const UTDGLocomotionConfig& Settings = GetConfig();
	UCharacterMovementComponent* Movement = Character->GetCharacterMovement();
	Movement->MaxAcceleration = Settings.Acceleration;
	Movement->BrakingDecelerationWalking = Settings.BrakingDeceleration;
	Movement->RotationRate = FRotator(0.0, Settings.TurnRate, 0.0);

	// No tanque quem gira o corpo é este componente. As duas rotações ao mesmo
	// tempo brigariam entre si.
	Movement->bOrientRotationToMovement = Scheme == ETDGMovementScheme::CameraRelative;
}
