// Terra da Garoa

#pragma once

#include "UObject/Interface.h"
#include "TDGInteractable.generated.h"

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

	virtual void Interact(AActor* Interactor) = 0;

	/** Liga ou desliga o destaque visual. */
	virtual void SetFocused(bool bFocused) = 0;
};
