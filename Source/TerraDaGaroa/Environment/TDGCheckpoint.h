// Terra da Garoa

#pragma once

#include "Interaction/TDGInteractableActor.h"
#include "TDGCheckpoint.generated.h"

class UArrowComponent;
class UPointLightComponent;
class USoundBase;

/**
 * Ponto de registro: guarda o progresso, e é para cá que se volta depois de morrer ou de reabrir o
 * jogo. Pode ser qualquer objeto; no mapa da fundação é um relógio de ponto.
 */
UCLASS()
class ATDGCheckpoint : public ATDGInteractableActor
{
	GENERATED_BODY()

public:
	ATDGCheckpoint();

	FName GetCheckpointId() const { return CheckpointId; }

	/** Onde o jogador volta, com os pés no chão. */
	FTransform GetReturnPoint() const;

	/** Usado por quem o cria em código. A posição é relativa a ele. */
	void Setup(FName Id, const FTransform& InReturnPoint);

protected:
	virtual FTDGInteractionResult HandleInteraction(AActor* Interactor) override;

private:
	/** Nome interno, sem acento nem espaço, único no jogo inteiro. Vai para o save. */
	UPROPERTY(EditInstanceOnly, Category = "TDG")
	FName CheckpointId;

	/**
	 * Arraste a seta no mapa: ela mostra onde o jogador volta e para onde olha. A altura não importa,
	 * porque vale o chão embaixo dela. Precisa de espaço livre para uma pessoa de pé.
	 */
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UArrowComponent> ReturnPoint;

	/** Acende quando o registro deu certo. */
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UPointLightComponent> Lamp;

	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0.1", Units = "s"))
	float LampSeconds = 2.f;

	/** Só o jogador ouve. Registrar o progresso nunca pode chamar a criatura. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	TObjectPtr<USoundBase> SavedSound;

	FTimerHandle LampTimer;
};
