// Terra da Garoa

#pragma once

#include "Combat/TDGCombatTarget.h"
#include "GameFramework/Actor.h"
#include "TDGPrototypeTarget.generated.h"

class UBoxComponent;
class UCapsuleComponent;
class UStaticMeshComponent;

DECLARE_MULTICAST_DELEGATE(FTDGOnTargetDown);
DECLARE_MULTICAST_DELEGATE(FTDGOnTargetTouch);

/**
 * Alvo do teste de mira. Pisca ao ser atingido e tomba depois de alguns acertos.
 *
 * Com ApproachSpeed acima de zero, também avança: anda em linha reta até o jogador,
 * para no que estiver no caminho e recua ao encostar. Serve para testar a mira sob
 * pressão, não é um inimigo: não desvia, não ataca e não causa dano.
 */
UCLASS()
class ATDGPrototypeTarget : public AActor, public ITDGCombatTarget
{
	GENERATED_BODY()

public:
	ATDGPrototypeTarget();

	virtual bool CanBeTargeted() const override { return Health > 0.f; }
	virtual float TakeDamage(float Damage, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	/** Volta a ficar de pé no lugar original. */
	virtual void Reset() override;

	virtual void Tick(float DeltaSeconds) override;

	FTDGOnTargetDown OnDown;

	/** Encostou no jogador. */
	FTDGOnTargetTouch OnTouch;

	/** Faz o alvo avançar quando alguém entra nesta área do mundo. */
	void SetupApproach(float Speed, const FVector& AreaCenter, const FVector& AreaExtent);

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void OnWakeAreaBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void TickFall(float DeltaSeconds);
	void TickApproach(float DeltaSeconds);
	void SetHighlight(float Amount);

	/** Só ela colide. A malha é apenas visual. */
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UCapsuleComponent> Collision;

	/** Na base do corpo, para ele tombar em vez de girar no ar. */
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<USceneComponent> Pivot;

	/** Malha e material são definidos no Blueprint. O material precisa do parâmetro "Highlight". */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TDG", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** Dano necessário para cair. As armas do protótipo causam 1. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "1"))
	float MaxHealth = 1.f;

	/** O jogador entrar aqui faz o alvo avançar. Fica parada no mundo enquanto o alvo anda. */
	UPROPERTY(VisibleAnywhere, Category = "TDG|Avanço")
	TObjectPtr<UBoxComponent> WakeArea;

	/** Zero é um alvo parado. Quem caminha faz 170 cm/s. */
	UPROPERTY(EditAnywhere, Category = "TDG|Avanço", meta = (ClampMin = "0", Units = "cm/s"))
	float ApproachSpeed = 0.f;

	UPROPERTY(EditAnywhere, Category = "TDG|Avanço", meta = (ClampMin = "0", Units = "cm/s"))
	float RetreatSpeed = 200.f;

	UPROPERTY(EditAnywhere, Category = "TDG|Avanço", meta = (ClampMin = "0", Units = "s"))
	float RetreatTime = 1.2f;

	/** Quem ele persegue. Nulo até alguém entrar na área. */
	TWeakObjectPtr<APawn> Prey;
	float RetreatLeft = 0.f;

	float Health = 0.f;
	float FallAngle = 0.f;
	FTransform StartTransform;
	FTimerHandle FlashTimer;
};
