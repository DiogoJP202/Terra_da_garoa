// Terra da Garoa

#include "Prototype/TDGPrototypeInteractable.h"

#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

ATDGPrototypeInteractable::ATDGPrototypeInteractable()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(GetRootComponent());
	Mesh->SetMobility(EComponentMobility::Movable);

	// WorldDynamic é o canal que a esfera de interação procura.
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Mesh->SetGenerateOverlapEvents(true);
}

FVector ATDGPrototypeInteractable::GetInteractionLocation() const
{
	return Mesh->Bounds.Origin;
}

void ATDGPrototypeInteractable::SetFocused(bool bFocused)
{
	if (UMaterialInstanceDynamic* Material = Mesh->CreateDynamicMaterialInstance(0))
	{
		Material->SetScalarParameterValue(TEXT("Highlight"), bFocused ? 0.6f : 0.f);
	}
}
