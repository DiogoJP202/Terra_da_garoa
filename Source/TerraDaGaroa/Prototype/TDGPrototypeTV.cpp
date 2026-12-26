// Terra da Garoa

#include "Prototype/TDGPrototypeTV.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Sound/TDGSoundSubsystem.h"

#define LOCTEXT_NAMESPACE "TDGPrototype"

ATDGPrototypeTV::ATDGPrototypeTV()
{
	InteractionText = LOCTEXT("TurnOnTV", "Ligar TV");
	TurnOffText = LOCTEXT("TurnOffTV", "Desligar TV");

	Screen = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Screen"));
	Screen->SetupAttachment(Mesh);
	Screen->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Screen->SetVisibility(false);

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(GetRootComponent());
	Glow->SetCastShadows(false);
	Glow->SetVisibility(false);
}

FText ATDGPrototypeTV::GetInteractionText() const
{
	return IsOn() ? TurnOffText : InteractionText;
}

FTDGInteractionResult ATDGPrototypeTV::HandleInteraction(AActor*)
{
	UTDGSoundSubsystem* Sound = GetWorld()->GetSubsystem<UTDGSoundSubsystem>();
	if (IsOn())
	{
		Sound->StopSource(SourceId);
		SourceId = 0;
	}
	else
	{
		SourceId = Sound->StartSource(ETDGNoiseKind::TV, GetActorLocation(), this);
	}
	Screen->SetVisibility(IsOn());
	Glow->SetVisibility(IsOn());
	OnStateChanged.Broadcast(IsOn() ? TDGState::On : TDGState::Off);
	return FTDGInteractionResult::Done();
}

#undef LOCTEXT_NAMESPACE
