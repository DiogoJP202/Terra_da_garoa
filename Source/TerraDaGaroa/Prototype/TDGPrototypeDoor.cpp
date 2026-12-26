// Terra da Garoa

#include "Prototype/TDGPrototypeDoor.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Pawn.h"

#define LOCTEXT_NAMESPACE "TDGPrototype"

ATDGPrototypeDoor::ATDGPrototypeDoor()
{
	// O Tick só fica ligado enquanto a folha está girando.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	InteractionText = LOCTEXT("OpenDoor", "Abrir porta");

	Hinge = CreateDefaultSubobject<USceneComponent>(TEXT("Hinge"));
	Hinge->SetupAttachment(GetRootComponent());
	Mesh->SetupAttachment(Hinge);

	NearbyArea = CreateDefaultSubobject<UBoxComponent>(TEXT("NearbyArea"));
	NearbyArea->SetupAttachment(GetRootComponent());
	NearbyArea->SetBoxExtent(FVector(250.0, 250.0, 150.0));
	NearbyArea->SetRelativeLocation(FVector(0.0, 0.0, 150.0));
	NearbyArea->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	NearbyArea->SetCollisionResponseToAllChannels(ECR_Ignore);
	NearbyArea->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
}

void ATDGPrototypeDoor::BeginPlay()
{
	Super::BeginPlay();
	NearbyArea->OnComponentEndOverlap.AddDynamic(this, &ATDGPrototypeDoor::OnNearbyEnd);
}

FTDGInteractionResult ATDGPrototypeDoor::HandleInteraction(AActor*)
{
	SetOpen(true);
	return FTDGInteractionResult::Done();
}

void ATDGPrototypeDoor::SetOpen(bool bInOpen)
{
	bOpen = bInOpen;
	SetActorTickEnabled(true);

	// A folha em movimento atravessa o personagem em vez de empurrá-lo. Ela volta a
	// bloquear só depois de fechada.
	Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
}

void ATDGPrototypeDoor::OnNearbyEnd(UPrimitiveComponent*, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32)
{
	const APawn* Pawn = Cast<APawn>(OtherActor);
	if (bOpen && Pawn && OtherComp == Pawn->GetRootComponent())
	{
		SetOpen(false);
	}
}

void ATDGPrototypeDoor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float Target = bOpen ? OpenAngle : 0.f;
	Angle = FMath::FInterpConstantTo(Angle, Target, DeltaSeconds, OpenSpeed);
	Hinge->SetRelativeRotation(FRotator(0.0, Angle, 0.0));

	if (Angle == Target)
	{
		SetActorTickEnabled(false);
		if (!bOpen)
		{
			Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
		}
	}
}

#undef LOCTEXT_NAMESPACE
