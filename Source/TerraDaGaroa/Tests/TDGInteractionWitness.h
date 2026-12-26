// Terra da Garoa

#pragma once

#include "Health/TDGHealthComponent.h"
#include "Interaction/TDGInteractableActor.h"
#include "Puzzles/TDGPuzzleComponent.h"
#include "TDGInteractionWitness.generated.h"

/** Objeto de teste: responde do jeito que o teste pedir. */
UCLASS(NotBlueprintable, HideDropdown)
class ATDGTestInteractable : public ATDGInteractableActor
{
	GENERATED_BODY()

public:
	virtual bool CanInteract() const override { return !bClosed; }

	bool bClosed = false;
	bool bRefuses = false;
	int32 Times = 0;

protected:
	virtual FTDGInteractionResult HandleInteraction(AActor*) override
	{
		if (bRefuses)
		{
			return FTDGInteractionResult::Refused(FText::FromString(TEXT("Não")));
		}
		++Times;
		OnStateChanged.Broadcast(TDGState::On);
		return FTDGInteractionResult::Done();
	}

	virtual TOptional<FTDGInteractionResult> HandleItem(AActor*, FName ItemId) override
	{
		if (!ItemId.ToString().EndsWith(TEXT("Key")))
		{
			return {};
		}
		return ItemId == TEXT("Key") ? FTDGInteractionResult::Done() : FTDGInteractionResult::Refused(FText::FromString(TEXT("Não serve")));
	}
};

/** Anota os avisos de um objeto, na ordem em que chegam. No jogo, quem os recebe é um Blueprint. */
UCLASS(NotBlueprintable, HideDropdown)
class UTDGInteractionWitness : public UObject
{
	GENERATED_BODY()

public:
	void Watch(ATDGInteractableActor& InObject)
	{
		Object = &InObject;
		Object->OnInteractionStarted.AddDynamic(this, &UTDGInteractionWitness::HearStart);
		Object->OnInteractionCompleted.AddDynamic(this, &UTDGInteractionWitness::HearEnd);
		Object->OnInteractionFailed.AddDynamic(this, &UTDGInteractionWitness::HearRefusal);
		Object->OnItemUsed.AddDynamic(this, &UTDGInteractionWitness::HearItem);
		Object->OnFocusGained.AddDynamic(this, &UTDGInteractionWitness::HearFocus);
		Object->OnFocusLost.AddDynamic(this, &UTDGInteractionWitness::HearFocusLost);
		Object->OnStateChanged.AddDynamic(this, &UTDGInteractionWitness::HearState);
	}

	void Watch(UTDGPuzzleComponent& Puzzle)
	{
		Puzzle.OnSolved.AddDynamic(this, &UTDGInteractionWitness::HearSolved);
		Puzzle.OnMissed.AddDynamic(this, &UTDGInteractionWitness::HearMissed);
	}

	void Watch(UTDGHealthComponent& Health) { Health.OnIncapacitated.AddDynamic(this, &UTDGInteractionWitness::HearFall); }

	TArray<FString> Told;

	/** Usa o objeto de novo dentro do próprio aviso. */
	bool bInsists = false;

private:
	UFUNCTION()
	void HearStart(AActor* Interactor)
	{
		Told.Add(TEXT("começo"));
		if (bInsists)
		{
			Object->Interact(Interactor);
		}
	}

	UFUNCTION()
	void HearEnd(AActor* Interactor)
	{
		Told.Add(TEXT("fim"));
		if (bInsists)
		{
			Object->Interact(Interactor);
		}
	}

	UFUNCTION()
	void HearRefusal(AActor* Interactor, const FText& Reason) { Told.Add(TEXT("recusa ") + Reason.ToString()); }

	UFUNCTION()
	void HearItem(AActor* Interactor, FName ItemId, bool bDone) { Told.Add(FString::Printf(TEXT("item %s %s"), *ItemId.ToString(), bDone ? TEXT("sim") : TEXT("não"))); }

	UFUNCTION()
	void HearFocus() { Told.Add(TEXT("foco")); }

	UFUNCTION()
	void HearFocusLost() { Told.Add(TEXT("sem foco")); }

	UFUNCTION()
	void HearState(FName State) { Told.Add(TEXT("estado ") + State.ToString()); }

	UFUNCTION()
	void HearSolved(bool bJustNow) { Told.Add(bJustNow ? TEXT("resolvido agora") : TEXT("já resolvido")); }

	UFUNCTION()
	void HearMissed(const FString& Given) { Told.Add(TEXT("errou ") + Given); }

	UFUNCTION()
	void HearFall(bool bDown) { Told.Add(bDown ? TEXT("caiu") : TEXT("levantou")); }

	UPROPERTY()
	TObjectPtr<ATDGInteractableActor> Object;
};
