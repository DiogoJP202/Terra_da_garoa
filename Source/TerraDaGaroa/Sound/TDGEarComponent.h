// Terra da Garoa

#pragma once

#include "Components/ActorComponent.h"
#include "Sound/TDGNoise.h"
#include "Sound/TDGPortalComponent.h"
#include "TDGEarComponent.generated.h"

class UAudioComponent;
class USoundAttenuation;
class USoundBase;

/** Como um ruído soa para quem joga. */
struct FTDGCue
{
	/** De onde ele parece vir. De outro cômodo, é a abertura por onde o som chegou. */
	FVector Place = FVector::ZeroVector;

	/** De 0 a 1. Zero é silêncio. */
	float Volume = 0.f;

	/** Em Hz. Acima disto nada se ouve: porta fechada no caminho abafa. */
	float Cutoff = 0.f;

	FTDGSoundSum Sum;
};

/**
 * O ouvido de quem joga. Toca cada ruído do mapa com o volume que sai da mesma conta da
 * criatura: um passo que mal se ouve no fone é um passo que ela mal ouviria dali.
 *
 * A Unreal só escolhe o lado, esquerdo ou direito. O volume dela não serve, porque mede a
 * distância em linha reta e atravessa paredes.
 */
UCLASS(ClassGroup = (TDG), meta = (BlueprintSpawnableComponent))
class UTDGEarComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Como este ruído soa aqui, agora. De uma fonte ligada, o volume é o barulho de fundo que ela faz aqui. */
	FTDGCue MakeCue(const FTDGNoise& Noise) const;

	/** Encosta um fone no ouvido: o que sai dele não disputa com o barulho em volta. Nulo ao largar. */
	void SetHandset(const UTDGPortalComponent* InHandset) { Handset = InHandset; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void HandleNoise(const FTDGNoise& Noise);

	/** Liga, ajusta e desliga as fontes contínuas, que mudam enquanto o personagem anda e as portas abrem. */
	void UpdateSources();

	/** Vazio se este tipo de ruído não tem áudio. */
	USoundBase* FindSound(ETDGNoiseKind Kind) const;

	/** Nulo se não dá para ouvir, ou se o jogo está sem som. */
	UAudioComponent* Play(USoundBase& Sound, const FTDGCue& Cue, float Pitch) const;

	static void Apply(UAudioComponent& Audio, const FTDGCue& Cue);

	/** Manda a Unreal escolher o lado e não mexer no volume. */
	UPROPERTY(Transient)
	TObjectPtr<USoundAttenuation> SideOnly;

	TWeakObjectPtr<const UTDGPortalComponent> Handset;

	/** O áudio de cada fonte contínua, pelo número dela. */
	UPROPERTY(Transient)
	TMap<int32, TObjectPtr<UAudioComponent>> Playing;

	FTimerHandle SourcesTimer;
};
