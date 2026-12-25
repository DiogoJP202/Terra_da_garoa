// Terra da Garoa

#include "Sound/TDGRoomVolume.h"

#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "Sound/TDGSoundSubsystem.h"

ATDGRoomVolume::ATDGRoomVolume()
{
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Box->SetCanEverAffectNavigation(false);
	Box->ShapeColor = FColor::Cyan;
	Box->SetBoxExtent(Extent);
	SetRootComponent(Box);
}

void ATDGRoomVolume::Setup(const FVector& InExtent, bool bInOutdoors)
{
	Extent = InExtent;
	bOutdoors = bInOutdoors;
	Box->SetBoxExtent(Extent);
}

void ATDGRoomVolume::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Box->SetBoxExtent(Extent);
}

void ATDGRoomVolume::BeginPlay()
{
	Super::BeginPlay();
	GetWorld()->GetSubsystem<UTDGSoundSubsystem>()->AddRoom(*this);
}

void ATDGRoomVolume::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorld()->GetSubsystem<UTDGSoundSubsystem>()->RemoveRoom(*this);
	Super::EndPlay(EndPlayReason);
}
