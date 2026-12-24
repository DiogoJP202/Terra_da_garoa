// Terra da Garoa

#pragma once

#include "Combat/TDGCombatTarget.h"
#include "GameFramework/Actor.h"
#include "TDGPrototypeTarget.generated.h"

class UCapsuleComponent;
class UStaticMeshComponent;

DECLARE_MULTICAST_DELEGATE(FTDGOnTargetDown);

/** Alvo do teste de mira. Pisca ao ser atingido e tomba depois de alguns acertos. */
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

protected:
	virtual void BeginPlay() override;

private:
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

	float Health = 0.f;
	float FallAngle = 0.f;
	FTransform StartTransform;
	FTimerHandle FlashTimer;
};
