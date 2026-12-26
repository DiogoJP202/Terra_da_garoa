// Terra da Garoa

#include "Inventory/TDGItemUse.h"

#include "GameFramework/Actor.h"
#include "Health/TDGHealthComponent.h"
#include "Interaction/TDGInteractable.h"
#include "Interaction/TDGInteractionComponent.h"
#include "Inventory/TDGInventoryComponent.h"
#include "Inventory/TDGItemDefinition.h"

#define LOCTEXT_NAMESPACE "TDGInventory"

namespace
{
	FTDGInteractionResult Heal(AActor& User, UTDGInventoryComponent& Inventory, const UTDGItemDefinition& Item)
	{
		UTDGHealthComponent* Health = User.FindComponentByClass<UTDGHealthComponent>();
		if (!Health || Health->IsDead() || Health->GetHealth() >= Health->GetMaxHealth())
		{
			return FTDGInteractionResult::Refused(LOCTEXT("NotHurt", "Você não está ferido."));
		}
		if (!Inventory.Remove(Item))
		{
			return FTDGInteractionResult::Refused(FText::GetEmpty());
		}
		Health->Heal(Item.Healing);
		return FTDGInteractionResult::Done(FText::Format(LOCTEXT("Healed", "Você usou: {0}."), Item.DisplayName));
	}
}

FTDGInteractionResult TDGItemUse::Use(AActor& User, int32 Slot)
{
	UTDGInventoryComponent* Inventory = User.FindComponentByClass<UTDGInventoryComponent>();
	const UTDGItemDefinition* Item = Inventory ? Inventory->GetItem(Slot) : nullptr;
	if (!Item || !Item->bUsable)
	{
		return FTDGInteractionResult::Refused(LOCTEXT("NotUsable", "Isso não serve para nada agora."));
	}

	if (Item->Healing > 0.f)
	{
		return Heal(User, *Inventory, *Item);
	}

	UTDGInteractionComponent* Interaction = User.FindComponentByClass<UTDGInteractionComponent>();
	const TOptional<FTDGInteractionResult> Answer = Interaction ? Interaction->TryUseItem(Item->Id) : TOptional<FTDGInteractionResult>();
	return Answer.Get(FTDGInteractionResult::Refused(LOCTEXT("NowhereToUse", "Não há onde usar isso aqui.")));
}

#undef LOCTEXT_NAMESPACE
