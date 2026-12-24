// Terra da Garoa

#include "Prototype/TDGPrototypeTarget.h"

#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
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
	// O Tick só fica ligado enquanto ele avança ou tomba.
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

	Head = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Head"));
	Head->SetupAttachment(Pivot);
	Head->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	WakeArea = CreateDefaultSubobject<UBoxComponent>(TEXT("WakeArea"));
	WakeArea->SetupAttachment(Collision);
	WakeArea->SetUsingAbsoluteLocation(true);
	WakeArea->SetUsingAbsoluteRotation(true);
	WakeArea->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	WakeArea->SetCollisionResponseToAllChannels(ECR_Ignore);
	WakeArea->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
}

void ATDGPrototypeTarget::BeginPlay()
{
	Super::BeginPlay();
	StartTransform = GetActorTransform();
	Health = MaxHealth;

	if (ApproachSpeed > 0.f)
	{
		WakeArea->OnComponentBeginOverlap.AddDynamic(this, &ATDGPrototypeTarget::OnWakeAreaBegin);
	}
	else
	{
		WakeArea->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}

void ATDGPrototypeTarget::SetupApproach(float Speed, const FVector& AreaCenter, const FVector& AreaExtent)
{
	ApproachSpeed = Speed;
	WakeArea->SetWorldLocation(AreaCenter);
	WakeArea->SetBoxExtent(AreaExtent);
}

void ATDGPrototypeTarget::OnWakeAreaBegin(UPrimitiveComponent*, AActor* OtherActor, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
	APawn* Pawn = Cast<APawn>(OtherActor);
	if (Pawn && CanBeTargeted())
	{
		Prey = Pawn;
		SetActorTickEnabled(true);
	}
}

float ATDGPrototypeTarget::TakeDamage(float Damage, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (!CanBeTargeted())
	{
		return 0.f;
	}
	const bool bHead = IsHeadHit(DamageEvent);
	const float Applied = Super::TakeDamage(bHead ? Damage * HeadDamageScale : Damage, DamageEvent, EventInstigator, DamageCauser);
	Health -= Applied;

	SetHighlight(1.f, bHead ? 1.f : 0.f);
	GetWorldTimerManager().SetTimer(FlashTimer, FTimerDelegate::CreateUObject(this, &ATDGPrototypeTarget::SetHighlight, 0.f, 0.f), FlashSeconds, false);

	if (bHead)
	{
		OnHeadHit.Broadcast();
	}
	if (!CanBeTargeted())
	{
		// Caído não bloqueia passagem nem tiro.
		Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		SetActorTickEnabled(true);
		OnDown.Broadcast();
	}
	return Applied;
}

void ATDGPrototypeTarget::Push(float Distance)
{
	// Só cede quem está avançando. Os parados são fixos no chão.
	if (CanBeTargeted() && Prey.IsValid() && RetreatSpeed > 0.f)
	{
		RetreatLeft = FMath::Max(RetreatLeft, Distance / RetreatSpeed);
	}
}

bool ATDGPrototypeTarget::IsHeadHit(const FDamageEvent& DamageEvent) const
{
	if (!DamageEvent.IsOfType(FPointDamageEvent::ClassID))
	{
		return false;
	}
	const FPointDamageEvent& Point = static_cast<const FPointDamageEvent&>(DamageEvent);
	return Point.HitInfo.ImpactPoint.Z - GetActorLocation().Z > NeckHeight;
}

void ATDGPrototypeTarget::Reset()
{
	Super::Reset();

	Health = MaxHealth;
	Prey = nullptr;
	RetreatLeft = 0.f;
	FallAngle = 0.f;
	Pivot->SetRelativeRotation(FRotator::ZeroRotator);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	SetActorTransform(StartTransform, false, nullptr, ETeleportType::TeleportPhysics);
	SetActorTickEnabled(false);
}

void ATDGPrototypeTarget::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (CanBeTargeted())
	{
		TickApproach(DeltaSeconds);
	}
	else
	{
		TickFall(DeltaSeconds);
	}
}

void ATDGPrototypeTarget::TickApproach(float DeltaSeconds)
{
	const APawn* Target = Prey.Get();
	if (!Target)
	{
		SetActorTickEnabled(false);
		return;
	}

	const FVector ToTarget = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	SetActorRotation(ToTarget.Rotation());

	const bool bRetreating = RetreatLeft > 0.f;
	RetreatLeft = FMath::Max(0.f, RetreatLeft - DeltaSeconds);

	// O sweep para no primeiro obstáculo. Contornar seria navegação, que é da fase do inimigo.
	FHitResult Hit;
	AddActorWorldOffset(ToTarget * (bRetreating ? -RetreatSpeed : ApproachSpeed) * DeltaSeconds, true, &Hit);
	if (!bRetreating && Hit.GetActor() == Target)
	{
		RetreatLeft = RetreatTime;
		OnTouch.Broadcast();
	}
}

void ATDGPrototypeTarget::TickFall(float DeltaSeconds)
{
	FallAngle = FMath::FInterpConstantTo(FallAngle, FallenAngle, DeltaSeconds, FallSpeed);
	Pivot->SetRelativeRotation(FRotator(FallAngle, 0.0, 0.0));
	if (FallAngle == FallenAngle)
	{
		SetActorTickEnabled(false);
	}
}

void ATDGPrototypeTarget::SetHighlight(float BodyAmount, float HeadAmount)
{
	const auto Apply = [](UStaticMeshComponent& Part, float Amount)
	{
		if (UMaterialInstanceDynamic* Material = Part.CreateDynamicMaterialInstance(0))
		{
			Material->SetScalarParameterValue(TEXT("Highlight"), Amount);
		}
	};
	Apply(*Mesh, BodyAmount);
	Apply(*Head, HeadAmount);
}
