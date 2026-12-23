// Terra da Garoa

#pragma once

#include "GameFramework/Actor.h"
#include "TDGCameraZone.generated.h"

class ACameraActor;
class UBoxComponent;
class UTDGCameraDirectorComponent;

/**
 * Área do mapa associada a uma câmera fixa. Só avisa quem entrou e quem saiu: a
 * decisão de trocar de câmera é do UTDGCameraDirectorComponent.
 *
 * Usa duas caixas. O jogador entra pela menor e só sai pela maior, então ficar
 * parado ou oscilar em cima da linha não alterna a câmera.
 */
UCLASS()
class ATDGCameraZone : public AActor
{
	GENERATED_BODY()

public:
	ATDGCameraZone();

	ACameraActor* GetCamera() const { return Camera; }
	int32 GetPriority() const { return Priority; }

	/** Verdadeiro se o corpo toca a caixa de entrada. Usado quando o jogador nasce dentro da zona. */
	bool IsInsideEntry(const APawn& Pawn) const;

	/** Limites da caixa de saída no mundo. */
	FBox GetExitBounds() const;

	/** Usado por testes e ferramentas. No editor, prefira o painel Details. */
	void Setup(ACameraActor* InCamera, const FVector& InExtent, int32 InPriority);

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void PostInitializeComponents() override;

private:
	UFUNCTION()
	void OnEntryBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnExitEnd(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	/** Diretor de câmera do jogador dono do corpo, ou nulo se não for o corpo de um jogador. */
	static UTDGCameraDirectorComponent* FindDirector(const AActor* Actor, const UPrimitiveComponent* TouchingComponent);

	void UpdateBoxes();

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UBoxComponent> EntryBox;

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UBoxComponent> ExitBox;

	UPROPERTY(EditInstanceOnly, Category = "TDG")
	TObjectPtr<ACameraActor> Camera;

	/** Metade do tamanho da caixa de entrada. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (Units = "cm"))
	FVector Extent = FVector(200.0, 200.0, 150.0);

	/** Quanto a caixa de saída é maior que a de entrada, em cada lado. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0", Units = "cm"))
	float ExitMargin = 30.f;

	/** Uma zona de prioridade maior assume assim que o jogador entra nela. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	int32 Priority = 0;
};
