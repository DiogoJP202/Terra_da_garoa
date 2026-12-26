// Terra da Garoa

#pragma once

#include "AIController.h"
#include "Enemy/TDGEnemyRules.h"
#include "Enemy/TDGEvidence.h"
#include "TDGEnemyController.generated.h"

class ATDGEnemy;
class UTDGPortalComponent;

DECLARE_MULTICAST_DELEGATE_TwoParams(FTDGOnEnemyState, ETDGEnemyState /*Previous*/, ETDGEnemyState /*Next*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FTDGOnEnemyFollowed, const FTDGEvidence& /*Evidence*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FTDGOnEnemyTouched, bool /*bFirst*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FTDGOnEnemyCaught, APawn& /*Someone*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FTDGOnEnemyGaveUp, const UTDGPortalComponent* /*NearestDoor*/);

/**
 * A cabeça da criatura: lembra do que ouviu, escolhe o que seguir e manda o corpo andar.
 *
 * Tudo o que ela sabe chega por dois lugares: HearNoise, que entrega um lugar aproximado, e
 * Feel, que só alcança o que ela consegue tocar. Não há terceiro caminho, e por isso ela não
 * tem como saber onde o jogador está.
 *
 * O próximo estado sai de TDGEnemyRules::NextState. Aqui fica o que cada estado faz.
 */
UCLASS()
class ATDGEnemyController : public AAIController, public ITDGNoiseListener
{
	GENERATED_BODY()

public:
	ATDGEnemyController();

	virtual const AActor* GetEar() const override;
	virtual float GetHearing() const override;
	virtual void HearNoise(const FTDGHeardNoise& Heard) override;

	/** Todo sorteio dela sai daqui. A mesma semente repete a mesma ronda. */
	void SetSeed(int32 Seed) { Random.Initialize(Seed); }

	ETDGEnemyState GetState() const { return State; }
	float GetStateSeconds() const;

	/** O indício que ela está seguindo. */
	const TOptional<FTDGEvidence>& GetTarget() const { return Target; }

	/** Para onde está indo. Vazio se está parada. */
	const TOptional<FVector>& GetDestination() const { return Destination; }

	const FTDGEnemyMemory& GetMemory() const { return Memory; }

	FTDGOnEnemyState OnStateChanged;

	/** Decidiu seguir o que ouviu. Cada passo da mesma caminhada chama de novo. */
	FTDGOnEnemyFollowed OnFollowed;

	/** Encostou em alguém. Na primeira vez dá uma folga; nas outras, vai atacar. */
	FTDGOnEnemyTouched OnTouched;

	/** Agarrou alguém, e fica parada segurando até mandarem soltar. O que acontece com ele é problema de quem criou a partida. */
	FTDGOnEnemyCaught OnCaught;

	/**
	 * Solta quem segurava e volta a viver, do zero: esquece o que ouviu antes e não encosta em
	 * ninguém por este tempo. Sem efeito se ela não segura ninguém.
	 */
	void LetGo(float GraceSeconds);
	bool IsHoldingSomeone() const { return bHoldingSomeone; }

	/** Ficou presa duas vezes no mesmo caminho e desistiu dele. */
	FTDGOnEnemyGaveUp OnGaveUp;

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	virtual void OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Result) override;

private:
	/** Passa a ouvir e a sentir. */
	void WakeUp();

	// Decidir
	void Follow(const FTDGEvidence& Evidence);
	void Decide(FTDGEnemySituation Now);
	void Enter(ETDGEnemyState Next);
	void HandleTimeUp();

	/** Não há mais o que procurar ali: esquece o que ouviu naquele lugar. */
	void CloseSearch();
	void FinishSearch();

	// Sentir e atacar
	float GetTouchReach() const;
	bool IsTouching() const;
	void Feel();
	void Touch(const FVector& Place);
	void Strike();

	// Andar
	void GoOnPatrol();
	void GoToTarget();
	void Go(const FVector& Place);
	void Move();
	void Stop();

	/** Fica parada por um tempo e depois segue para o mesmo lugar. */
	void Hold(float Seconds);
	void EndHold();

	void HandleDoor(UTDGPortalComponent& Door);
	void HandleMoveEnd(bool bReached);
	void HandleArrival();
	void GiveUp();

	void Call();
	void CryAlert();

	/** Um ponto livre do cômodo. Com Near, perto dele. */
	FVector PickPoint(const ATDGRoomVolume& Room, const FVector* Near = nullptr);

	/** Leva o ponto ao chão livre mais próximo. Falso, sem mudar nada, se não há nenhum nesse raio. */
	bool ProjectToFloor(FVector& Point, double Radius) const;

	/** Onde ela para diante de uma porta: do lado em que está ou do outro. */
	FVector GetDoorstep(const UTDGPortalComponent& Door, bool bFarSide) const;

	/** Ela pode ir até o cômodo do indício? Não se veio da rua ou por uma janela. */
	bool CanEnterTargetRoom() const;

	/** Não pode, e já está diante da abertura por onde o ruído chegou. */
	bool IsAtDeadEnd() const;

	double GetTime() const;

	UPROPERTY(Transient)
	TObjectPtr<ATDGEnemy> Body;

	FRandomStream Random;
	FTDGEnemyMemory Memory;

	ETDGEnemyState State = ETDGEnemyState::Patrol;
	double StateTime = 0.0;

	TOptional<FTDGEvidence> Target;

	/** Decidiu procurar o alvo e ainda não terminou. Continua valendo enquanto ela escuta na porta. */
	bool bSearching = false;

	/** Pontos em que já procurou. */
	int32 Searched = 0;

	/** Porta em que já parou para escutar antes de entrar. */
	TWeakObjectPtr<const UTDGPortalComponent> ListenedAt;

	/** O destino atual é o lado de cá de uma porta. */
	bool bGoingToDoor = false;

	TOptional<FVector> Destination;
	TOptional<FVector> PatrolPlace;
	bool bRetried = false;

	/** Só o primeiro encontrão da partida dá folga. */
	bool bHasTouched = false;
	bool bHoldingSomeone = false;
	double GraceEnd = 0.0;
	double NextCall = 0.0;
	double NextAlert = 0.0;

	FTimerHandle StateTimer;
	FTimerHandle FeelTimer;
	FTimerHandle HoldTimer;
	FTimerHandle MoveEndTimer;
	FTimerHandle CallTimer;
};
