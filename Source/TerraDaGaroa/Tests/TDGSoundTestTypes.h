// Terra da Garoa

#pragma once

#include "Sound/TDGNoise.h"
#include "TDGSoundTestTypes.generated.h"

/** Ouvinte de teste: anota o que chega. Em arquivo próprio porque a Unreal exige um cabeçalho para cada UCLASS. */
UCLASS(NotBlueprintable, NotPlaceable)
class UTDGTestListener : public UObject, public ITDGNoiseListener
{
	GENERATED_BODY()

public:
	virtual const AActor* GetEar() const override { return Ear; }
	virtual float GetHearing() const override { return Hearing; }
	virtual void HearNoise(const FTDGHeardNoise& InHeard) override { Heard.Add(InHeard); }

	UPROPERTY()
	TObjectPtr<AActor> Ear;

	float Hearing = 1.5f;
	TArray<FTDGHeardNoise> Heard;
};
