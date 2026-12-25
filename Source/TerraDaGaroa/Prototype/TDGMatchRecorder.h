// Terra da Garoa

#pragma once

#include "Components/ActorComponent.h"
#include "TDGMatchRecorder.generated.h"

class APawn;
class ATDGEnemyController;
class ATDGPrototypeMatch;
class ATDGPrototypePayphone;
class ATDGWeatherActor;
class UTDGPortalComponent;
class UTDGSoundSubsystem;
enum class ETDGCallState : uint8;
enum class ETDGEnemyState : uint8;
struct FTDGEvidence;
struct FTDGNoise;
struct FTDGSoundSum;

/** O que se conta em uma partida no mapa da criatura. Tempos em segundos. */
struct FTDGMatchCounters
{
	// Como o jogador andou.
	float Still = 0.f;
	float Soft = 0.f;
	float Walk = 0.f;
	float Run = 0.f;

	// O que ele usou. A janela fica à parte porque só serve para o som.
	int32 DoorsOpened = 0;
	int32 DoorsClosed = 0;
	int32 WindowsOpened = 0;
	int32 WindowsClosed = 0;

	/** Portas e janelas mexidas no passo leve e correndo. */
	int32 MovedSoftly = 0;
	int32 Slammed = 0;
	int32 TurnedTVOn = 0;

	// O que ele fez enquanto o trovão encobria.
	int32 Thunders = 0;
	int32 MovedInThunder = 0;
	float RunInThunder = 0.f;

	/** Passos e portas dele que a criatura ouviu. */
	int32 NoisesHeard = 0;

	/** Os que só não chegaram a ela por causa do barulho de fundo. */
	int32 NoisesCovered = 0;

	// O que ela fez.
	int32 Investigations = 0;
	int32 Hunts = 0;
	int32 Touches = 0;
};

/**
 * Registra as partidas do mapa da criatura, para conferir depois o que a pessoa contou.
 *
 * Em Saved/Playtests, criatura_v1.csv tem uma linha por partida, e criatura_v1_eventos.csv,
 * uma por acontecimento. Não grava nada que identifique a pessoa. Só observa: a partida é a
 * mesma sem ele.
 */
UCLASS(ClassGroup = (TDG))
class UTDGMatchRecorder : public UActorComponent
{
	GENERATED_BODY()

public:
	UTDGMatchRecorder();

	/** Começa a anotar. A partida chama depois de escolher o clima e pôr a criatura no lugar. */
	void Begin(const ATDGPrototypeMatch& Match);

	/** Troca a pasta dos dois arquivos. Nas partidas que os testes jogam, nada é gravado sem isto. */
	void SetFolder(const FString& InFolder) { Folder = InFolder; }

	/** Grava a partida. Só a primeira chamada vale. */
	void Finish(const TCHAR* Ending);

	/** Um acontecimento por linha: milissegundos, o que foi e os detalhes. Partidas iguais têm linhas iguais. */
	const TArray<FString>& GetEvents() const { return Events; }

	const FTDGMatchCounters& GetCounters() const { return Counters; }

	/** Uma linha por partida. */
	FString GetSummaryFile() const;

	/** Uma linha por acontecimento. "sessao" e "partida" ligam os dois arquivos. */
	FString GetEventsFile() const;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void HandleNoise(const FTDGNoise& Noise);
	void HandleJudged(const FTDGNoise& Noise, const FTDGSoundSum& Sum);
	void HandleState(ETDGEnemyState Previous, ETDGEnemyState Next);
	void HandleFollowed(const FTDGEvidence& Evidence);
	void HandleTouched(bool bFirst);
	void HandleGaveUp(const UTDGPortalComponent* NearestDoor);
	void HandleDocument();
	void HandleNote();
	void HandleCall(ETDGCallState State, const ATDGPrototypePayphone* Phone);
	void HandleLightning();
	void HandleThunder(bool bStarted);

	/** Uma porta ou janela mexida pelo jogador. */
	void CountOpening(const FTDGNoise& Noise);

	void Write(const TCHAR* Event, const FString& Detail);
	void Save(const TCHAR* Ending) const;

	UTDGSoundSubsystem& GetSound() const;
	APawn* GetPlayer() const;
	float GetSeconds() const;

	/** O último ruído que ela decidiu seguir. É a resposta certa para "por que ela foi até você?". */
	struct FLead
	{
		FString Kind;
		FString Place;
		float Margin = 0.f;
		float Seconds = 0.f;
		int32 OriginId = 0;
	};

	TWeakObjectPtr<const ATDGPrototypeMatch> Match;
	TWeakObjectPtr<const ATDGEnemyController> Mind;
	TWeakObjectPtr<const ATDGWeatherActor> Weather;

	FTDGMatchCounters Counters;
	TOptional<FLead> Lead;

	/** Quando ela gritou ou avisou do golpe, se deu para o jogador ouvir. */
	TOptional<float> LastWarning;

	TArray<FString> Events;

	/** Vazia, não grava. */
	FString Folder;

	/** A primeira partida desde que o jogo abriu é a 1. */
	int32 Number = 0;
	bool bRunning = false;
};
