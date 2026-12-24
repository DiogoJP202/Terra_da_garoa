// Terra da Garoa

#include "Prototype/TDGPrototypeTarget.h"

#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"

namespace
{
	constexpr float HalfHeight = 85.f;
	constexpr float FlashSeconds = 0.12f;
	constexpr float FallenAngle = 84.f;
	constexpr float FallSpeed = 320.f;
}

ATDGPrototypeTarget::ATDGPrototypeTarget()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	// WorldDynamic, como as portas. Se fosse Pawn, acionaria as zonas de câmera e
	// seguraria as portas abertas.
	Collision = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Collision"));
	Collision->InitCapsuleSize(28.f, HalfHeight);
	Collision->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	SetRootComponent(Collision);

	Pivot = CreateDefaultSubobject<USceneComponent>(TEXT("Pivot"));
	Pivot->SetupAttachment(Collision);
	Pivot->SetRelativeLocation(FVector(0.0, 0.0, -HalfHeight));

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Pivot);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ATDGPrototypeTarget::BeginPlay()
{
	Super::BeginPlay();
	StartTransform = GetActorTransform();
	Health = MaxHealth;
}

float ATDGPrototypeTarget::TakeDamage(float Damage, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (!CanBeTargeted())
	{
		return 0.f;
	}
	const float Applied = Super::TakeDamage(Damage, DamageEvent, EventInstigator, DamageCauser);
	Health -= Applied;

	SetHighlight(1.f);
	GetWorldTimerManager().SetTimer(FlashTimer, FTimerDelegate::CreateUObject(this, &ATDGPrototypeTarget::SetHighlight, 0.f), FlashSeconds, false);

	if (!CanBeTargeted())
	{
		// Caído não bloqueia passagem nem tiro.
		Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		SetActorTickEnabled(true);
		OnDown.Broadcast();
	}
	return Applied;
}

void ATDGPrototypeTarget::Reset()
{
	Super::Reset();

	Health = MaxHealth;
	FallAngle = 0.f;
	Pivot->SetRelativeRotation(FRotator::ZeroRotator);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	SetActorTransform(StartTransform, false, nullptr, ETeleportType::TeleportPhysics);
	SetActorTickEnabled(false);
}

void ATDGPrototypeTarget::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	FallAngle = FMath::FInterpConstantTo(FallAngle, FallenAngle, DeltaSeconds, FallSpeed);
	Pivot->SetRelativeRotation(FRotator(FallAngle, 0.0, 0.0));
	if (FallAngle == FallenAngle)
	{
		SetActorTickEnabled(false);
	}
}

void ATDGPrototypeTarget::SetHighlight(float Amount)
{
	if (UMaterialInstanceDynamic* Material = Mesh->CreateDynamicMaterialInstance(0))
	{
		Material->SetScalarParameterValue(TEXT("Highlight"), Amount);
	}
}
