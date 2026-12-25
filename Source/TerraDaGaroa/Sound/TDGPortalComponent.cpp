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

void UTDGPortalComponent::SetupHandset(float InLoss)
{
	Setup(false, InLoss, false);
	bHandset = true;
}

void UTDGPortalComponent::Connect(UTDGPortalComponent& Other)
{
	check(bHandset && Other.bHandset);
	Disconnect();
	Other.Disconnect();
	FarEnd = &Other;
	Other.FarEnd = this;
}

void UTDGPortalComponent::Disconnect()
{
	if (UTDGPortalComponent* Other = FarEnd.Get())
	{
		Other->FarEnd.Reset();
	}
	FarEnd.Reset();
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
	Disconnect();
	GetWorld()->GetSubsystem<UTDGSoundSubsystem>()->RemovePortal(*this);
	Super::EndPlay(EndPlayReason);
}
