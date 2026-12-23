// Terra da Garoa

#pragma once

#include "Components/ActorComponent.h"
#include "Prototype/TDGReversalDetector.h"
#include "TDGPlaytestRecorder.generated.h"

enum class ETDGPrototypeSetup : uint8;

UENUM()
enum class ETDGRunState : uint8
{
	/** No início do percurso. O tempo só conta quando o jogador anda. */
	Ready,
	Running,
	Completed,
	/** A opção mudou no meio do percurso, e a medição não valeria para nenhuma das duas. */
	Interrupted
};

/**
 * Registra cada percurso do playtest em uma linha de Saved/Playtests/playtest.csv.
 *
 * O percurso vai do primeiro passo até o uso do interruptor na Sala 2. Não grava
 * nada que identifique a pessoa: a sessão é só o horário em que o jogo foi aberto.
 */
UCLASS(ClassGroup = (TDG))
class UTDGPlaytestRecorder : public UActorComponent
{
	GENERATED_BODY()

public:
	UTDGPlaytestRecorder();

	/** Prepara uma medição nova. O personagem já deve estar no início do percurso. */
	void Prepare(ETDGPrototypeSetup InSetup);

	/** Encerra a medição atual sem concluir, por exemplo quando a opção muda no meio. */
	void Interrupt();

	void Complete();

	ETDGRunState GetState() const { return State; }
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

	void Finish(ETDGRunState FinalState);
	void WriteRow() const;
	double Now() const;
	FVector GetPawnVelocity() const;

	ETDGRunState State = ETDGRunState::Ready;
	ETDGPrototypeSetup Setup;
	FString OutputFile;

	double StartTime = 0.0;
	double EndTime = 0.0;
	double LastWallContact = -1.0;
	int32 WallContacts = 0;
	int32 Cuts = 0;
	int32 Reversals = 0;
	FTDGReversalDetector ReversalDetector;
};
