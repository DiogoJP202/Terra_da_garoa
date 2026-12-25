// Terra da Garoa

#include "Inventory/TDGItemUse.h"

#include "GameFramework/Actor.h"
#include "Interaction/TDGInteractable.h"
#include "Interaction/TDGInteractionComponent.h"
#include "Inventory/TDGInventoryComponent.h"
#include "Inventory/TDGItemDefinition.h"

#define LOCTEXT_NAMESPACE "TDGInventory"

FTDGInteractionResult TDGItemUse::Use(AActor& User, int32 Slot)
{
	const UTDGInventoryComponent* Inventory = User.FindComponentByClass<UTDGInventoryComponent>();
	const UTDGItemDefinition* Item = Inventory ? Inventory->GetItem(Slot) : nullptr;
	if (!Item || !Item->bUsable)
	{
		return FTDGInteractionResult::Refused(LOCTEXT("NotUsable", "Isso não serve para nada agora."));
	}

	UTDGInteractionComponent* Interaction = User.FindComponentByClass<UTDGInteractionComponent>();
	const TOptional<FTDGInteractionResult> Answer = Interaction ? Interaction->TryUseItem(Item->Id) : TOptional<FTDGInteractionResult>();
	return Answer.Get(FTDGInteractionResult::Refused(LOCTEXT("NowhereToUse", "Não há onde usar isso aqui.")));
}

#undef LOCTEXT_NAMESPACE
