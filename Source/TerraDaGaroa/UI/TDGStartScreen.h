// Terra da Garoa

#pragma once

#include "Persistence/TDGSaveFile.h"
#include "UI/TDGChoiceScreen.h"
#include "TDGStartScreen.generated.h"

/** Continuar ou começar, para quem acabou de abrir o jogo. Se o save tem algum problema, é aqui que o jogador fica sabendo. */
UCLASS(Abstract)
class UTDGStartScreen : public UTDGChoiceScreen
{
	GENERATED_BODY()

public:
	virtual bool HandleCommand(ETDGMenuCommand Command) override;

protected:
	virtual TArray<FTDGChoice> FindChoices() override;
	virtual FText DescribeSituation() const override { return Situation; }

private:
	static FText Describe(const TDGSaveFile::FFound& Found);

	FText Situation;
};
