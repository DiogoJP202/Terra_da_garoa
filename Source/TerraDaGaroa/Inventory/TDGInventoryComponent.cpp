// Terra da Garoa

#include "Inventory/TDGInventoryComponent.h"

#include "Data/TDGCatalog.h"
#include "Inventory/TDGItemDefinition.h"
#include "Inventory/TDGItemRecipe.h"

void UTDGInventoryComponent::OnRegister()
{
	Super::OnRegister();
	State.Slots.SetNum(Capacity);
}

void UTDGInventoryComponent::BeginPlay()
{
	Super::BeginPlay();
	if (Recipes.IsEmpty())
	{
		Recipes = TDGCatalog::GetAll<UTDGItemRecipe>();
	}
}

bool UTDGInventoryComponent::Announce(bool bChanged)
{
	ensureMsgf(State.IsSound(), TEXT("O inventário ficou em um estado impossível."));
	if (bChanged)
	{
		OnChanged.Broadcast();
	}
	return bChanged;
}

const UTDGItemDefinition* UTDGInventoryComponent::GetEquipped() const
{
	const FTDGItemStack* Stack = State.Slots.FindByPredicate([](const FTDGItemStack& Each) { return Each.bEquipped; });
	return Stack ? Stack->Item.Get() : nullptr;
}

void UTDGInventoryComponent::Sort()
{
	State.Sort();
	Announce(true);
}

bool UTDGInventoryComponent::Discard(int32 Slot)
{
	const UTDGItemDefinition* Item = GetItem(Slot);
	return Item && !Item->bEssential && Announce(State.RemoveAt(Slot, State.Slots[Slot].Quantity));
}

bool UTDGInventoryComponent::CanCombine(const UTDGItemDefinition& Item) const
{
	return Recipes.ContainsByPredicate([&Item](const UTDGItemRecipe* Recipe) { return Recipe->Uses(Item); });
}

ETDGCombineResult UTDGInventoryComponent::Combine(int32 FirstSlot, int32 SecondSlot, const UTDGItemRecipe** OutRecipe)
{
	ETDGCombineResult Result = ETDGCombineResult::NoRecipe;
	for (const UTDGItemRecipe* Recipe : Recipes)
	{
		if (!Recipe->Accepts(GetItem(FirstSlot), GetItem(SecondSlot)))
		{
			continue;
		}
		Result = State.Combine(FirstSlot, SecondSlot, *Recipe);
		if (Announce(Result == ETDGCombineResult::Done))
		{
			if (OutRecipe)
			{
				*OutRecipe = Recipe;
			}
			break;
		}
	}
	return Result;
}

bool UTDGInventoryComponent::Restore(const FTDGInventoryState& Saved)
{
	if (Saved.Slots.Num() != State.Slots.Num() || !Saved.IsSound())
	{
		return false;
	}
	State = Saved;
	return Announce(true);
}
