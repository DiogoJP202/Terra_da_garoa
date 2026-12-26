// Terra da Garoa

#pragma once

#include "UObject/Interface.h"
#include "TDGInteractable.generated.h"

/** O que aconteceu em uma interação. O objeto diz o que mostrar; quem decide como é a interface. */
USTRUCT(BlueprintType)
struct FTDGInteractionResult
{
	GENERATED_BODY()

	/** Falso quando nada mudou: a porta está trancada, o item não cabe. */
	UPROPERTY(BlueprintReadOnly, Category = "TDG")
	bool bDone = true;

	/** Frase para o jogador. Vazia quando o que aconteceu já se vê. */
	UPROPERTY(BlueprintReadOnly, Category = "TDG")
	FText Message;

	/** O que abrir na tela, como um documento. Nulo na maioria das vezes. */
	UPROPERTY(BlueprintReadOnly, Category = "TDG")
	TObjectPtr<UObject> Show;

	static FTDGInteractionResult Done(const FText& Message = FText::GetEmpty(), UObject* Show = nullptr)
	{
		FTDGInteractionResult Result;
		Result.Message = Message;
		Result.Show = Show;
		return Result;
	}

	static FTDGInteractionResult Refused(const FText& Message)
	{
		FTDGInteractionResult Result;
		Result.bDone = false;
		Result.Message = Message;
		return Result;
	}
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UTDGInteractable : public UInterface
{
	GENERATED_BODY()
};

/**
 * Contrato de tudo com que o jogador interage: porta, interruptor, documento.
 *
 * O objeto não recebe informação de câmera nem de esquema de controle. Se um dia
 * precisar, a regra provavelmente está no lugar errado.
 */
class ITDGInteractable
{
	GENERATED_BODY()

public:
	virtual bool CanInteract() const = 0;

	/** Verbo curto mostrado ao jogador, por exemplo "Abrir porta". */
	virtual FText GetInteractionText() const = 0;

	/** Ponto usado para medir distância e direção. */
	virtual FVector GetInteractionLocation() const = 0;

	/** Somado à nota de quem disputa o foco, que vai de 0 a 1. Zero para quase tudo. */
	virtual float GetInteractionPriority() const { return 0.f; }

	virtual FTDGInteractionResult Interact(AActor* Interactor) = 0;

	/** O jogador escolheu "Usar" um item com este objeto em foco. Nulo quando o objeto não tem o que fazer com ele. */
	virtual TOptional<FTDGInteractionResult> UseItem(AActor* Interactor, FName ItemId) { return {}; }

	/** Liga ou desliga o destaque visual. */
	virtual void SetFocused(bool bFocused) = 0;
};
