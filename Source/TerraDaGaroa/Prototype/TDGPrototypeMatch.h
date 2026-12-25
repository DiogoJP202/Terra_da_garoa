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
class UTDGNoiseConfig;
class ATDGWeatherActor;
class UTDGPortalComponent;
enum class ETDGEnemyState : uint8;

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
 * então nenhum objeto precisa saber voltar ao estado inicial. Cada acontecimento vai para o log.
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

	bool IsPanelOpen() const { return bPanelOpen; }
	const ATDGEnemyController* GetMind() const { return Mind.Get(); }

	/** As últimas contas feitas para ela, da mais nova à mais antiga. Uma por ruído, não uma por passo. */
	const TArray<FTDGJudgedNoise>& GetRecentNoises() const { return RecentNoises; }

	/** Tudo o que aconteceu, uma linha por acontecimento. Duas partidas iguais têm o mesmo registro. */
	const TArray<FString>& GetRecord() const { return Record; }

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

	void HandleNoise(const FTDGNoise& Noise);
	void HandleJudged(const FTDGNoise& Noise, const FTDGSoundSum& Sum);
	void HandleCreatureState(ETDGEnemyState Previous, ETDGEnemyState Next);
	void HandleTouched(bool bFirst);
	void HandleGaveUp(const UTDGPortalComponent* NearestDoor);
	void HandleDocument();
	void HandleLightning();
	void HandleThunder(bool bStarted);
	void HandleCaught(APawn& Someone);

	UFUNCTION()
	void HandleExit(UPrimitiveComponent* Component, AActor* Other, UPrimitiveComponent* OtherComponent, int32 BodyIndex, bool bFromSweep, const FHitResult& Sweep);

	void Finish(ETDGMatchState Result);
	void Write(const TCHAR* Event, const FString& Detail);

	/** A rua. Chegar aqui com o documento é ganhar. */
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UBoxComponent> Exit;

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
	TArray<FString> Record;
	FTimerHandle RestartTimer;
};
