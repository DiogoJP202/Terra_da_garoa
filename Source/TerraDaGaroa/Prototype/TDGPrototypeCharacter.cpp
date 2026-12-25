// Terra da Garoa

#include "Prototype/TDGPrototypeCharacter.h"

#include "Combat/TDGCombatComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Sound/TDGFootstepComponent.h"
#include "TimerManager.h"

namespace
{
	constexpr float BladeSeconds = 0.15f;
	constexpr float TracerSeconds = 0.08f;
	constexpr double TracerThickness = 0.03;

	/** O rastro começa à frente do corpo, para não cobri-lo. */
	constexpr double TracerGap = 45.0;
}

ATDGPrototypeCharacter::ATDGPrototypeCharacter()
{
	constexpr float HalfHeight = 88.f;
	GetCapsuleComponent()->InitCapsuleSize(32.f, HalfHeight);

	// O corpo tem a origem no chão, entre os pés, e a frente em +Y, como o manequim da Unreal.
	// Ele é só visual: quem colide é a cápsula.
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.0, 0.0, -HalfHeight), FRotator(0.0, -90.0, 0.0));
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Footsteps = CreateDefaultSubobject<UTDGFootstepComponent>(TEXT("Footsteps"));

	Weapon = CreateEffectMesh(TEXT("Weapon"));
	Weapon->SetupAttachment(GetMesh(), TEXT("hand_r"));
	Blade = CreateEffectMesh(TEXT("Blade"));
	Tracer = CreateEffectMesh(TEXT("Tracer"));

	// O rastro é uma linha no mundo. Preso ao corpo, giraria junto com ele.
	Tracer->SetUsingAbsoluteLocation(true);
	Tracer->SetUsingAbsoluteRotation(true);
	Tracer->SetUsingAbsoluteScale(true);
}

UStaticMeshComponent* ATDGPrototypeCharacter::CreateEffectMesh(FName Name)
{
	UStaticMeshComponent* Effect = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Effect->SetupAttachment(GetCapsuleComponent());
	Effect->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Effect->SetCastShadow(false);
	Effect->SetVisibility(false);
	return Effect;
}

void ATDGPrototypeCharacter::BeginPlay()
{
	Super::BeginPlay();
	GetCombat()->OnAimChanged.AddUObject(this, &ATDGPrototypeCharacter::HandleAimChanged);
	GetCombat()->OnAttack.AddUObject(this, &ATDGPrototypeCharacter::HandleAttack);
}

int32 ATDGPrototypeCharacter::FindBody() const
{
	return Bodies.IndexOfByPredicate([this](const FTDGPrototypeBody& Candidate) { return Candidate.Mesh == GetMesh()->GetSkeletalMeshAsset(); });
}

FText ATDGPrototypeCharacter::GetBodyName() const
{
	const int32 Current = FindBody();
	return Bodies.IsValidIndex(Current) ? Bodies[Current].DisplayName : FText::GetEmpty();
}

void ATDGPrototypeCharacter::NextBody()
{
	if (Bodies.Num() > 0)
	{
		GetMesh()->SetSkeletalMesh(Bodies[(FindBody() + 1) % Bodies.Num()].Mesh, false);
	}
}

void ATDGPrototypeCharacter::HandleAimChanged(bool bAiming)
{
	Weapon->SetVisibility(bAiming);
}

void ATDGPrototypeCharacter::HandleAttack(const FTDGAttackResult& Result)
{
	const auto Flash = [this](UStaticMeshComponent* Effect, FTimerHandle& Timer, float Seconds)
	{
		Effect->SetVisibility(true);
		GetWorldTimerManager().SetTimer(Timer, FTimerDelegate::CreateWeakLambda(Effect, [Effect]() { Effect->SetVisibility(false); }), Seconds, false);
	};

	if (!Result.bAimed)
	{
		Flash(Blade, BladeTimer, BladeSeconds);
		return;
	}

	const FVector Path = Result.End - Result.Start;
	const double Length = Path.Size() - TracerGap;
	if (Length > 0.0)
	{
		const FVector Direction = Path.GetSafeNormal();
		Tracer->SetWorldLocationAndRotation(Result.End - Direction * Length * 0.5, Direction.Rotation());
		Tracer->SetWorldScale3D(FVector(Length / 100.0, TracerThickness, TracerThickness));
		Flash(Tracer, TracerTimer, TracerSeconds);
	}
}
