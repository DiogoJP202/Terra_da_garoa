// Terra da Garoa

#pragma once

#include "Interaction/TDGInteractableActor.h"
#include "Persistence/TDGPersistent.h"
#include "TDGDrawer.generated.h"

class UBoxComponent;
class UTDGLockComponent;
class UTDGPersistentComponent;

/**
 * Gaveta de um móvel. Corre para a frente (+X) e leva junto o que tem dentro, que só pode ser pego com
 * ela aberta. O que não couber no inventário continua lá.
 *
 * Com um UTDGPuzzleComponent no Blueprint, quem a solta é um cadeado de números. Sem ele, vale a tranca.
 */
UCLASS()
class ATDGDrawer : public ATDGInteractableActor, public ITDGPersistent
{
	GENERATED_BODY()

public:
	ATDGDrawer();

	virtual bool CanInteract() const override { return !IsActorTickEnabled(); }
	virtual FText GetInteractionText() const override;
	virtual void Tick(float DeltaSeconds) override;

	virtual void SaveState(FTDGObjectState& State) const override;
	virtual void LoadState(const FTDGObjectState& State) override;

	bool IsOpen() const { return bOpen; }
	bool IsEmpty() const;
	UTDGLockComponent* GetLock() const { return Lock; }

	/** Usado por quem monta a gaveta em código, antes de ela aparecer. */
	void SetContents(const TArray<ATDGInteractableActor*>& InContents) { Contents = InContents; }

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual FTDGInteractionResult HandleInteraction(AActor* Interactor) override;
	virtual TOptional<FTDGInteractionResult> HandleItem(AActor* Interactor, FName ItemId) override;

private:
	void Slide(bool bInOpen);
	void PlaceTray();

	/** Mostra ou esconde o que está dentro, e a fechadura. */
	void ShowState();

	/** O móvel, que não se mexe. */
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UStaticMeshComponent> Cabinet;

	/** Espaço livre na frente do móvel, onde só as pessoas esbarram. Sem ele, a gaveta atravessaria o corpo de quem a abre. */
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UBoxComponent> Clearance;

	/** O que corre: a malha da gaveta e o que está dentro dela são filhos daqui. */
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<USceneComponent> Tray;

	/** A fechadura ou o cadeado, à vista enquanto a tranca. Pode ficar sem malha. */
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UStaticMeshComponent> LockMesh;

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UTDGLockComponent> Lock;

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UTDGPersistentComponent> Persistent;

	/** O que está dentro. Ponha cada objeto no lugar com a gaveta fechada: eles vêm junto quando ela abre. */
	UPROPERTY(EditInstanceOnly, Category = "TDG")
	TArray<TObjectPtr<ATDGInteractableActor>> Contents;

	UPROPERTY(EditAnywhere, Category = "TDG")
	FText CloseText;

	/** Texto enquanto um cadeado de números a tranca. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	FText PuzzleText;

	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "5", Units = "cm"))
	float Travel = 38.f;

	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0.05", Units = "s"))
	float SlideSeconds = 0.6f;

	float Extension = 0.f;
	bool bOpen = false;
	TWeakObjectPtr<AActor> MovedBy;
};
