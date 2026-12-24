// Terra da Garoa

#pragma once

#include "Combat/TDGAttackState.h"
#include "Components/ActorComponent.h"
#include "TDGCombatComponent.generated.h"

class UTDGLocomotionComponent;
class UTDGWeaponConfig;

/** Quem decide para onde a arma erguida aponta. */
UENUM()
enum class ETDGAimMode : uint8
{
	/** A frente do corpo, com um ajuste pequeno do cursor. */
	Body,
	/** O alvo mais próximo à frente, escolhido sozinho. */
	LockOn
};

/** O que aconteceu em um golpe. Serve para efeitos, interface e registro. */
struct FTDGAttackResult
{
	/** Verdadeiro para disparo com a arma erguida, falso para facada. */
	bool bAimed = false;

	/** Facada com carga. */
	bool bHeavy = false;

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
 * ativa e não lê teclas: recebe comandos e um ponto do mundo para onde o jogador quer
 * apontar. Quem vira o corpo é o UTDGLocomotionComponent.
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

	/** Trocar de modo com a arma erguida a abaixa. */
	void SetAimMode(ETDGAimMode InAimMode);
	ETDGAimMode GetAimMode() const { return AimMode; }

	/**
	 * Na mira pelo corpo, aproxima a mira deste ponto do mundo até onde os limites
	 * permitem. O ajuste acompanha o corpo quando ele vira.
	 */
	void SetAimPoint(const FVector& Point);

	/** O ponto pedido, já dentro dos limites. */
	FVector GetAimPoint() const;

	/** O que um disparo atingiria agora. Serve para desenhar a linha de mira. */
	FTDGAttackResult PreviewShot() const;

	/** De onde os golpes saem: o eixo do corpo, na altura do peito. */
	FVector GetWeaponLocation() const;

	/** Alvo travado, ou nulo. Sempre nulo na mira pelo corpo. */
	AActor* GetLockedTarget() const { return LockedTarget.Get(); }

	/** Dispara com a arma erguida. Com ela baixa, começa a carregar a facada. */
	void Attack();

	/** Soltou o botão: a facada sai agora, rápida ou forte conforme o tempo segurado. */
	void ReleaseAttack();

	/** Carga da facada forte, de 0 a 1. Zero quando o botão não está sendo segurado. */
	float GetCharge() const;

	/** Trocar de arma é trocar o asset de números. */
	void SetWeapons(const UTDGWeaponConfig* InRanged, const UTDGWeaponConfig* InMelee, const UTDGWeaponConfig* InHeavyMelee = nullptr);

	FTDGOnAttack OnAttack;
	FTDGOnAimChanged OnAimChanged;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;

private:
	/** Mantém a trava em dia e vira o corpo para o alvo. */
	void UpdateLockOn();

	/** Solta quem caiu ou se escondeu e troca de alvo quando o jogador pede. */
	void UpdateLockedTarget();

	/** O alvo mais próximo à frente do corpo, ou nulo. */
	AActor* FindTargetAhead() const;

	/** O alvo vizinho do lado pedido, ou nulo. */
	AActor* FindTargetOnSide(const FVector& WantedDirection) const;

	/** Percorre os alvos ao alcance e devolve o de maior nota com linha de tiro livre. */
	AActor* FindBestTarget(TFunctionRef<float(const FVector& /*Location*/)> Score) const;

	bool HasLineOfFire(const AActor& Target) const;

	/** Pede o golpe desta arma. Ignorado se outro ainda está em andamento. */
	void RequestAttack(const UTDGWeaponConfig* Weapon);

	/** Aplica o golpe da arma ativa. */
	void Strike();

	/** Percorre o caminho do golpe e para no primeiro obstáculo. Não causa dano. */
	FTDGAttackResult TraceAttack(const UTDGWeaponConfig& Weapon, FHitResult& OutHit) const;

	FVector GetAttackDirection(const UTDGWeaponConfig& Weapon) const;

	UPROPERTY(EditAnywhere, Category = "TDG")
	TObjectPtr<const UTDGWeaponConfig> RangedWeapon;

	UPROPERTY(EditAnywhere, Category = "TDG")
	TObjectPtr<const UTDGWeaponConfig> MeleeWeapon;

	/** Facada forte: segurar pelo ChargeTime dela e soltar. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	TObjectPtr<const UTDGWeaponConfig> HeavyMeleeWeapon;

	/** Mira pelo corpo: quanto o cursor desvia a mira para cada lado. Acima disto é preciso virar o corpo. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0", ClampMax = "90", Units = "deg"))
	float AimSideLimit = 15.f;

	/** Mira pelo corpo: quanto o cursor desvia a mira para cima e para baixo. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0", ClampMax = "80", Units = "deg"))
	float AimHeightLimit = 20.f;

	/** Trava: meia abertura do cone em que ela procura ao erguer a arma. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0", ClampMax = "180", Units = "deg"))
	float LockAngle = 60.f;

	/** Trava: tempo até poder disparar depois de trocar de alvo. Dá tempo de o corpo virar. */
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
	ETDGAimMode AimMode = ETDGAimMode::Body;

	/** Desvio da mira em relação à frente do corpo, e a que distância está o ponto pedido. */
	FRotator AimOffset = FRotator::ZeroRotator;
	double AimDistance = 0.0;

	/** O botão da facada está sendo segurado, e há quanto tempo. */
	bool bCharging = false;
	float HeldTime = 0.f;

	TWeakObjectPtr<AActor> LockedTarget;

	/** Input do quadro anterior, para reconhecer uma tecla nova. */
	FVector2D LastMoveInput = FVector2D::ZeroVector;

	/** Arma do ataque em andamento. Baixar a mira no meio de uma facada não a transforma em tiro. */
	UPROPERTY(Transient)
	TObjectPtr<const UTDGWeaponConfig> ActiveWeapon;
};
