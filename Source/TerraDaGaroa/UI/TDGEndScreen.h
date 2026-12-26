// Terra da Garoa

#pragma once

#include "UI/TDGChoiceScreen.h"
#include "TDGEndScreen.generated.h"

/** O fim da partida. Daqui só se volta ao começo ou se sai do jogo. */
UCLASS(Abstract)
class UTDGEndScreen : public UTDGChoiceScreen
{
	GENERATED_BODY()

public:
	/** Chame antes de abrir. */
	void SetEnding(const FText& InEnding) { Ending = InEnding; }

protected:
	virtual TArray<FTDGChoice> FindChoices() override;
	virtual FText DescribeSituation() const override { return Ending; }
	virtual bool HasGameBehind() const override { return false; }

private:
	FText Ending;
};
