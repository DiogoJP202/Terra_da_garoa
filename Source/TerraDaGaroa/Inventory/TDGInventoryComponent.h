// Terra da Garoa

#pragma once

#include "Components/ActorComponent.h"
#include "Inventory/TDGInventoryState.h"
#include "TDGInventoryComponent.generated.h"

/**
 * O que o personagem carrega. Guarda os espaços e avisa quando eles mudam; as regras são de
 * FTDGInventoryState. Não sabe que existe uma tela.
 */
UCLASS(ClassGroup = (TDG), meta = (BlueprintSpawnableComponent))
class UTDGInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	const FTDGInventoryState& GetState() const { return State; }
	const TArray<FTDGItemStack>& GetSlots() const { return State.Slots; }

	/** Nulo se o espaço está vazio ou não existe. */
	const UTDGItemDefinition* GetItem(int32 Slot) const { return State.Slots.IsValidIndex(Slot) ? State.Slots[Slot].Item.Get() : nullptr; }

	bool Has(const UTDGItemDefinition& Item, int32 Quantity = 1) const { return State.Count(Item) >= Quantity; }

	/** O item na mão, ou nulo. */
	const UTDGItemDefinition* GetEquipped() const;

	bool Add(const UTDGItemDefinition& Item, int32 Quantity = 1) { return Announce(State.Add(Item, Quantity)); }
	bool Remove(const UTDGItemDefinition& Item, int32 Quantity = 1) { return Announce(State.Remove(Item, Quantity)); }
	bool Move(int32 From, int32 To) { return Announce(State.Move(From, To)); }
	void Sort();
	bool SetEquipped(int32 Slot, bool bEquipped) { return Announce(State.SetEquipped(Slot, bEquipped)); }

	/** Joga fora a pilha inteira. Falso para um item essencial. */
	bool Discard(int32 Slot);

	/** Há alguma receita com este item? */
	bool CanCombine(const UTDGItemDefinition& Item) const;

	/** Junta o que está nos dois espaços. Se deu certo e pedirem, devolve a receita usada. */
	ETDGCombineResult Combine(int32 FirstSlot, int32 SecondSlot, const UTDGItemRecipe** OutRecipe = nullptr);

	/** Troca tudo de uma vez, ao carregar um save. Falso, sem mudar nada, se o conteúdo não faz sentido. */
	bool Restore(const FTDGInventoryState& Saved);

	/** Receitas conhecidas. Vêm do catálogo; os testes usam as suas. */
	void SetRecipes(const TArray<UTDGItemRecipe*>& InRecipes) { Recipes = InRecipes; }

	FSimpleMulticastDelegate OnChanged;

	virtual void OnRegister() override;

protected:
	virtual void BeginPlay() override;

private:
	bool Announce(bool bChanged);

	UPROPERTY(EditDefaultsOnly, Category = "TDG", meta = (ClampMin = "1", ClampMax = "16"))
	int32 Capacity = 8;

	UPROPERTY()
	FTDGInventoryState State;

	UPROPERTY()
	TArray<TObjectPtr<UTDGItemRecipe>> Recipes;
};
