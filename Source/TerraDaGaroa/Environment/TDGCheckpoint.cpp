// Terra da Garoa

#include "Environment/TDGCheckpoint.h"

#include "Components/ArrowComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Persistence/TDGSaveSubsystem.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "TDGEnvironment"

namespace
{
	/** Até onde procurar o chão embaixo da seta. */
	constexpr double FloorReach = 300.0;
}

ATDGCheckpoint::ATDGCheckpoint()
{
	InteractionText = LOCTEXT("PunchClock", "Bater o ponto");

	ReturnPoint = CreateDefaultSubobject<UArrowComponent>(TEXT("ReturnPoint"));
	ReturnPoint->SetupAttachment(GetRootComponent());
	ReturnPoint->SetRelativeLocationAndRotation(FVector(100.0, 0.0, 0.0), FRotator(0.0, 180.0, 0.0));

	Lamp = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lamp"));
	Lamp->SetupAttachment(GetRootComponent());
	Lamp->SetMobility(EComponentMobility::Movable);
	Lamp->SetLightColor(FLinearColor(0.27f, 0.47f, 0.25f));
	Lamp->SetIntensityUnits(ELightUnits::Candelas);
	Lamp->SetIntensity(6.f);
	Lamp->SetAttenuationRadius(250.f);
	Lamp->SetCastShadows(false);
	Lamp->SetVisibility(false);
}

FTransform ATDGCheckpoint::GetReturnPoint() const
{
	// O traçado da vista atravessa pessoas. Quem bate o ponto costuma estar bem aqui, e não é chão para ninguém.
	const FVector Arrow = ReturnPoint->GetComponentLocation();
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(TDGReturnPoint), false, this);
	FHitResult Floor;
	GetWorld()->LineTraceSingleByChannel(Floor, Arrow + FVector(0.0, 0.0, 20.0), Arrow - FVector(0.0, 0.0, FloorReach), ECC_Visibility, Params);
	return FTransform(FRotator(0.0, ReturnPoint->GetComponentRotation().Yaw, 0.0), Floor.bBlockingHit ? Floor.ImpactPoint : Arrow);
}

void ATDGCheckpoint::Setup(FName Id, const FTransform& InReturnPoint)
{
	CheckpointId = Id;
	ReturnPoint->SetRelativeTransform(InReturnPoint);
}

FTDGInteractionResult ATDGCheckpoint::HandleInteraction(AActor*)
{
	UTDGSaveSubsystem* Saves = UTDGSaveSubsystem::Find(*GetWorld());
	FText WhyNot;
	if (!Saves || !Saves->SaveAt(CheckpointId, GetReturnPoint(), WhyNot))
	{
		return FTDGInteractionResult::Refused(WhyNot);
	}

	Lamp->SetVisibility(true);
	GetWorldTimerManager().SetTimer(LampTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { Lamp->SetVisibility(false); }), LampSeconds, false);
	if (SavedSound)
	{
		UGameplayStatics::PlaySound2D(this, SavedSound);
	}
	return FTDGInteractionResult::Done(LOCTEXT("Saved", "Progresso registrado."));
}

#undef LOCTEXT_NAMESPACE
