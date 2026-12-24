// Terra da Garoa

#include "Prototype/TDGPrototypeCharacter.h"

#include "Combat/TDGCombatComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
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
	GetCapsuleComponent()->InitCapsuleSize(32.f, 88.f);

	// Só a cápsula colide. As malhas são apenas visuais.
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(GetCapsuleComponent());
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	FrontMarker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FrontMarker"));
	FrontMarker->SetupAttachment(GetCapsuleComponent());
	FrontMarker->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Weapon = CreateEffectMesh(TEXT("Weapon"));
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
