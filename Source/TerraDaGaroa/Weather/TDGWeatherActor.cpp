// Terra da Garoa

#include "Weather/TDGWeatherActor.h"

#include "Components/DirectionalLightComponent.h"
#include "Engine/World.h"
#include "Sound/TDGSoundSubsystem.h"
#include "TimerManager.h"

ATDGWeatherActor::ATDGWeatherActor()
{
	// O Tick só fica ligado enquanto o clarão se apaga.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Flash = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Flash"));
	Flash->SetMobility(EComponentMobility::Movable);
	Flash->SetCastShadows(false);
	Flash->SetLightColor(FLinearColor(0.75f, 0.85f, 1.f));
	Flash->SetVisibility(false);
	SetRootComponent(Flash);
}

void ATDGWeatherActor::BeginPlay()
{
	Super::BeginPlay();
	if (bStartsRaining)
	{
		// No quadro seguinte, quando o mapa já disse quais são os áudios dele.
		GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]() { SetRaining(true); }));
	}
}

void ATDGWeatherActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (EndPlayReason == EEndPlayReason::Destroyed)
	{
		SetRaining(false);
	}
	Super::EndPlay(EndPlayReason);
}

void ATDGWeatherActor::SetRaining(bool bRaining)
{
	for (AActor* Actor : OnlyWhenRaining)
	{
		if (Actor)
		{
			Actor->SetActorHiddenInGame(!bRaining);
		}
	}
	if (bRaining == IsRaining())
	{
		return;
	}

	if (bRaining)
	{
		RainId = GetSound().StartOutdoors(ETDGNoiseKind::Rain);
		WaitForLightning(FirstLightning);
		return;
	}
	GetSound().StopSource(RainId);
	RainId = 0;
	if (IsThundering())
	{
		StopThunder();
	}
	GetWorldTimerManager().ClearTimer(StormTimer);
}

void ATDGWeatherActor::WaitForLightning(const FFloatInterval& Seconds)
{
	Schedule(&ATDGWeatherActor::StrikeLightning, Random.FRandRange(Seconds.Min, Seconds.Max));
}

void ATDGWeatherActor::StrikeLightning()
{
	FlashLeft = FlashSeconds;
	Flash->SetIntensity(FlashIntensity);
	Flash->SetVisibility(true);
	SetActorTickEnabled(true);

	OnLightning.Broadcast();
	Schedule(&ATDGWeatherActor::StartThunder, LightningLead);
}

void ATDGWeatherActor::StartThunder()
{
	ThunderId = GetSound().StartOutdoors(ETDGNoiseKind::Thunder);
	OnThunder.Broadcast(true);
	Schedule(&ATDGWeatherActor::StopThunder, ThunderSeconds);
}

void ATDGWeatherActor::StopThunder()
{
	GetSound().StopSource(ThunderId);
	ThunderId = 0;
	OnThunder.Broadcast(false);
	WaitForLightning(TimeBetween);
}

void ATDGWeatherActor::Schedule(void (ATDGWeatherActor::*Step)(), float Seconds)
{
	GetWorldTimerManager().SetTimer(StormTimer, this, Step, Seconds, false);
}

void ATDGWeatherActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	FlashLeft = FMath::Max(0.f, FlashLeft - DeltaSeconds);
	Flash->SetIntensity(FlashIntensity * FMath::Square(FlashLeft / FlashSeconds));
	if (FlashLeft == 0.f)
	{
		Flash->SetVisibility(false);
		SetActorTickEnabled(false);
	}
}

UTDGSoundSubsystem& ATDGWeatherActor::GetSound() const
{
	return *GetWorld()->GetSubsystem<UTDGSoundSubsystem>();
}
