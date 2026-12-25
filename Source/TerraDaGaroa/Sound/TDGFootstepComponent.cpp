// Terra da Garoa

#include "Sound/TDGFootstepComponent.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Sound/TDGSoundSubsystem.h"

namespace
{
	/** Passos separados por mais que isto são outra caminhada, com outro número. */
	constexpr float SameWalkSeconds = 2.f;

	/** Abaixo disto o corpo está parado. */
	constexpr float StillSpeed = 10.f;
}

UTDGFootstepComponent::UTDGFootstepComponent()
{
	// A distância percorrida só se conhece quadro a quadro.
	PrimaryComponentTick.bCanEverTick = true;

	Strides = {
		{ 100.f, 50.f, ETDGNoiseKind::SoftStep },
		{ 250.f, 75.f, ETDGNoiseKind::Step },
		{ 1000.f, 110.f, ETDGNoiseKind::RunStep },
	};
}

void UTDGFootstepComponent::Setup(const TArray<FTDGStride>& InStrides, float InBreathSeconds)
{
	Strides = InStrides;
	BreathSeconds = InBreathSeconds;
}

void UTDGFootstepComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const float Speed = static_cast<float>(GetOwner()->GetVelocity().Size2D());
	Walked += Speed * DeltaTime;
	SinceNoise += DeltaTime;

	const FTDGStride* Stride = Strides.FindByPredicate([Speed](const FTDGStride& Candidate) { return Speed <= Candidate.MaxSpeed; });
	if (!Stride && !Strides.IsEmpty())
	{
		Stride = &Strides.Last();
	}

	if (Stride && Walked >= Stride->Length)
	{
		Walked = 0.f;
		MakeNoise(Stride->Kind);
	}
	else if (Speed < StillSpeed && BreathSeconds > 0.f && SinceNoise >= BreathSeconds)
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
