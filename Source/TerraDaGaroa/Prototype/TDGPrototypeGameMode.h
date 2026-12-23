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

private:
	/**
	 * Resolução interna, em porcentagem da tela. 33% de 1080p são 640x360, o único
	 * tamanho medido que cabe na GPU de referência. Provisório: a resolução do jogo
	 * é decisão da fase visual, e por isso não está em Config/.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "TDG", meta = (ClampMin = "10", ClampMax = "100"))
	float InternalResolution = 33.333f;
};
