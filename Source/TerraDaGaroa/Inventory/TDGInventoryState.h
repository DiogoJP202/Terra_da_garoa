// Terra da Garoa

#pragma once

#include "CoreMinimal.h"
#include "TDGInventoryState.generated.h"

class UTDGItemDefinition;
class UTDGItemRecipe;

/** O que está em um espaço do inventário. */
USTRUCT()
struct FTDGItemStack
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<const UTDGItemDefinition> Item;

	UPROPERTY()
	int32 Quantity = 0;

	UPROPERTY()
	bool bEquipped = false;

	/** Distingue duas pilhas do mesmo item. Vai com a pilha quando ela muda de espaço. */
	UPROPERTY()
	FGuid InstanceId;

	bool IsEmpty() const { return !Item; }
};

/** Por que uma combinação não aconteceu. */
enum class ETDGCombineResult : uint8
{
	Done,
	/** Estes dois não combinam. */
	NoRecipe,
	NotEnough,
	/** O resultado não cabe. */
	NoRoom
};

/**
 * Os espaços do inventário e as regras para mexer neles. Não conhece mundo, tela nem save.
 *
 * Toda mudança é feita em uma cópia, que só substitui o original se der certo do começo ao fim.
 * Quando uma função devolve falso, nada mudou: não há item perdido, duplicado nem gasto pela metade.
 */
USTRUCT()
struct FTDGInventoryState
{
	GENERATED_BODY()

	/** Sempre do tamanho da capacidade. A posição importa: o jogador arruma como quiser. */
	UPROPERTY()
	TArray<FTDGItemStack> Slots;

	FTDGInventoryState() = default;
	explicit FTDGInventoryState(int32 Capacity) { Slots.SetNum(Capacity); }

	int32 Count(const UTDGItemDefinition& Item) const;
	int32 FindFirst(const UTDGItemDefinition& Item) const;

	/** Completa as pilhas que já existem e depois ocupa espaços vazios. Cabe tudo ou não entra nada. */
	bool Add(const UTDGItemDefinition& Item, int32 Quantity);

	/** Tira de qualquer espaço, dos últimos para os primeiros. */
	bool Remove(const UTDGItemDefinition& Item, int32 Quantity);
	bool RemoveAt(int32 Slot, int32 Quantity);

	/** Leva para um espaço vazio, junta com uma pilha igual ou troca os dois de lugar. */
	bool Move(int32 From, int32 To);

	/** Junta as pilhas e ordena por categoria e nome interno, sem buracos. */
	void Sort();

	/** O resultado aparece no lugar do segundo item, se ele tiver acabado. */
	ETDGCombineResult Combine(int32 FirstSlot, int32 SecondSlot, const UTDGItemRecipe& Recipe);

	/** Só um item fica equipado por vez. */
	bool SetEquipped(int32 Slot, bool bEquipped);

	/** Falso se algo aqui não deveria existir: pilha além do limite, quantidade negativa, a mesma pilha em dois espaços. */
	bool IsSound() const;

private:
	bool AddTo(int32 Slot, const UTDGItemDefinition& Item, int32& Quantity);
};
