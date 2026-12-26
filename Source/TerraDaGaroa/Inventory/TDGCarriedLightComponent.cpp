// Terra da Garoa

#include "Inventory/TDGCarriedLightComponent.h"

#include "GameFramework/Actor.h"
#include "Inventory/TDGInventoryComponent.h"
#include "Inventory/TDGItemDefinition.h"

UTDGCarriedLightComponent::UTDGCarriedLightComponent()
{
	SetVisibility(false);
	SetCastShadows(false); // Uma sombra que anda com o jogador custaria um mapa de sombra por quadro.
}

void UTDGCarriedLightComponent::BeginPlay()
{
	Super::BeginPlay();
	if (UTDGInventoryComponent* Inventory = GetOwner()->FindComponentByClass<UTDGInventoryComponent>())
	{
		Inventory->OnChanged.AddUObject(this, &UTDGCarriedLightComponent::Follow);
	}
	Follow();
}

void UTDGCarriedLightComponent::Follow()
{
	const UTDGInventoryComponent* Inventory = GetOwner()->FindComponentByClass<UTDGInventoryComponent>();
	SetVisibility(Item && Inventory && Inventory->GetEquipped() == Item);
}
