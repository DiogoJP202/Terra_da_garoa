// Terra da Garoa

#pragma once

#include "UObject/Interface.h"
#include "TDGCombatTarget.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UTDGCombatTarget : public UInterface
{
	GENERATED_BODY()
};

/**
 * Contrato de tudo que pode ser atacado. O combate não conhece a classe do alvo.
 *
 * O dano chega pelo AActor::TakeDamage e o ponto a mirar vem do
 * AActor::GetTargetLocation, que já existem na Unreal.
 */
class ITDGCombatTarget
{
	GENERATED_BODY()

public:
	/** Falso quando não faz mais sentido atacar, por exemplo depois de cair. */
	virtual bool CanBeTargeted() const = 0;

	/** Um golpe forte empurrou o alvo para longe de quem atacou. Quem não se move pode ignorar. */
	virtual void Push(float Distance) {}
};
