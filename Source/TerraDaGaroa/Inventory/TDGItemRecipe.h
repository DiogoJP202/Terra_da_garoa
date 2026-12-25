// Terra da Garoa

#pragma once

#include "Data/TDGDefinition.h"
#include "TDGItemRecipe.generated.h"

class UTDGItemDefinition;

/** Dois itens que juntos viram um terceiro. Só acontece inteira: se o resultado não couber, nada é gasto. */
UCLASS()
class UTDGItemRecipe : public UTDGDefinition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	TObjectPtr<UTDGItemDefinition> First;

	UPROPERTY(EditDefaultsOnly, Category = "TDG", meta = (ClampMin = "1"))
	int32 FirstQuantity = 1;

	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	TObjectPtr<UTDGItemDefinition> Second;

	UPROPERTY(EditDefaultsOnly, Category = "TDG", meta = (ClampMin = "1"))
	int32 SecondQuantity = 1;

	/** Só vale escolhendo o primeiro e depois o segundo, como "óleo na dobradiça". */
	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	bool bOrdered = false;

	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	TObjectPtr<UTDGItemDefinition> Result;

	UPROPERTY(EditDefaultsOnly, Category = "TDG", meta = (ClampMin = "1"))
	int32 ResultQuantity = 1;

	/** Frase para o jogador quando dá certo. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	FText Message;

	bool Uses(const UTDGItemDefinition& Item) const { return First == &Item || Second == &Item; }

	/** Os itens escolhidos, nesta ordem, servem? */
	bool Accepts(const UTDGItemDefinition* A, const UTDGItemDefinition* B) const
	{
		return A && B && Result && ((First == A && Second == B) || (!bOrdered && First == B && Second == A));
	}
};
