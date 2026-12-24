// Terra da Garoa

#pragma once

#include "Engine/DataAsset.h"
#include "TDGVisualStyle.generated.h"

/** Quanto do visual de PS1 a imagem tem. Cada estilo é um asset; quem o aplica é ATDGVisualStyleActor. */
UCLASS(BlueprintType)
class UTDGVisualStyle : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Nome mostrado ao jogador. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TDG")
	FText DisplayName;

	/** Altura desejada da imagem, em linhas. A real é a mais próxima que dá pixels do mesmo tamanho. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TDG", meta = (ClampMin = "120", UIMax = "1080"))
	int32 TargetLines = 360;

	/** Níveis de cada canal de cor. O PS1 tinha 32. Zero mantém todas as cores. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TDG", meta = (ClampMin = "0", ClampMax = "256"))
	int32 ColorLevels = 32;

	/** Força do pontilhado que disfarça a falta de cores. Zero deixa faixas visíveis. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TDG", meta = (ClampMin = "0", ClampMax = "1"))
	float Dither = 1.f;

	/** Tremor: linhas da grade em que os vértices se encaixam. Quanto menos, mais tremem. Zero desliga. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TDG", meta = (ClampMin = "0", UIMax = "480"))
	int32 VertexGridLines = 240;

	/** Distorção das texturas em polígonos vistos de lado. 1 é a do PS1, zero desliga. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TDG", meta = (ClampMin = "0", ClampMax = "1"))
	float TextureWarp = 0.5f;
};
