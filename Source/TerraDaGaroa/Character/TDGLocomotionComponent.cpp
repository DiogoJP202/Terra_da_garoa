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

void UTDGLocomotionComponent::SetAimStance(bool bInAimStance)
{
	bAimStance = bInAimStance;
	FacingYaw.Reset();
}

FVector UTDGLocomotionComponent::GetWantedDirection() const
{
	return Scheme == ETDGMovementScheme::Tank
		? GetOwner()->GetActorRightVector() * MoveInput.X
		: TDGMovementRules::ToWorldDirection(MoveInput, ViewYaw);
}

void UTDGLocomotionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const UTDGLocomotionConfig& Settings = GetConfig();
	const bool bTank = Scheme == ETDGMovementScheme::Tank;

	// Resolvido também na postura de mira, para a trava do corte soltar quando deve.
	const float MoveYaw = bTank ? 0.f : CutLatch.Resolve(MoveInput, ViewYaw, Settings.CutReleaseAngle);
	if (bAimStance)
	{
		TickAimStance(MoveYaw, DeltaTime);
		return;
	}

	// Correr de costas não existe: para trás vale no máximo a velocidade de caminhada.
	const bool bTankBackward = bTank && MoveInput.Y < 0.0;
	float Speed = Settings.WalkSpeed;
	if (GetGait() == ETDGGait::Soft)
	{
		Speed = Settings.SoftSpeed;
	}
	else if (GetGait() == ETDGGait::Run && !bTankBackward)
	{
		Speed = Settings.RunSpeed;
	}
	Character->GetCharacterMovement()->MaxWalkSpeed = Speed;

	if (bTank)
	{
		Character->AddActorWorldRotation(FRotator(0.0, MoveInput.X * Settings.TankTurnRate * DeltaTime, 0.0));
		Character->AddMovementInput(Character->GetActorForwardVector(), MoveInput.Y * (bTankBackward ? Settings.TankBackwardScale : 1.f));
	}
	else
	{
		Character->AddMovementInput(TDGMovementRules::ToWorldDirection(MoveInput, MoveYaw));
	}
}

void UTDGLocomotionComponent::TickAimStance(float MoveYaw, float DeltaTime)
{
	if (FacingYaw.IsSet())
	{
		TurnTowards(FacingYaw.GetValue(), GetConfig().TurnRate, DeltaTime);
	}
	else if (Scheme == ETDGMovementScheme::Tank)
	{
		Character->AddActorWorldRotation(FRotator(0.0, MoveInput.X * GetConfig().AimTurnRate * DeltaTime, 0.0));
	}
	else if (!MoveInput.IsNearlyZero())
	{
		TurnTowards(TDGMovementRules::ToWorldDirection(MoveInput, MoveYaw).Rotation().Yaw, GetConfig().AimTurnRate, DeltaTime);
	}
}

void UTDGLocomotionComponent::TurnTowards(float Yaw, float DegreesPerSecond, float DeltaTime)
{
	const FRotator Current(0.0, Character->GetActorRotation().Yaw, 0.0);
	Character->SetActorRotation(FMath::RInterpConstantTo(Current, FRotator(0.0, Yaw, 0.0), DeltaTime, DegreesPerSecond));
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
