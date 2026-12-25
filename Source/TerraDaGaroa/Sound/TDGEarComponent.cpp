// Terra da Garoa

#include "Sound/TDGEarComponent.h"

#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Sound/TDGNoiseConfig.h"
#include "Sound/TDGPortalComponent.h"
#include "Sound/TDGSoundSubsystem.h"
#include "TimerManager.h"

namespace
{
	constexpr float SourcesInterval = 0.1f;

	/** Quanto o tom varia, para passos seguidos não parecerem o mesmo arquivo repetido. */
	constexpr float PitchVariation = 0.06f;
}

void UTDGEarComponent::BeginPlay()
{
	Super::BeginPlay();

	SideOnly = NewObject<USoundAttenuation>(this);
	SideOnly->Attenuation.bAttenuate = false;
	SideOnly->Attenuation.bSpatialize = true;
	// Os próprios passos soam no meio. Sem isto, cada um pularia de um ouvido para o outro.
	SideOnly->Attenuation.NonSpatializedRadiusStart = 150.f;
	SideOnly->Attenuation.NonSpatializedRadiusEnd = 50.f;

	GetWorld()->GetSubsystem<UTDGSoundSubsystem>()->OnNoise.AddUObject(this, &UTDGEarComponent::HandleNoise);
	GetWorld()->GetTimerManager().SetTimer(SourcesTimer, this, &UTDGEarComponent::UpdateSources, SourcesInterval, true);
}

void UTDGEarComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UTDGSoundSubsystem* Sound = GetWorld()->GetSubsystem<UTDGSoundSubsystem>())
	{
		Sound->OnNoise.RemoveAll(this);
	}
	GetWorld()->GetTimerManager().ClearTimer(SourcesTimer);
	Super::EndPlay(EndPlayReason);
}

FTDGCue UTDGEarComponent::MakeCue(const FTDGNoise& Noise) const
{
	const FVector Here = GetOwner()->GetActorLocation();
	FTDGCue Cue;
	Cue.Sum = GetWorld()->GetSubsystem<UTDGSoundSubsystem>()->Measure(Noise, Here, 1.f);

	// Chuva e TV se misturam no ouvido. Se uma descontasse a outra, as duas sumiriam juntas.
	const bool bInHandset = Handset.IsValid() && (Cue.Sum.Via == Handset || Noise.Location.Equals(Handset->GetComponentLocation(), 1.0));
	if (Noise.bContinuous || bInHandset)
	{
		Cue.Sum.Background = 0.f;
	}
	Cue.Place = Cue.Sum.Via.IsValid() ? Cue.Sum.Via->GetComponentLocation() : Noise.bOutdoors ? Here : Noise.Location;
	Cue.Volume = FMath::Max(TDGSoundRules::Volume(Cue.Sum.GetMargin()), Noise.bOutdoors ? TDGSoundRules::OutdoorsMinVolume : 0.f);
	Cue.Cutoff = TDGSoundRules::Cutoff(Cue.Sum.Barriers);
	return Cue;
}

void UTDGEarComponent::HandleNoise(const FTDGNoise& Noise)
{
	if (Noise.bContinuous)
	{
		return; // UpdateSources cuida das fontes que ficam ligadas.
	}
	if (USoundBase* Sound = FindSound(Noise.Kind))
	{
		Play(*Sound, MakeCue(Noise), FMath::FRandRange(1.f - PitchVariation, 1.f + PitchVariation));
	}
}

void UTDGEarComponent::UpdateSources()
{
	CSV_SCOPED_TIMING_STAT_EXCLUSIVE(TDGSound);

	const TArray<FTDGNoise>& Sources = GetWorld()->GetSubsystem<UTDGSoundSubsystem>()->GetSources();
	for (const FTDGNoise& Source : Sources)
	{
		const FTDGCue Cue = MakeCue(Source);
		TObjectPtr<UAudioComponent>& Audio = Playing.FindOrAdd(Source.OriginId);
		if (IsValid(Audio))
		{
			Apply(*Audio, Cue);
		}
		else if (USoundBase* Sound = FindSound(Source.Kind))
		{
			Audio = Play(*Sound, Cue, 1.f);
		}
	}

	for (auto It = Playing.CreateIterator(); It; ++It)
	{
		const int32 Id = It.Key();
		if (!Sources.ContainsByPredicate([Id](const FTDGNoise& Source) { return Source.OriginId == Id; }))
		{
			// Uma TV desligada se cala. Um trovão deixa de encobrir, mas o ronco dele acaba sozinho.
			if (IsValid(It.Value()) && It.Value()->Sound->IsLooping())
			{
				It.Value()->Stop();
			}
			It.RemoveCurrent();
		}
	}
}

USoundBase* UTDGEarComponent::FindSound(ETDGNoiseKind Kind) const
{
	const FTDGNoiseEntry* Entry = GetWorld()->GetSubsystem<UTDGSoundSubsystem>()->GetConfig().Find(Kind);
	return Entry ? Entry->Sound : nullptr;
}

UAudioComponent* UTDGEarComponent::Play(USoundBase& Sound, const FTDGCue& Cue, float Pitch) const
{
	UAudioComponent* Audio = nullptr;
	if (Cue.Volume > 0.f)
	{
		Audio = UGameplayStatics::SpawnSoundAtLocation(this, &Sound, Cue.Place, FRotator::ZeroRotator, Cue.Volume, Pitch, 0.f, SideOnly);
	}
	if (Audio)
	{
		Apply(*Audio, Cue);
	}
	return Audio;
}

void UTDGEarComponent::Apply(UAudioComponent& Audio, const FTDGCue& Cue)
{
	Audio.SetWorldLocation(Cue.Place);
	Audio.SetVolumeMultiplier(Cue.Volume);
	Audio.SetLowPassFilterEnabled(true);
	Audio.SetLowPassFilterFrequency(Cue.Cutoff);
}
