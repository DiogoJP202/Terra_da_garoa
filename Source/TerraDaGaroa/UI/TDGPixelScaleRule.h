// Terra da Garoa

#pragma once

#include "Engine/DPICustomScalingRule.h"
#include "TDGPixelScaleRule.generated.h"

/**
 * As telas são desenhadas em 640x360 e ampliadas um número inteiro de vezes: 2 em 720p, 3 em
 * 1080p e 4 em 1440p. Com uma escala quebrada, os pixels das texturas teriam tamanhos diferentes.
 */
UCLASS()
class UTDGPixelScaleRule : public UDPICustomScalingRule
{
	GENERATED_BODY()

public:
	static constexpr int32 Width = 640;
	static constexpr int32 Height = 360;

	virtual float GetDPIScaleBasedOnSize(FIntPoint Size) const override
	{
		return static_cast<float>(FMath::Max(1, FMath::Min(Size.X / Width, Size.Y / Height)));
	}
};
