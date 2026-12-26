// Terra da Garoa

#include "Environment/TDGWorldItem.h"

#include "Components/StaticMeshComponent.h"
#include "Interaction/TDGInteractionChannel.h"
#include "Inventory/TDGInventoryComponent.h"
#include "Inventory/TDGItemDefinition.h"
#include "Persistence/TDGPersistentComponent.h"

#define LOCTEXT_NAMESPACE "TDGEnvironment"

ATDGWorldItem::ATDGWorldItem()
{
	InteractionPriority = 0.2f;
	InteractionLift = 25.f;
	Mesh->SetCollisionResponseToChannel(TDGInteractionChannel, ECR_Ignore);
	Persistent = CreateDefaultSubobject<UTDGPersistentComponent>(TEXT("Persistent"));
}

void ATDGWorldItem::SaveState(FTDGObjectState& State) const
{
	State.Set(TDGState::Taken, bTaken ? 1 : 0);
}

void ATDGWorldItem::LoadState(const FTDGObjectState& State)
{
	bTaken = State.Get(TDGState::Taken) != 0;
	if (bTaken)
	{
		RemoveFromWorld();
	}
}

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

FTDGInteractionResult ATDGWorldItem::HandleInteraction(AActor* Interactor)
{
	UTDGInventoryComponent* Inventory = Interactor ? Interactor->FindComponentByClass<UTDGInventoryComponent>() : nullptr;
	if (!Inventory)
	{
		return FTDGInteractionResult::Refused(FText::GetEmpty());
	}
	if (!Inventory->Add(*Item, Quantity))
	{
		return FTDGInteractionResult::Refused(FText::Format(LOCTEXT("NoRoom", "Não há espaço para: {0}."), Item->DisplayName));
	}
	bTaken = true;
	RemoveFromWorld();
	OnStateChanged.Broadcast(TDGState::Taken);
	return FTDGInteractionResult::Done(FText::Format(LOCTEXT("ItemTaken", "Você pegou: {0}."), Item->DisplayName));
}

#undef LOCTEXT_NAMESPACE
