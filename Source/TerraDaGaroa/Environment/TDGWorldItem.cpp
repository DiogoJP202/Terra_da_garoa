// Terra da Garoa

#include "Environment/TDGWorldItem.h"

#include "Components/StaticMeshComponent.h"
#include "Inventory/TDGInventoryComponent.h"
#include "Inventory/TDGItemDefinition.h"

#define LOCTEXT_NAMESPACE "TDGEnvironment"

void ATDGWorldItem::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ShowItem();
}

void ATDGWorldItem::ShowItem()
{
	if (Item && Item->Mesh)
	{
		Mesh->SetStaticMesh(Item->Mesh); // Quem monta o mapa só escolhe o item.
	}
}

void ATDGWorldItem::SetItem(UTDGItemDefinition* InItem, int32 InQuantity)
{
	Item = InItem;
	Quantity = InQuantity;
	ShowItem();
}

FText ATDGWorldItem::GetInteractionText() const
{
	return FText::Format(LOCTEXT("TakeItem", "Pegar: {0}"), Item ? Item->DisplayName : FText::GetEmpty());
}

FTDGInteractionResult ATDGWorldItem::Interact(AActor* Interactor)
{
	UTDGInventoryComponent* Inventory = Interactor ? Interactor->FindComponentByClass<UTDGInventoryComponent>() : nullptr;
	if (!Inventory || !CanInteract())
	{
		return FTDGInteractionResult::Refused(FText::GetEmpty());
	}
	if (!Inventory->Add(*Item, Quantity))
	{
		return FTDGInteractionResult::Refused(FText::Format(LOCTEXT("NoRoom", "Não há espaço para: {0}."), Item->DisplayName));
	}
	bTaken = true;
	RemoveFromWorld();
	return FTDGInteractionResult::Done(FText::Format(LOCTEXT("ItemTaken", "Você pegou: {0}."), Item->DisplayName));
}

#undef LOCTEXT_NAMESPACE
