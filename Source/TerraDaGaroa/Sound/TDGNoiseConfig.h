// Terra da Garoa

#pragma once

#include "Engine/DataAsset.h"
#include "Sound/TDGNoise.h"
#include "TDGNoiseConfig.generated.h"

class USoundBase;

/** Um tipo de ruído: até onde vai e o que quem joga ouve. */
USTRUCT(BlueprintType)
struct FTDGNoiseEntry
{
	GENERATED_BODY()

	/** Distância em que ele some, em silêncio e sem nada no caminho. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0", Units = "m"))
	float Reach = 0.f;

	/** Vazio não toca nada, mas a criatura continua ouvindo. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	TObjectPtr<USoundBase> Sound;
};

/** Tabela de ruídos do jogo. Fica em um Data Asset para ser ajustada sem recompilar. */
UCLASS(BlueprintType)
class UTDGNoiseConfig : public UDataAsset
{
	GENERATED_BODY()

public:
	UTDGNoiseConfig();

	const FTDGNoiseEntry* Find(ETDGNoiseKind Kind) const { return Noises.Find(Kind); }

private:
	UPROPERTY(EditAnywhere, Category = "TDG")
	TMap<ETDGNoiseKind, FTDGNoiseEntry> Noises;
};
