// Terra da Garoa

#include "Persistence/TDGSaveGame.h"

#include "Data/TDGCatalog.h"
#include "Documents/TDGDocumentDefinition.h"
#include "Documents/TDGDocumentsComponent.h"
#include "GameFramework/Pawn.h"
#include "Health/TDGHealthComponent.h"
#include "Inventory/TDGInventoryComponent.h"
#include "Inventory/TDGItemDefinition.h"
#include "TerraDaGaroa.h"

namespace
{
	/** Refaz o inventário espaço por espaço, em vez de copiar: assim um limite que mudou depois do save não o invalida. */
	FTDGInventoryState Rebuild(const TArray<FTDGSavedItem>& Items, int32 Capacity)
	{
		FTDGInventoryState State(Capacity);
		TSet<FGuid> Used;
		for (const FTDGSavedItem& Saved : Items)
		{
			const UTDGItemDefinition* Item = TDGCatalog::Find<UTDGItemDefinition>(Saved.Id);
			if (!Item || Saved.Quantity <= 0)
			{
				UE_LOG(LogTDG, Warning, TEXT("O save cita o item %s (%d), que não existe mais. Ele ficou de fora."), *Saved.Id.ToString(), Saved.Quantity);
				continue;
			}

			int32 Left = Saved.Quantity;
			if (State.Slots.IsValidIndex(Saved.Slot) && State.Slots[Saved.Slot].IsEmpty())
			{
				bool bRepeated = false;
				Used.Add(Saved.InstanceId, &bRepeated);
				FTDGItemStack& Stack = State.Slots[Saved.Slot];
				Stack.Item = Item;
				Stack.Quantity = FMath::Min(Left, Item->MaxStack);
				Stack.InstanceId = Saved.InstanceId.IsValid() && !bRepeated ? Saved.InstanceId : FGuid::NewGuid();
				Left -= Stack.Quantity;
				if (Saved.bEquipped)
				{
					State.SetEquipped(Saved.Slot, true);
				}
			}
			if (Left > 0 && !State.Add(*Item, Left))
			{
				UE_LOG(LogTDG, Warning, TEXT("Não coube tudo do save: %d de %s ficaram de fora."), Left, *Saved.Id.ToString());
			}
		}
		return State;
	}
}

void FTDGSavedPlayer::Take(const APawn& Body)
{
	*this = FTDGSavedPlayer();
	if (const UTDGHealthComponent* BodyHealth = Body.FindComponentByClass<UTDGHealthComponent>())
	{
		Health = BodyHealth->GetHealth();
	}
	if (const UTDGInventoryComponent* Inventory = Body.FindComponentByClass<UTDGInventoryComponent>())
	{
		const TArray<FTDGItemStack>& Slots = Inventory->GetSlots();
		for (int32 Slot = 0; Slot < Slots.Num(); ++Slot)
		{
			if (!Slots[Slot].IsEmpty())
			{
				Items.Add({ Slots[Slot].Item->Id, Slot, Slots[Slot].Quantity, Slots[Slot].bEquipped, Slots[Slot].InstanceId });
			}
		}
	}
	if (const UTDGDocumentsComponent* BodyDocuments = Body.FindComponentByClass<UTDGDocumentsComponent>())
	{
		for (const FTDGOwnedDocument& Owned : BodyDocuments->GetDocuments())
		{
			Documents.Add({ Owned.Document->Id, Owned.bRead });
		}
	}
}

void FTDGSavedPlayer::Give(APawn& Body) const
{
	if (UTDGHealthComponent* BodyHealth = Body.FindComponentByClass<UTDGHealthComponent>())
	{
		BodyHealth->Restore(Health);
	}
	if (UTDGInventoryComponent* Inventory = Body.FindComponentByClass<UTDGInventoryComponent>())
	{
		if (!Inventory->Restore(Rebuild(Items, Inventory->GetSlots().Num())))
		{
			UE_LOG(LogTDG, Error, TEXT("O inventário do save não faz sentido, e o jogador ficou com o que tinha."));
		}
	}
	if (UTDGDocumentsComponent* BodyDocuments = Body.FindComponentByClass<UTDGDocumentsComponent>())
	{
		TArray<FTDGOwnedDocument> Owned;
		for (const FTDGSavedDocument& Saved : Documents)
		{
			if (UTDGDocumentDefinition* Document = TDGCatalog::Find<UTDGDocumentDefinition>(Saved.Id))
			{
				Owned.Add({ Document, Saved.bRead });
			}
			else
			{
				UE_LOG(LogTDG, Warning, TEXT("O save cita o documento %s, que não existe mais. Ele ficou de fora."), *Saved.Id.ToString());
			}
		}
		BodyDocuments->Restore(Owned);
	}
}
