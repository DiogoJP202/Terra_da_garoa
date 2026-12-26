// Terra da Garoa

#include "Enemy/TDGEnemy.h"

#include "Components/CapsuleComponent.h"
#include "Enemy/TDGEnemyController.h"
#include "Enemy/TDGEnemyProfile.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Sound/TDGFootstepComponent.h"
#include "Sound/TDGPortalComponent.h"
#include "Sound/TDGRoomVolume.h"
#include "Sound/TDGSoundSubsystem.h"

ATDGEnemy::ATDGEnemy()
{
	// Mais fina que o raio da navegação (32 cm), para não raspar no batente das portas.
	GetCapsuleComponent()->InitCapsuleSize(30.f, 88.f);

	AIControllerClass = ATDGEnemyController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	// O controller diz para onde olhar: o caminho, ao andar, e o ruído, ao escutar.
	bUseControllerRotationYaw = false;
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bUseControllerDesiredRotation = true;
	Movement->bOrientRotationToMovement = false;
	Movement->RotationRate = FRotator(0.0, 300.0, 0.0);

	Footsteps = CreateDefaultSubobject<UTDGFootstepComponent>(TEXT("Footsteps"));
	Footsteps->Setup({
		{ 100.f, 60.f, 110.f, ETDGNoiseKind::EnemyStep },
		{ 140.f, 70.f, 200.f, ETDGNoiseKind::EnemyStep },
		{ 440.f, 120.f, 1000.f, ETDGNoiseKind::EnemyStep },
	}, 0.f);
}

const UTDGEnemyProfile& ATDGEnemy::GetProfile() const
{
	return Profile ? *Profile : *GetDefault<UTDGEnemyProfile>();
}

void ATDGEnemy::SetSpeed(float Speed)
{
	GetCharacterMovement()->MaxWalkSpeed = Speed;
}

void ATDGEnemy::Cry(ETDGNoiseKind Kind)
{
	GetWorld()->GetSubsystem<UTDGSoundSubsystem>()->MakeNoise(Kind, GetActorLocation(), this);
}

void ATDGEnemy::SetPassable(bool bPassable)
{
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, bPassable ? ECR_Overlap : ECR_Block);
}

APawn* ATDGEnemy::FindSomeoneWithin(float Reach) const
{
	const UTDGSoundSubsystem* Sound = GetWorld()->GetSubsystem<UTDGSoundSubsystem>();
	const FCollisionQueryParams IgnoreSelf(SCENE_QUERY_STAT(TDGEnemyTouch), false, this);

	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(Overlaps, GetActorLocation(), FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(Reach), IgnoreSelf);
	for (const FOverlapResult& Overlap : Overlaps)
	{
		APawn* Someone = Cast<APawn>(Overlap.GetActor());
		if (!Someone || !Cast<APlayerController>(Someone->GetController()))
		{
			continue;
		}
		const ATDGRoomVolume* Room = Sound->GetRoomAt(Someone->GetActorLocation());
		FCollisionQueryParams IgnoreBoth = IgnoreSelf;
		IgnoreBoth.AddIgnoredActor(Someone);
		if ((!Room || !Room->IsOutdoors()) && !GetWorld()->LineTraceTestByChannel(GetActorLocation(), Someone->GetActorLocation(), ECC_Visibility, IgnoreBoth))
		{
			return Someone;
		}
	}
	return nullptr;
}

void ATDGEnemy::NotifyHit(UPrimitiveComponent* MyComp, AActor* Other, UPrimitiveComponent* OtherComp, bool bSelfMoved, FVector HitLocation, FVector HitNormal, FVector NormalImpulse, const FHitResult& Hit)
{
	Super::NotifyHit(MyComp, Other, OtherComp, bSelfMoved, HitLocation, HitNormal, NormalImpulse, Hit);

	UTDGPortalComponent* Door = Other ? Other->FindComponentByClass<UTDGPortalComponent>() : nullptr;
	if (Door && Door->IsWalkable() && !Door->IsOpen())
	{
		OnDoorFound.Broadcast(*Door);
	}
}
