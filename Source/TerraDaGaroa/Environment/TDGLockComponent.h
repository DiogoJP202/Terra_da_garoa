// Terra da Garoa

#pragma once

#include "Components/ActorComponent.h"
#include "Interaction/TDGInteractable.h"
#include "Persistence/TDGPersistent.h"
#include "Puzzles/TDGReleasable.h"
#include "TDGLockComponent.generated.h"

class UTDGItemDefinition;

/** O que impede algo de abrir. Se está aberto ou fechado é outra pergunta, e quem responde é a porta ou a gaveta. */
UENUM(BlueprintType)
enum class ETDGLockState : uint8
{
	Free UMETA(DisplayName = "Livre"),
	/** Abre com a chave, com um puzzle ou com algo que já aconteceu. */
	Locked UMETA(DisplayName = "Trancada"),
	/** Tem um trinco de um lado só. Quem está desse lado a solta com a mão. */
	Bolted UMETA(DisplayName = "Trinco de um lado"),
	/** Há algo do outro lado. Só um puzzle a solta. */
	Blocked UMETA(DisplayName = "Bloqueada"),
	/** Quebrada. Nunca abre. */
	Inoperable UMETA(DisplayName = "Não funciona")
};

/**
 * Tranca de uma porta ou gaveta. Diz se abre, por que não abre e o que a solta. Solta uma vez, fica solta.
 *
 * Não move nada: o dono pergunta com Try antes de abrir. Forçar e girar a chave fazem ruído, e a criatura ouve.
 */
UCLASS(ClassGroup = (TDG), meta = (BlueprintSpawnableComponent))
class UTDGLockComponent : public UActorComponent, public ITDGPersistent, public ITDGReleasable
{
	GENERATED_BODY()

public:
	UTDGLockComponent();

	ETDGLockState GetState() const { return State; }
	bool IsFree() const { return State == ETDGLockState::Free; }

	/** Alguém já forçou e ela não abriu: o jogador sabe que há uma tranca aqui. */
	bool WasForced() const { return bForced; }

	/**
	 * Alguém tentou abrir com a mão. Se levar a chave certa, ou estiver do lado do trinco, a tranca se solta
	 * agora, e abrir fica para o próximo toque. Concluído quer dizer que ela está livre.
	 */
	FTDGInteractionResult Try(AActor& By);

	/** Alguém escolheu este item para ela. Vazio se o item não tem nada a ver com trancas. */
	TOptional<FTDGInteractionResult> UseItem(AActor& By, FName ItemId);

	/** Uma tranca quebrada continua quebrada. */
	virtual void Release() override;

	virtual void SaveState(FTDGObjectState& Saved) const override;
	virtual void LoadState(const FTDGObjectState& Saved) override;

	/** Usado por quem monta a tranca em código. */
	void Setup(ETDGLockState InState, UTDGItemDefinition* InKey = nullptr, bool bInConsumesKey = false);

	/** As frases de uma porta não servem a uma gaveta. */
	void SetTexts(const FText& InLocked, const FText& InUnlocked);

	const UTDGItemDefinition* GetKey() const { return Key; }
	bool ConsumesKey() const { return bConsumesKey; }

	FSimpleMulticastDelegate OnChanged;

private:
	void SetState(ETDGLockState NewState);
	FTDGInteractionResult TurnKey(AActor& By);

	/** Solta com a mão, com ruído. */
	FTDGInteractionResult Open(AActor& By, const FText& Text);

	/** Alguém forçou e não abriu. */
	FTDGInteractionResult Hold(AActor& By, const FText& Text);
	bool IsOnBoltSide(const AActor& By) const;

	UPROPERTY(EditAnywhere, Category = "TDG")
	ETDGLockState State = ETDGLockState::Free;

	/** O item que a solta. Pode não ser uma chave: um pé de cabra também serve. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (EditCondition = "State == ETDGLockState::Locked"))
	TObjectPtr<UTDGItemDefinition> Key;

	/** A chave some depois de usada. Não marque se ela abre mais de uma porta: um teste reprova. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (EditCondition = "State == ETDGLockState::Locked"))
	bool bConsumesKey = false;

	/** Algo que já aconteceu e a deixa livre, como o ID de um puzzle de outro mapa. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (EditCondition = "State == ETDGLockState::Locked"))
	FName FreeAfter;

	/** O trinco fica do lado da frente (+X) do objeto. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (EditCondition = "State == ETDGLockState::Bolted"))
	bool bBoltInFront = false;

	UPROPERTY(EditAnywhere, Category = "TDG|Text")
	FText LockedText;

	UPROPERTY(EditAnywhere, Category = "TDG|Text")
	FText UnlockedText;

	UPROPERTY(EditAnywhere, Category = "TDG|Text")
	FText WrongKeyText;

	UPROPERTY(EditAnywhere, Category = "TDG|Text")
	FText BoltedText;

	UPROPERTY(EditAnywhere, Category = "TDG|Text")
	FText UnboltedText;

	UPROPERTY(EditAnywhere, Category = "TDG|Text")
	FText BlockedText;

	UPROPERTY(EditAnywhere, Category = "TDG|Text")
	FText InoperableText;

	bool bForced = false;
};
