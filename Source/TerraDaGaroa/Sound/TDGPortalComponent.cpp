// Terra da Garoa

#include "Sound/TDGPortalComponent.h"

#include "Engine/World.h"
#include "Sound/TDGSoundSubsystem.h"

void UTDGPortalComponent::Setup(bool bInWalkable, float InClosedLoss, bool bInOpen)
{
	bWalkable = bInWalkable;
	ClosedLoss = InClosedLoss;
	bOpen = bInOpen;
}

void UTDGPortalComponent::SetOpen(bool bInOpen)
{
	if (bOpen != bInOpen)
	{
		bOpen = bInOpen;
		OnChanged.Broadcast(*this);
	}
}

void UTDGPortalComponent::BeginPlay()
{
	Super::BeginPlay();
	GetWorld()->GetSubsystem<UTDGSoundSubsystem>()->AddPortal(*this);
}

void UTDGPortalComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorld()->GetSubsystem<UTDGSoundSubsystem>()->RemovePortal(*this);
	Super::EndPlay(EndPlayReason);
}
