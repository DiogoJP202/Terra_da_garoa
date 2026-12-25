// Terra da Garoa

#pragma once

#include "GameFramework/Actor.h"
#include "Sound/TDGNoise.h"
#include "TDGPrototypeMatch.generated.h"

class ATDGEnemy;
class ATDGEnemyController;
class ATDGPrototypeDocument;
class UBoxComponent;
class UInputAction;
class UTDGMatchRecorder;
class UTDGNoiseConfig;
class ATDGWeatherActor;

enum class ETDGMatchState : uint8
{
	Playing,
	Won,
	Caught
};

/** Um ruído e a conta que foi feita dele para a criatura. */
struct FTDGJudgedNoise
{
	FTDGNoise Noise;
	FTDGSoundSum Sum;
	double Time = 0.0;
};

/**
 * A partida do mapa da criatura: pegar o documento e voltar à rua sem ser pego.
 *
 * Escolhe o clima, sorteia onde a criatura começa, percebe o fim e recomeça reabrindo o mapa,
 * então nenhum objeto precisa saber voltar ao estado inicial. Quem anota é o UTDGMatchRecorder.
 */
UCLASS()
class ATDGPrototypeMatch : public AActor
{
	GENERATED_BODY()

public:
	ATDGPrototypeMatch();

	ETDGMatchState GetState() const { return State; }
	bool HasDocument() const;

	/** Tempo de partida. Para de contar no fim. */
	float GetSeconds() const;

	/** Repete esta partida: digite "TDG.Seed <número>" no console e recomece. */
	int32 GetSeed() const { return Seed; }

	bool IsRaining() const;

	/** O que quem joga precisa fazer, em uma frase. */
	const FText& GetObjective() const { return HasDocument() ? ReturnObjective : Objective; }

	bool IsPanelOpen() const { return bPanelOpen; }
	ATDGEnemyController* GetMind() const { return Mind.Get(); }
	ATDGPrototypeDocument* GetDocument() const { return Document.Get(); }
	ATDGWeatherActor* GetWeather() const { return Weather.Get(); }
	UTDGMatchRecorder& GetRecorder() const { return *Recorder; }

	/** As últimas contas feitas para ela, da mais nova à mais antiga. Uma por ruído, não uma por passo. */
	const TArray<FTDGJudgedNoise>& GetRecentNoises() const { return RecentNoises; }

	void Restart();

	/** Recomeça com o outro clima, que vale também para as partidas seguintes. */
	void ChangeWeather();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void BindInput();
	void StartWeather();
	void PlaceCreature();
	void TogglePanel() { bPanelOpen = !bPanelOpen; }

	void HandleJudged(const FTDGNoise& Noise, const FTDGSoundSum& Sum);
	void HandleCaught(APawn& Someone);

	UFUNCTION()
	void HandleExit(UPrimitiveComponent* Component, AActor* Other, UPrimitiveComponent* OtherComponent, int32 BodyIndex, bool bFromSweep, const FHitResult& Sweep);

	void Finish(ETDGMatchState Result);

	/** A rua. Chegar aqui com o documento é ganhar. */
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UBoxComponent> Exit;

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UTDGMatchRecorder> Recorder;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> RestartAction;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> PanelAction;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> WeatherAction;

	/** Alcances e áudios desta partida. Sem ele, valem os alcances padrão, sem áudio. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	TObjectPtr<const UTDGNoiseConfig> NoiseConfig;

	/** Tempo entre ser pego e a partida seguinte. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG", meta = (ClampMin = "0.1", Units = "s"))
	float RestartSeconds = 2.5f;

	/** Antes e depois de pegar o documento. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	FText Objective;

	UPROPERTY(EditAnywhere, Category = "TDG")
	FText ReturnObjective;

	/** Marcas no mapa. A criatura começa em uma delas, sorteada. Sem marcas, começa onde foi posta. */
	UPROPERTY(EditInstanceOnly, Category = "TDG")
	TArray<TObjectPtr<AActor>> CreatureStarts;

	TWeakObjectPtr<ATDGEnemy> Creature;
	TWeakObjectPtr<ATDGEnemyController> Mind;
	TWeakObjectPtr<ATDGPrototypeDocument> Document;
	TWeakObjectPtr<ATDGWeatherActor> Weather;

	ETDGMatchState State = ETDGMatchState::Playing;
	int32 Seed = 0;
	float FinalSeconds = 0.f;
	bool bPanelOpen = false;
	TArray<FTDGJudgedNoise> RecentNoises;
	FTimerHandle RestartTimer;
};
