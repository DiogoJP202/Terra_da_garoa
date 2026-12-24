// Terra da Garoa

#pragma once

#include "Combat/TDGAttackState.h"
#include "Components/ActorComponent.h"
#include "TDGCombatComponent.generated.h"

class UTDGWeaponConfig;

/** O que aconteceu em um golpe. Serve para efeitos, interface e registro. */
struct FTDGAttackResult
{
	/** Verdadeiro para disparo com a arma erguida, falso para facada. */
	bool bAimed = false;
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
 * Um só sistema para todas as perspectivas (D-009). Não sabe qual câmera está ativa
 * e não lê teclas.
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

	/** Dispara com a arma erguida. Com ela baixa, golpeia com a faca. */
	void Attack();

	/** Trocar de arma é trocar o asset de números. */
	void SetWeapons(const UTDGWeaponConfig* InRanged, const UTDGWeaponConfig* InMelee);

	FTDGOnAttack OnAttack;
	FTDGOnAimChanged OnAimChanged;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	/** Resolve o golpe: percorre o caminho, para no primeiro obstáculo e aplica o dano. */
	void Strike();

	/** De onde os golpes saem: o eixo do corpo, na altura do peito. */
	FVector GetWeaponLocation() const;

	FVector GetAttackDirection() const;

	UPROPERTY(EditAnywhere, Category = "TDG")
	TObjectPtr<const UTDGWeaponConfig> RangedWeapon;

	UPROPERTY(EditAnywhere, Category = "TDG")
	TObjectPtr<const UTDGWeaponConfig> MeleeWeapon;

	/** Tempo até poder disparar depois de erguer a arma. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0", Units = "s"))
	float RaiseTime = 0.3f;

	/** Altura da arma, a partir do centro do corpo. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (Units = "cm"))
	float WeaponHeight = 40.f;

	FTDGAttackState State;

	/** Arma do ataque em andamento. Baixar a mira no meio de uma facada não a transforma em tiro. */
	UPROPERTY(Transient)
	TObjectPtr<const UTDGWeaponConfig> ActiveWeapon;
};
