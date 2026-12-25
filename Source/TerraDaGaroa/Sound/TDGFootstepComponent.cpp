// Terra da Garoa

#include "Sound/TDGFootstepComponent.h"

#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Sound/TDGSoundSubsystem.h"

namespace
{
	/** Passos separados por mais que isto são outra caminhada, com outro número. */
	constexpr float SameWalkSeconds = 2.f;

	/** Abaixo disto o corpo está parado. */
	constexpr float StillSpeed = 10.f;

	/** Girando mais rápido que isto, em graus por segundo, os pés precisam se mexer. */
	constexpr float TurningSpeed = 20.f;
}

UTDGFootstepComponent::UTDGFootstepComponent()
{
	// A distância percorrida só se conhece quadro a quadro.
	PrimaryComponentTick.bCanEverTick = true;

	Strides = {
		{ 80.f, 50.f, 100.f, ETDGNoiseKind::SoftStep },
		{ 170.f, 75.f, 250.f, ETDGNoiseKind::Step },
		{ 360.f, 110.f, 1000.f, ETDGNoiseKind::RunStep },
	};
}

void UTDGFootstepComponent::Setup(const TArray<FTDGStride>& InStrides, float InBreathSeconds)
{
	Strides = InStrides;
	BreathSeconds = InBreathSeconds;
}

void UTDGFootstepComponent::BeginPlay()
{
	Super::BeginPlay();
	LastYaw = static_cast<float>(GetOwner()->GetActorRotation().Yaw);

	// Movimento, depois passo, depois animação. Em outra ordem, o pé mostraria a distância do quadro anterior.
	if (const ACharacter* Body = Cast<ACharacter>(GetOwner()))
	{
		AddTickPrerequisiteComponent(Body->GetCharacterMovement());
		Body->GetMesh()->AddTickPrerequisiteComponent(this);
	}
}

float UTDGFootstepComponent::FindLength(float Speed) const
{
	FVector2f Slower = FVector2f::ZeroVector;
	for (const FTDGStride& Stride : Strides)
	{
		const FVector2f Faster(Stride.Speed, Stride.Length);
		if (Speed <= Faster.X)
		{
			return FMath::GetMappedRangeValueClamped(FVector2f(Slower.X, Faster.X), FVector2f(Slower.Y, Faster.Y), Speed);
		}
		Slower = Faster;
	}
	return Slower.Y;
}

ETDGNoiseKind UTDGFootstepComponent::FindKind(float Speed) const
{
	const FTDGStride* Stride = Strides.FindByPredicate([Speed](const FTDGStride& Candidate) { return Speed <= Candidate.MaxSpeed; });
	return Stride ? Stride->Kind : Strides.Last().Kind;
}

void UTDGFootstepComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const FVector Velocity = GetOwner()->GetVelocity();
	const float Speed = static_cast<float>(Velocity.Size2D());
	const float Yaw = static_cast<float>(GetOwner()->GetActorRotation().Yaw);
	const float Turned = FMath::FindDeltaAngleDegrees(LastYaw, Yaw);
	LastYaw = Yaw;
	SinceNoise += DeltaTime;

	const bool bWalking = Speed >= StillSpeed && !Strides.IsEmpty();
	bStepping = bWalking || FMath::Abs(Turned) > TurningSpeed * DeltaTime;
	StepLength = bWalking ? FindLength(Speed) : 0.f;

	if (bWalking)
	{
		const bool bBackwards = FVector::DotProduct(Velocity, GetOwner()->GetActorForwardVector()) < 0.0;
		if (Cycle.Walk((bBackwards ? -Speed : Speed) * DeltaTime, StepLength))
		{
			MakeNoise(FindKind(Speed));
		}
		return;
	}

	Cycle.Turn(Turned);
	if (BreathSeconds > 0.f && SinceNoise >= BreathSeconds)
	{
		MakeNoise(ETDGNoiseKind::Breath);
	}
}

void UTDGFootstepComponent::MakeNoise(ETDGNoiseKind Kind)
{
	const int32 Previous = SinceNoise < SameWalkSeconds ? OriginId : 0;
	OriginId = GetWorld()->GetSubsystem<UTDGSoundSubsystem>()->MakeNoise(Kind, GetOwner()->GetActorLocation(), GetOwner(), Previous);
	SinceNoise = 0.f;
}
