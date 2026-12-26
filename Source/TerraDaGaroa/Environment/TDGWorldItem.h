// Terra da Garoa

#pragma once

#include "Interaction/TDGInteractableActor.h"
#include "Persistence/TDGPersistent.h"
#include "TDGWorldItem.generated.h"

class UTDGItemDefinition;
class UTDGPersistentComponent;

/**
 * Um item no mundo, à espera de alguém. Só some depois de entrar no inventário: se não couber,
 * continua onde está, e por isso um item essencial nunca se perde.
 */
UCLASS()
class ATDGWorldItem : public ATDGInteractableActor, public ITDGPersistent
{
	GENERATED_BODY()

public:
	ATDGWorldItem();

	virtual bool CanInteract() const override { return Item && !bTaken; }
	virtual FText GetInteractionText() const override;
	virtual void OnConstruction(const FTransform& Transform) override;

	virtual void SaveState(FTDGObjectState& State) const override;
	virtual void LoadState(const FTDGObjectState& State) override;

	bool IsTaken() const { return bTaken; }
	const UTDGItemDefinition* GetItem() const { return Item; }
	int32 GetQuantity() const { return Quantity; }

	/** Usado por quem o cria em código, antes de ele aparecer. */
	void SetItem(UTDGItemDefinition* InItem, int32 InQuantity = 1);

protected:
	virtual FTDGInteractionResult HandleInteraction(AActor* Interactor) override;

private:
	void ShowItem();

	UPROPERTY(EditAnywhere, Category = "TDG")
	TObjectPtr<UTDGItemDefinition> Item;

	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "1"))
	int32 Quantity = 1;

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UTDGPersistentComponent> Persistent;

	bool bTaken = false;
};
