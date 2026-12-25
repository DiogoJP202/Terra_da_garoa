// Terra da Garoa

#pragma once

#include "Animation/AnimInstance.h"
#include "TDGBodyAnimInstance.generated.h"

class UTDGCombatComponent;
class UTDGFootstepComponent;

/**
 * Leva os números do corpo para a animação: em que ponto do passo ele está, o tamanho do
 * passo e para onde a arma aponta. Quais animações tocam e como se misturam fica no
 * Animation Blueprint derivado desta classe.
 *
 * Serve a quem tiver passos. Sem combate, como a criatura, o corpo só não ergue a arma.
 */
UCLASS()
class UTDGBodyAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

protected:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

	/** De 0 a 1. Em 0 o pé esquerdo encosta no chão, e em 0,5 o direito. Ver FTDGStepCycle. */
	UPROPERTY(BlueprintReadOnly, Category = "TDG")
	float StepPhase = 0.f;

	/** Comprimento do passo, em cm. Escolhe entre virar parado, passo leve, andar e correr. */
	UPROPERTY(BlueprintReadOnly, Category = "TDG")
	float Stride = 0.f;

	/** De 0, parado, a 1, com os pés se mexendo. */
	UPROPERTY(BlueprintReadOnly, Category = "TDG")
	float Moving = 0.f;

	/** De 0 a 1, com a arma erguida. */
	UPROPERTY(BlueprintReadOnly, Category = "TDG")
	float Aiming = 0.f;

	/** Giro do tronco que leva a arma até a mira, nos eixos da malha. */
	UPROPERTY(BlueprintReadOnly, Category = "TDG")
	FRotator AimTurn = FRotator::ZeroRotator;

private:
	UPROPERTY(Transient)
	TObjectPtr<const UTDGFootstepComponent> Footsteps;

	UPROPERTY(Transient)
	TObjectPtr<const UTDGCombatComponent> Combat;

	/** O último giro da mira. Ao baixar a arma, o tronco volta dele aos poucos. */
	FQuat AimRotation = FQuat::Identity;
};
