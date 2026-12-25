// Terra da Garoa

#include "Interaction/TDGInteractableActor.h"

#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

ATDGInteractableActor::ATDGInteractableActor()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(GetRootComponent());
	Mesh->SetMobility(EComponentMobility::Movable);

	// WorldDynamic é o canal que a esfera de interação procura.
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Mesh->SetGenerateOverlapEvents(true);
}

FVector ATDGInteractableActor::GetInteractionLocation() const
{
	return Mesh->Bounds.Origin;
}

void ATDGInteractableActor::SetFocused(bool bFocused)
{
	if (UMaterialInstanceDynamic* Material = Mesh->CreateDynamicMaterialInstance(0))
	{
		// O material das caixas cinza tem um destaque próprio. O do estilo PS1 não tem, mas sabe brilhar.
		Material->SetScalarParameterValue(TEXT("Highlight"), bFocused ? 0.6f : 0.f);
		Material->SetScalarParameterValue(TEXT("Glow"), bFocused ? 0.5f : 0.f);
	}
}

void ATDGInteractableActor::RemoveFromWorld()
{
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
}
