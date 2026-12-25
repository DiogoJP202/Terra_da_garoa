// Terra da Garoa

#include "Inventory/TDGInventoryState.h"

#include "Inventory/TDGItemDefinition.h"
#include "Inventory/TDGItemRecipe.h"

int32 FTDGInventoryState::Count(const UTDGItemDefinition& Item) const
{
	int32 Total = 0;
	for (const FTDGItemStack& Stack : Slots)
	{
		Total += Stack.Item == &Item ? Stack.Quantity : 0;
	}
	return Total;
}

int32 FTDGInventoryState::FindFirst(const UTDGItemDefinition& Item) const
{
	return Slots.IndexOfByPredicate([&Item](const FTDGItemStack& Stack) { return Stack.Item == &Item; });
}

bool FTDGInventoryState::AddTo(int32 Slot, const UTDGItemDefinition& Item, int32& Quantity)
{
	FTDGItemStack& Stack = Slots[Slot];
	const int32 Room = Stack.IsEmpty() ? Item.MaxStack : Stack.Item == &Item ? Item.MaxStack - Stack.Quantity : 0;
	const int32 Entering = FMath::Min(Room, Quantity);
	if (Entering <= 0)
	{
		return false;
	}
	if (Stack.IsEmpty())
	{
		Stack.Item = &Item;
		Stack.InstanceId = FGuid::NewGuid();
	}
	Stack.Quantity += Entering;
	Quantity -= Entering;
	return true;
}

bool FTDGInventoryState::Add(const UTDGItemDefinition& Item, int32 Quantity)
{
	if (Quantity <= 0)
	{
		return false;
	}
	FTDGInventoryState After = *this;
	for (const bool bEmpty : { false, true })
	{
		for (int32 Slot = 0; Slot < After.Slots.Num() && Quantity > 0; ++Slot)
		{
			if (After.Slots[Slot].IsEmpty() == bEmpty)
			{
				After.AddTo(Slot, Item, Quantity);
			}
		}
	}
	if (Quantity > 0)
	{
		return false;
	}
	*this = MoveTemp(After);
	return true;
}

bool FTDGInventoryState::Remove(const UTDGItemDefinition& Item, int32 Quantity)
{
	if (Quantity <= 0 || Count(Item) < Quantity)
	{
		return false;
	}
	for (int32 Slot = Slots.Num() - 1; Slot >= 0 && Quantity > 0; --Slot)
	{
		if (Slots[Slot].Item == &Item)
		{
			const int32 Leaving = FMath::Min(Slots[Slot].Quantity, Quantity);
			RemoveAt(Slot, Leaving);
			Quantity -= Leaving;
		}
	}
	return true;
}

bool FTDGInventoryState::RemoveAt(int32 Slot, int32 Quantity)
{
	if (!Slots.IsValidIndex(Slot) || Quantity <= 0 || Slots[Slot].Quantity < Quantity)
	{
		return false;
	}
	Slots[Slot].Quantity -= Quantity;
	if (Slots[Slot].Quantity == 0)
	{
		Slots[Slot] = FTDGItemStack();
	}
	return true;
}

bool FTDGInventoryState::Move(int32 From, int32 To)
{
	if (From == To || !Slots.IsValidIndex(From) || !Slots.IsValidIndex(To) || Slots[From].IsEmpty())
	{
		return false;
	}
	if (Slots[To].Item == Slots[From].Item)
	{
		int32 Moving = Slots[From].Quantity;
		if (AddTo(To, *Slots[From].Item, Moving))
		{
			Slots[To].bEquipped |= Slots[From].bEquipped && Moving == 0;
			RemoveAt(From, Slots[From].Quantity - Moving);
			return true;
		}
	}
	Slots.Swap(From, To);
	return true;
}

void FTDGInventoryState::Sort()
{
	FTDGInventoryState After = *this;
	for (int32 To = 0; To < After.Slots.Num(); ++To)
	{
		for (int32 From = To + 1; From < After.Slots.Num() && !After.Slots[To].IsEmpty(); ++From)
		{
			if (After.Slots[From].Item == After.Slots[To].Item && After.Slots[To].Quantity < After.Slots[To].Item->MaxStack)
			{
				After.Move(From, To);
			}
		}
	}
	After.Slots.StableSort([](const FTDGItemStack& A, const FTDGItemStack& B)
	{
		if (A.IsEmpty() || B.IsEmpty())
		{
			return !A.IsEmpty() && B.IsEmpty();
		}
		return A.Item->Category != B.Item->Category ? A.Item->Category < B.Item->Category : A.Item->Id.LexicalLess(B.Item->Id);
	});
	*this = MoveTemp(After);
}

ETDGCombineResult FTDGInventoryState::Combine(int32 FirstSlot, int32 SecondSlot, const UTDGItemRecipe& Recipe)
{
	if (FirstSlot == SecondSlot || !Slots.IsValidIndex(FirstSlot) || !Slots.IsValidIndex(SecondSlot)
		|| !Recipe.Accepts(Slots[FirstSlot].Item, Slots[SecondSlot].Item))
	{
		return ETDGCombineResult::NoRecipe;
	}

	FTDGInventoryState After = *this;
	if (!After.Remove(*Recipe.First, Recipe.FirstQuantity) || !After.Remove(*Recipe.Second, Recipe.SecondQuantity))
	{
		return ETDGCombineResult::NotEnough;
	}
	int32 Entering = Recipe.ResultQuantity;
	After.AddTo(SecondSlot, *Recipe.Result, Entering);
	if (Entering > 0 && !After.Add(*Recipe.Result, Entering))
	{
		return ETDGCombineResult::NoRoom;
	}
	*this = MoveTemp(After);
	return ETDGCombineResult::Done;
}

bool FTDGInventoryState::SetEquipped(int32 Slot, bool bEquipped)
{
	if (!Slots.IsValidIndex(Slot) || Slots[Slot].IsEmpty() || !Slots[Slot].Item->bEquippable)
	{
		return false;
	}
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		Slots[Index].bEquipped = bEquipped && Index == Slot;
	}
	return true;
}

bool FTDGInventoryState::IsSound() const
{
	TSet<FGuid> Seen;
	int32 Equipped = 0;
	for (const FTDGItemStack& Stack : Slots)
	{
		if (Stack.IsEmpty())
		{
			if (Stack.Quantity != 0 || Stack.bEquipped)
			{
				return false;
			}
			continue;
		}
		bool bRepeated = false;
		Seen.Add(Stack.InstanceId, &bRepeated);
		Equipped += Stack.bEquipped ? 1 : 0;
		if (bRepeated || !Stack.InstanceId.IsValid() || Stack.Quantity < 1 || Stack.Quantity > Stack.Item->MaxStack || (Stack.bEquipped && !Stack.Item->bEquippable))
		{
			return false;
		}
	}
	return Equipped <= 1;
}
