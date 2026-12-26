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
	return Mesh->Bounds.Origin + FVector(0.0, 0.0, InteractionLift);
}

FTDGInteractionResult ATDGInteractableActor::Interact(AActor* Interactor)
{
	if (bBusy || !CanInteract())
	{
		return FTDGInteractionResult::Refused(FText::GetEmpty());
	}
	TGuardValue<bool> Guard(bBusy, true);
	OnInteractionStarted.Broadcast(Interactor);
	const FTDGInteractionResult Result = HandleInteraction(Interactor);
	if (Result.bDone)
	{
		OnInteractionCompleted.Broadcast(Interactor);
	}
	else
	{
		OnInteractionFailed.Broadcast(Interactor, Result.Message);
	}
	return Result;
}

TOptional<FTDGInteractionResult> ATDGInteractableActor::UseItem(AActor* Interactor, FName ItemId)
{
	if (bBusy || !CanInteract())
	{
		return {};
	}
	TGuardValue<bool> Guard(bBusy, true);
	const TOptional<FTDGInteractionResult> Result = HandleItem(Interactor, ItemId);
	if (Result)
	{
		OnItemUsed.Broadcast(Interactor, ItemId, Result->bDone);
	}
	return Result;
}

void ATDGInteractableActor::SetFocused(bool bFocused)
{
	if (UMaterialInstanceDynamic* Material = Mesh->CreateDynamicMaterialInstance(0))
	{
		// O material das caixas cinza tem um destaque próprio. O do estilo PS1 não tem, mas sabe brilhar.
		Material->SetScalarParameterValue(TEXT("Highlight"), bFocused ? 0.6f : 0.f);
		Material->SetScalarParameterValue(TEXT("Glow"), bFocused ? 0.5f : 0.f);
	}
	(bFocused ? OnFocusGained : OnFocusLost).Broadcast();
}

void ATDGInteractableActor::RemoveFromWorld()
{
	bRemoved = true;
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
}

void ATDGInteractableActor::SetStored(bool bReachable, bool bVisible)
{
	if (!bRemoved)
	{
		SetActorHiddenInGame(!bVisible);
		SetActorEnableCollision(bReachable); // Sem colisão, a esfera de interação não o encontra.
	}
}
