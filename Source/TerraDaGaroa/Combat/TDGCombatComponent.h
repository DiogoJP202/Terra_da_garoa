// Terra da Garoa

#pragma once

#include "Combat/TDGAttackState.h"
#include "Components/ActorComponent.h"
#include "TDGCombatComponent.generated.h"

class UTDGLocomotionComponent;
class UTDGWeaponConfig;

/** O que aconteceu em um golpe. Serve para efeitos, interface e registro. */
struct FTDGAttackResult
{
	/** Verdadeiro para disparo com a arma erguida, falso para facada. */
	bool bAimed = false;

	/** Em quem a mira estava travada. Nulo sem trava. */
	TWeakObjectPtr<AActor> LockedTarget;

	FVector Start = FVector::ZeroVector;

	/** Onde o golpe parou: no que atingiu ou no fim do alcance. */
	FVector End = FVector::ZeroVector;

	/** Atingiu um alvo que ainda podia ser atacado. Parede não conta. */
	bool bHitTarget = false;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FTDGOnAttack, const FTDGAttackResult&);
DECLARE_MULTICAST_DELEGATE_OneParam(FTDGOnAimChanged, bool /*bAiming*/);

/**
 * Ataque do personagem: ergue a arma, dispara e golpeia com a faca.
 *
 * Um só sistema para qualquer câmera e controle (D-009). Não sabe qual câmera está
 * ativa e não lê teclas: recebe comandos e trava no alvo à frente do corpo. Para virar
 * o corpo, pede ao UTDGLocomotionComponent.
 */
UCLASS(ClassGroup = (TDG), meta = (BlueprintSpawnableComponent))
class UTDGCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTDGCombatComponent();

	void SetAiming(bool bInAiming);
	bool IsAiming() const { return State.IsAiming(); }

	/** A arma terminou de subir. */
	bool IsWeaponReady() const { return State.IsReady(); }

	/** Alvo travado, ou nulo. */
	AActor* GetLockedTarget() const { return LockedTarget.Get(); }

	/** Dispara com a arma erguida. Com ela baixa, golpeia com a faca. */
	void Attack();

	/** Trocar de arma é trocar o asset de números. */
	void SetWeapons(const UTDGWeaponConfig* InRanged, const UTDGWeaponConfig* InMelee);

	FTDGOnAttack OnAttack;
	FTDGOnAimChanged OnAimChanged;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;

private:
	/** Mantém a trava em dia, troca de alvo quando o jogador pede e vira o corpo. */
	void UpdateAim();
	void UpdateLock();

	/** O alvo mais próximo à frente do corpo, ou nulo. */
	AActor* FindTargetAhead() const;

	/** O alvo vizinho do lado pedido, ou nulo. */
	AActor* FindTargetOnSide(const FVector& WantedDirection) const;

	/** Percorre os alvos ao alcance e devolve o de maior nota com linha de tiro livre. */
	AActor* FindBestTarget(TFunctionRef<float(const FVector& /*Location*/)> Score) const;

	bool HasLineOfFire(const AActor& Target) const;

	/** Resolve o golpe: percorre o caminho, para no primeiro obstáculo e aplica o dano. */
	void Strike();

	/** De onde os golpes saem: o eixo do corpo, na altura do peito. */
	FVector GetWeaponLocation() const;

	FVector GetAttackDirection() const;

	UPROPERTY(EditAnywhere, Category = "TDG")
	TObjectPtr<const UTDGWeaponConfig> RangedWeapon;

	UPROPERTY(EditAnywhere, Category = "TDG")
	TObjectPtr<const UTDGWeaponConfig> MeleeWeapon;

	/** Meia abertura do cone em que a mira trava ao erguer a arma. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0", ClampMax = "180", Units = "deg"))
	float LockAngle = 60.f;

	/** Tempo até poder disparar depois de trocar de alvo. Dá tempo de o corpo virar. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0", Units = "s"))
	float SwitchTime = 0.2f;

	/** Tempo até poder disparar depois de erguer a arma. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0", Units = "s"))
	float RaiseTime = 0.3f;

	/** Altura da arma, a partir do centro do corpo. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (Units = "cm"))
	float WeaponHeight = 40.f;

	UPROPERTY(Transient)
	TObjectPtr<UTDGLocomotionComponent> Locomotion;

	FTDGAttackState State;
	TWeakObjectPtr<AActor> LockedTarget;

	/** Input do quadro anterior, para reconhecer uma tecla nova. */
	FVector2D LastMoveInput = FVector2D::ZeroVector;

	/** Arma do ataque em andamento. Baixar a mira no meio de uma facada não a transforma em tiro. */
	UPROPERTY(Transient)
	TObjectPtr<const UTDGWeaponConfig> ActiveWeapon;
};
