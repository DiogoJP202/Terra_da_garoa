// Terra da Garoa

#pragma once

#include "CoreMinimal.h"

class AActor;
struct FTDGInteractionResult;

/** O comando "Usar". Junta o inventário, quem carrega e o objeto à frente, para nenhum dos três conhecer os outros. */
namespace TDGItemUse
{
	/** Se não deu certo, nada foi gasto, e a frase diz por quê. Quem gasta o item é quem o recebeu. */
	FTDGInteractionResult Use(AActor& User, int32 Slot);
}
