// Terra da Garoa

#pragma once

#include "GameFramework/GameModeBase.h"
#include "TDGPrototypeGameMode.generated.h"

/**
 * GameMode dos mapas de protótipo. Só define classes padrão e liga o modo de
 * medição quando o jogo é aberto com -TDGBench=<nome>. Regras de gameplay não
 * entram aqui.
 */
UCLASS()
class ATDGPrototypeGameMode : public AGameModeBase
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
};
