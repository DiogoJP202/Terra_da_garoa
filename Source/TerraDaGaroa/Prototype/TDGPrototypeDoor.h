// Terra da Garoa

#pragma once

#include "Interaction/TDGInteractableActor.h"
#include "TDGPrototypeDoor.generated.h"

class UBoxComponent;

/**
 * Porta do protótipo. Abre com interação e fecha sozinha quando o jogador se afasta.
 *
 * Não permite fechar à mão: com câmera fixa, uma porta fechada entre a câmera e o
 * personagem esconderia o jogador.
 */
UCLASS()
class ATDGPrototypeDoor : public ATDGInteractableActor
{
	GENERATED_BODY()

public:
	ATDGPrototypeDoor();

	virtual bool CanInteract() const override { return !bOpen && Angle <= 0.f; }

	bool IsOpen() const { return bOpen; }

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual FTDGInteractionResult HandleInteraction(AActor* Interactor) override;
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void OnNearbyEnd(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	void SetOpen(bool bInOpen);

	/** Eixo da dobradiça. A malha é filha dele. */
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<USceneComponent> Hinge;

	/** Enquanto o jogador estiver aqui, a porta continua aberta. */
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UBoxComponent> NearbyArea;

	UPROPERTY(EditAnywhere, Category = "TDG", meta = (Units = "deg"))
	float OpenAngle = 95.f;

	/** Graus por segundo. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "1"))
	float OpenSpeed = 160.f;

	float Angle = 0.f;
	bool bOpen = false;
};
