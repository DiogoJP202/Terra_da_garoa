// Terra da Garoa

#pragma once

#include "Components/ActorComponent.h"
#include "Interaction/TDGInteractable.h"
#include "Persistence/TDGPersistent.h"
#include "TDGPuzzleComponent.generated.h"

class USoundBase;
class UTDGDefinition;
class UTDGDocumentDefinition;

UENUM(BlueprintType)
enum class ETDGPuzzleState : uint8
{
	/** Falta alguma condição. */
	Inactive,
	Available,
	/** Alguém já tentou e errou. */
	InProgress,
	Solved,
	/** Fora de uso, sem ter sido resolvido. */
	Disabled
};

/** Algo que precisa ser verdade antes de tentar. Preencha só o que interessa: vale tudo o que estiver preenchido. */
USTRUCT()
struct FTDGPuzzleCondition
{
	GENERATED_BODY()

	/** O jogador precisa ter este item, papel ou pista. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	TObjectPtr<UTDGDefinition> Owned;

	/** Este objeto do mapa precisa estar no estado de nome Name, como Open ou Taken. Ele precisa ser dos que o save lembra. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	TObjectPtr<AActor> Object;

	/** Com um objeto, o nome do estado. Sem objeto, algo que já aconteceu, como o ID de outro puzzle. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	FName Name;

	/** O que o jogador lê enquanto isto faltar. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	FText Missing;

	bool IsMet(const AActor* Who, const UWorld& World) const;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FTDGPuzzleSolvedEvent, bool, bJustNow);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FTDGPuzzleMissedEvent, const FString&, Given);

/**
 * Um puzzle: o que é preciso para tentar, a resposta certa e o que muda no mundo quando alguém acerta.
 *
 * Quem recebe a resposta é outro, como o cadeado de uma gaveta ou o disco de um telefone. Todos entregam
 * a resposta inteira em Submit. As consequências acontecem uma vez, e voltam com o save sem se repetir.
 */
UCLASS(ClassGroup = (TDG), meta = (BlueprintSpawnableComponent))
class UTDGPuzzleComponent : public UActorComponent, public ITDGPersistent
{
	GENERATED_BODY()

public:
	/** Calculado na hora, a partir das condições. Não há um valor guardado para ficar velho. */
	ETDGPuzzleState GetState(const AActor* Who) const;
	bool IsSolved() const { return bSolved; }

	/** Falso se já foi resolvido, está fora de uso ou falta algo. OutWhyNot diz o que falta. */
	bool CanTry(const AActor* Who, FText& OutWhyNot) const;

	/** Uma tentativa: os números na ordem ou o ID de um item. Maiúsculas não importam. */
	FTDGInteractionResult Submit(const FString& Given, AActor* Who);

	/** Tira de uso, ou devolve. Quem já resolveu não perde nada. */
	void SetEnabled(bool bEnabled) { bDisabled = !bEnabled; }

	/** De quantos números é o cadeado. */
	int32 GetLength() const { return Answer.Len(); }

	/** A última tentativa. Um cadeado fica nos números em que foi deixado. */
	const FString& GetLastGiven() const { return LastGiven; }

	FName GetPuzzleId() const { return PuzzleId; }

	/** Usado por quem monta o puzzle em código. */
	void Setup(FName Id, const FString& InAnswer, const TArray<FTDGPuzzleCondition>& InConditions, const TArray<AActor*>& InReleases, UTDGDocumentDefinition* InReveals);

	/** Para luz, animação e efeito no Blueprint. Ao carregar um save vem de novo, com bJustNow falso: ponha a cena no lugar, sem som. */
	UPROPERTY(BlueprintAssignable, Category = "TDG")
	FTDGPuzzleSolvedEvent OnSolved;

	UPROPERTY(BlueprintAssignable, Category = "TDG")
	FTDGPuzzleMissedEvent OnMissed;

	virtual void SaveState(FTDGObjectState& State) const override;
	virtual void LoadState(const FTDGObjectState& State) override;

private:
	/** Solta o próprio ator e os da lista. */
	void ReleaseAll();

	/** Único no jogo. É como os outros puzzles, e outros mapas, sabem que este foi resolvido. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	FName PuzzleId;

	UPROPERTY(EditAnywhere, Category = "TDG")
	TArray<FTDGPuzzleCondition> Conditions;

	/** Os números, na ordem, ou o ID de um item. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	FString Answer;

	UPROPERTY(EditAnywhere, Category = "TDG")
	FText WrongText;

	UPROPERTY(EditAnywhere, Category = "TDG")
	FText SolvedText;

	/** O que ele solta além do próprio ator: uma porta, um item escondido. */
	UPROPERTY(EditInstanceOnly, Category = "TDG")
	TArray<TObjectPtr<AActor>> Releases;

	/** O papel ou a pista que quem resolve ganha. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	TObjectPtr<UTDGDocumentDefinition> Reveals;

	/** Só o jogador ouve. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	TObjectPtr<USoundBase> SolvedSound;

	FString LastGiven;
	bool bSolved = false;
	bool bTried = false;
	bool bDisabled = false;
};
