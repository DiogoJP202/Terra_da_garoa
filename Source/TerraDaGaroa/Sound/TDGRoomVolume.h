// Terra da Garoa

#pragma once

#include "GameFramework/Actor.h"
#include "TDGRoomVolume.generated.h"

class UBoxComponent;

/**
 * Um cômodo, para o som: uma caixa que encosta na dos vizinhos no meio da parede.
 * A rua também é um, marcado como externo. Uma caixa por cômodo basta.
 */
UCLASS()
class ATDGRoomVolume : public AActor
{
	GENERATED_BODY()

public:
	ATDGRoomVolume();

	const FText& GetDisplayName() const { return DisplayName; }
	bool IsOutdoors() const { return bOutdoors; }

	/** Limites no mundo. */
	FBox GetBounds() const { return FBox(-Extent, Extent).TransformBy(GetActorTransform()); }

	/** Usado por testes e ferramentas. No editor, prefira o painel Details. */
	void Setup(const FVector& InExtent, bool bInOutdoors);

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Só para enxergar o cômodo no editor. Não colide com nada. */
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UBoxComponent> Box;

	UPROPERTY(EditInstanceOnly, Category = "TDG")
	FText DisplayName;

	/** Metade do tamanho. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (Units = "cm"))
	FVector Extent = FVector(300.0, 300.0, 150.0);

	UPROPERTY(EditInstanceOnly, Category = "TDG")
	bool bOutdoors = false;
};
