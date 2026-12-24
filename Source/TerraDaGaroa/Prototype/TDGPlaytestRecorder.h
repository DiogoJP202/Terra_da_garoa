// Terra da Garoa

#pragma once

#include "Components/ActorComponent.h"
#include "Prototype/TDGReversalDetector.h"
#include "TDGPlaytestRecorder.generated.h"

enum class ETDGPrototypeSetup : uint8;
struct FTDGAttackResult;

UENUM()
enum class ETDGRunState : uint8
{
	/** No início do percurso. O tempo só conta quando o jogador anda ou ataca. */
	Ready,
	Running,
	Completed,
	/** A opção ou a mira mudou no meio do percurso, e a medição não valeria para nenhuma das duas. */
	Interrupted,
	/** O mapa não tem interruptor de chegada, então não há percurso a medir. */
	Off
};

/** O que se conta em um percurso. Zerar é atribuir um valor novo. */
struct FTDGRunCounters
{
	int32 WallContacts = 0;
	int32 Cuts = 0;
	int32 Reversals = 0;

	int32 Shots = 0;
	int32 ShotHits = 0;
	int32 HeadHits = 0;

	/** Todas as facadas. As fortes também são contadas à parte. */
	int32 Stabs = 0;
	int32 StrongStabs = 0;
	int32 StabHits = 0;
	int32 TargetsDown = 0;

	/** Disparos que bateram em um ponto que a câmera não mostrava. */
	int32 ShotsOffFrame = 0;

	/** Vezes em que o alvo que avança encostou no jogador. */
	int32 Touches = 0;

	/** Soma do tempo entre erguer a arma e o primeiro acerto, e quantas vezes houve acerto. */
	double AimToHitSeconds = 0.0;
	int32 AimsWithHit = 0;
};

/**
 * Registra cada percurso do playtest em uma linha de Saved/Playtests/playtest_mira_v2.csv.
 *
 * O percurso vai da primeira ação até o uso do interruptor na Sala 2. Não grava
 * nada que identifique a pessoa: a sessão é só o horário em que o jogo foi aberto.
 */
UCLASS(ClassGroup = (TDG))
class UTDGPlaytestRecorder : public UActorComponent
{
	GENERATED_BODY()

public:
	UTDGPlaytestRecorder();

	/** Prepara uma medição nova. O personagem já deve estar no início do percurso. */
	void Prepare(ETDGPrototypeSetup InSetup, bool bInLockOn);

	/** Encerra a medição atual sem concluir, por exemplo quando a opção ou a mira muda no meio. */
	void Interrupt();

	void Complete();

	ETDGRunState GetState() const { return State; }
	const FTDGRunCounters& GetCounters() const { return Counters; }
	double GetElapsedSeconds() const;

	/** Troca o arquivo de saída. Usado pelos testes para não misturar dados. */
	void SetOutputFile(const FString& InOutputFile) { OutputFile = InOutputFile; }

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandlePawnChanged(APawn* OldPawn, APawn* NewPawn);

	UFUNCTION()
	void HandleHit(AActor* SelfActor, AActor* OtherActor, FVector NormalImpulse, const FHitResult& Hit);

	void HandleCameraCut(float PreviousYaw, float NewYaw);
	void HandleSwitchToggled(bool bIsOn);
	void HandleAimChanged(bool bAiming);
	void HandleAttack(const FTDGAttackResult& Result);
	void HandleTargetDown();
	void HandleHeadHit();
	void HandleTargetTouch();

	/** Começa a contar, se o percurso ainda não começou. */
	void StartRun();

	void Finish(ETDGRunState FinalState);
	void WriteRow() const;
	double Now() const;
	FVector GetPawnVelocity() const;

	ETDGRunState State = ETDGRunState::Ready;
	ETDGPrototypeSetup Setup;
	bool bLockOn = false;
	FString OutputFile;

	double StartTime = 0.0;
	double EndTime = 0.0;
	double LastWallContact = -1.0;

	/** Quando a arma subiu. Negativo depois do primeiro acerto ou com a arma baixa. */
	double AimStart = -1.0;

	FTDGRunCounters Counters;
	FTDGReversalDetector ReversalDetector;
};
