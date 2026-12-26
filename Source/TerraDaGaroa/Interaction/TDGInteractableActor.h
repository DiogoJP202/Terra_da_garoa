// Terra da Garoa

#pragma once

#include "GameFramework/Actor.h"
#include "Interaction/TDGInteractable.h"
#include "TDGInteractableActor.generated.h"

class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FTDGInteractableFocusEvent);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FTDGInteractionEvent, AActor*, Interactor);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FTDGInteractionFailedEvent, AActor*, Interactor, const FText&, Reason);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FTDGItemUsedEvent, AActor*, Interactor, FName, ItemId, bool, bDone);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FTDGInteractableStateEvent, FName, State);

/**
 * Parte comum dos objetos que o jogador usa: malha, texto, destaque e avisos para o Blueprint.
 *
 * Cada classe responde em HandleInteraction e HandleItem. Conferir se o objeto aceita interação,
 * impedir que um toque valha por dois e avisar o que aconteceu são trabalho desta, para todas.
 */
UCLASS(Abstract)
class ATDGInteractableActor : public AActor, public ITDGInteractable
{
	GENERATED_BODY()

public:
	ATDGInteractableActor();

	virtual bool CanInteract() const override { return true; }
	virtual FText GetInteractionText() const override { return InteractionText; }
	virtual FVector GetInteractionLocation() const override;
	virtual float GetInteractionPriority() const override { return InteractionPriority; }
	virtual void SetFocused(bool bFocused) override;

	virtual FTDGInteractionResult Interact(AActor* Interactor) override final;
	virtual TOptional<FTDGInteractionResult> UseItem(AActor* Interactor, FName ItemId) override final;

	UStaticMeshComponent* GetMesh() const { return Mesh; }

	/**
	 * Para quem guarda este objeto dentro de si, como uma gaveta: se dá para alcançar e se dá para ver.
	 * O que já foi levado não volta.
	 */
	void SetStored(bool bReachable, bool bVisible);

	/** Já foi levado. Continua no mapa só para o save saber dele. */
	bool IsRemoved() const { return bRemoved; }

	// Para som, luz e efeito no Blueprint. Nenhuma regra do jogo pode depender destes avisos.

	/** Antes de qualquer coisa mudar. */
	UPROPERTY(BlueprintAssignable, Category = "TDG")
	FTDGInteractionEvent OnInteractionStarted;

	UPROPERTY(BlueprintAssignable, Category = "TDG")
	FTDGInteractionEvent OnInteractionCompleted;

	/** O objeto recusou, por exemplo por estar trancado. A frase é a que o jogador lê. */
	UPROPERTY(BlueprintAssignable, Category = "TDG")
	FTDGInteractionFailedEvent OnInteractionFailed;

	/** Usaram um item neste objeto. bDone é falso quando não era o item certo. */
	UPROPERTY(BlueprintAssignable, Category = "TDG")
	FTDGItemUsedEvent OnItemUsed;

	UPROPERTY(BlueprintAssignable, Category = "TDG")
	FTDGInteractableFocusEvent OnFocusGained;

	UPROPERTY(BlueprintAssignable, Category = "TDG")
	FTDGInteractableFocusEvent OnFocusLost;

	/** Mudou de estado, por ter sido usado ou por outro motivo. Os nomes estão em TDGState. */
	UPROPERTY(BlueprintAssignable, Category = "TDG")
	FTDGInteractableStateEvent OnStateChanged;

protected:
	/** O que o objeto faz ao ser usado. Só é chamado quando CanInteract permite. */
	virtual FTDGInteractionResult HandleInteraction(AActor* Interactor) PURE_VIRTUAL(ATDGInteractableActor::HandleInteraction, return {};);

	/** O que faz com um item. Vazio quando não tem o que fazer com ele, e nada é gasto. */
	virtual TOptional<FTDGInteractionResult> HandleItem(AActor* Interactor, FName ItemId) { return {}; }

	/** Some de vista e deixa de existir para a colisão. O ator continua no mapa, para o save saber dele. */
	void RemoveFromWorld();

	/** Malha e material são definidos no Blueprint. O material precisa do parâmetro "Highlight" ou "Glow". */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TDG")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, Category = "TDG")
	FText InteractionText;

	/** Vantagem na disputa pelo foco. Um papel sobre a mesa precisa dela contra o móvel, que está sempre mais perto. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0", ClampMax = "1"))
	float InteractionPriority = 0.f;

	/** Quanto o ponto de interação fica acima da malha. Do peito, a quina de um balcão esconderia o que está deitado nele. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (Units = "cm"))
	float InteractionLift = 0.f;

private:
	bool bRemoved = false;

	/** Um Blueprint que usa o objeto dentro de um aviso dele não pode começar tudo de novo. */
	bool bBusy = false;
};

/** Nomes de estado avisados em OnStateChanged. */
namespace TDGState
{
	inline const FName Open(TEXT("Open"));
	inline const FName Closed(TEXT("Closed"));
	inline const FName On(TEXT("On"));
	inline const FName Off(TEXT("Off"));
	inline const FName Taken(TEXT("Taken"));
	inline const FName Unlocked(TEXT("Unlocked"));
}
