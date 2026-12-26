// Terra da Garoa

#pragma once

#include "GameFramework/Actor.h"
#include "TDGEncounter.generated.h"

class ATDGEnemy;
class ATDGEnemyController;
class UTDGCapturePolicy;
class UTDGHealthComponent;
class UTDGNoiseConfig;
enum class ETDGEnemyState : uint8;

/**
 * O encontro com a criatura neste mapa: onde ela começa e o que acontece com quem ela pega.
 *
 * É o único lugar que conhece os dois lados. A criatura não sabe o que é vida, e a vida não sabe
 * o que é uma criatura. Quem percebe, decide e agarra é ela; quem cobra o preço é este ator.
 */
UCLASS()
class ATDGEncounter : public AActor
{
	GENERATED_BODY()

public:
	ATDGEncounter();

	/** Há alguém nos braços dela, ou já caído, à espera do que vem depois. */
	bool IsHolding() const { return Victim.IsValid(); }

	ATDGEnemyController* GetMind() const { return Mind.Get(); }

	/** Usado por quem monta o encontro em código. */
	void SetPolicy(const UTDGCapturePolicy* InPolicy) { Policy = InPolicy; }

protected:
	virtual void BeginPlay() override;

private:
	void PlaceCreature();
	void HandleStateChanged(ETDGEnemyState Previous, ETDGEnemyState Now);
	void HandleCaught(APawn& Someone);
	void LetGo();
	void Return();

	/** Com ela atrás do jogador, ninguém registra o progresso: ele voltaria sempre para o mesmo aperto. */
	void UpdateSaving();

	const UTDGCapturePolicy& GetPolicy() const;

	/** Sem ela, valem os números padrão. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	TObjectPtr<const UTDGCapturePolicy> Policy;

	/** Alcances e áudios deste mapa. Sem ele, valem os alcances padrão, sem áudio. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	TObjectPtr<const UTDGNoiseConfig> NoiseConfig;

	/** Marcas no mapa. Ela começa em uma delas, sorteada entre as que ficam longe do jogador. */
	UPROPERTY(EditInstanceOnly, Category = "TDG")
	TArray<TObjectPtr<AActor>> CreatureStarts;

	/** Quem chega ao mapa, ou volta de um registro, nunca a encontra mais perto que isto. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0", Units = "cm"))
	float StartDistance = 800.f;

	TWeakObjectPtr<ATDGEnemy> Creature;
	TWeakObjectPtr<ATDGEnemyController> Mind;
	TWeakObjectPtr<UTDGHealthComponent> Victim;
	FTimerHandle Timer;
};
