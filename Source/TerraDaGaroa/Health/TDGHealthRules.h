// Terra da Garoa

#pragma once

#include "CoreMinimal.h"
#include "TDGHealthRules.generated.h"

/** Como alguém está, do melhor para o pior. A ordem importa: piorar é aumentar. */
UENUM(BlueprintType)
enum class ETDGCondition : uint8
{
	Stable UMETA(DisplayName = "Estável"),
	Hurt UMETA(DisplayName = "Ferido"),
	Serious UMETA(DisplayName = "Grave"),
	Critical UMETA(DisplayName = "Crítico"),
	Dead UMETA(DisplayName = "Morto")
};

/** Quanto da vida ainda resta quando cada condição começa. 1 é a vida inteira. */
USTRUCT()
struct FTDGConditionLimits
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0", ClampMax = "1"))
	float Hurt = 0.75f;

	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0", ClampMax = "1"))
	float Serious = 0.5f;

	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0", ClampMax = "1"))
	float Critical = 0.25f;
};

namespace TDGHealthRules
{
	/** Procura da pior para a melhor. Com limites fora de ordem, vale a pior que servir. */
	inline ETDGCondition GetCondition(float Part, const FTDGConditionLimits& Limits)
	{
		if (Part <= 0.f)
		{
			return ETDGCondition::Dead;
		}
		if (Part <= Limits.Critical)
		{
			return ETDGCondition::Critical;
		}
		if (Part <= Limits.Serious)
		{
			return ETDGCondition::Serious;
		}
		return Part <= Limits.Hurt ? ETDGCondition::Hurt : ETDGCondition::Stable;
	}
}
