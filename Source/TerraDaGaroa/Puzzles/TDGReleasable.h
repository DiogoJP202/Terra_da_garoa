// Terra da Garoa

#pragma once

#include "UObject/Interface.h"
#include "TDGReleasable.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UTDGReleasable : public UInterface
{
	GENERATED_BODY()
};

/**
 * Algo que um puzzle solta: uma tranca, um objeto escondido, um telefone sem linha. Pode ser um ator
 * ou um componente. O puzzle não sabe o que é nem o que muda.
 */
class ITDGReleasable
{
	GENERATED_BODY()

public:
	/** Sem ruído, e sem efeito se já estiver solto: ao carregar um save, o puzzle resolvido pede de novo. */
	virtual void Release() = 0;
};
