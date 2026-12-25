// Terra da Garoa

#pragma once

#include "GameFramework/Actor.h"
#include "Interaction/TDGInteractable.h"
#include "TDGInteractableActor.generated.h"

class UStaticMeshComponent;

/** Parte comum dos objetos que o jogador usa nos protótipos: malha, texto e destaque. */
UCLASS(Abstract)
class ATDGInteractableActor : public AActor, public ITDGInteractable
{
	GENERATED_BODY()

public:
	ATDGInteractableActor();

	virtual bool CanInteract() const override { return true; }
	virtual FText GetInteractionText() const override { return InteractionText; }
	virtual FVector GetInteractionLocation() const override;
	virtual void SetFocused(bool bFocused) override;

	/** Cada objeto define o seu. A macro existe porque a Unreal precisa instanciar toda UCLASS, até as abstratas. */
	virtual void Interact(AActor* Interactor) override PURE_VIRTUAL(ATDGInteractableActor::Interact, );

	UStaticMeshComponent* GetMesh() const { return Mesh; }

protected:
	/** Malha e material são definidos no Blueprint. O material precisa do parâmetro "Highlight" ou "Glow". */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TDG")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, Category = "TDG")
	FText InteractionText;
};
