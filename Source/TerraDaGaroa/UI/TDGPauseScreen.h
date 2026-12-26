// Terra da Garoa

#pragma once

#include "UI/TDGChoiceScreen.h"
#include "TDGPauseScreen.generated.h"

/** A pausa: voltar ao jogo, ao último registro ou ao começo, e sair. */
UCLASS(Abstract)
class UTDGPauseScreen : public UTDGChoiceScreen
{
	GENERATED_BODY()

protected:
	virtual TArray<FTDGChoice> FindChoices() override;

	/** O que o jogador veio fazer aqui. */
	virtual FText DescribeSituation() const override;
};
