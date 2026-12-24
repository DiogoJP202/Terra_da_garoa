// Terra da Garoa

#pragma once

#include "Character/TDGCharacter.h"
#include "TDGPrototypeCharacter.generated.h"

class UStaticMeshComponent;
struct FTDGAttackResult;

/**
 * Personagem provisório: um corpo simples com a frente marcada, para ler a orientação
 * sem animação. A arma, a lâmina e o rastro do tiro aparecem e somem no lugar dela.
 */
UCLASS()
class ATDGPrototypeCharacter : public ATDGCharacter
{
	GENERATED_BODY()

public:
	ATDGPrototypeCharacter();

protected:
	virtual void BeginPlay() override;

private:
	void HandleAimChanged(bool bAiming);
	void HandleAttack(const FTDGAttackResult& Result);

	/** Só visual: não colide, não faz sombra e começa escondida. */
	UStaticMeshComponent* CreateEffectMesh(FName Name);

	/** Malhas e materiais são definidos no Blueprint. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TDG", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TDG", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> FrontMarker;

	/** Visível com a arma erguida. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TDG", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> Weapon;

	/** Visível por um instante na facada. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TDG", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> Blade;

	/** Linha do disparo, do corpo até onde ele parou. A malha deve ter 1 m de lado. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TDG", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> Tracer;

	FTimerHandle BladeTimer;
	FTimerHandle TracerTimer;
};
