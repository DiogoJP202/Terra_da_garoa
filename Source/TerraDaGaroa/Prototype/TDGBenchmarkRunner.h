// Terra da Garoa

#pragma once

#include "GameFramework/Actor.h"
#include "TDGBenchmarkRunner.generated.h"

class ACameraActor;
class ATDGVisualStyleActor;
class UTDGVisualStyle;

/**
 * Mede o custo de renderização sempre nas mesmas condições.
 *
 * Percorre as câmeras do mapa que têm a tag "TDGBench" nas duas alturas de imagem
 * em avaliação, com o estilo visual do mapa. Para cada combinação espera a imagem
 * estabilizar, grava um CSV e uma captura de tela em Saved/Benchmarks/<nome>/ e, no
 * fim, fecha o jogo. A tela cheia ficou de fora: já se sabe que não cabe (D-006).
 *
 * A segunda tag da câmera (por exemplo "Z1") dá nome aos arquivos.
 */
UCLASS(NotBlueprintable, NotPlaceable)
class ATDGBenchmarkRunner : public AActor
{
	GENERATED_BODY()

public:
	void Start(const FString& InName);

private:
	struct FStep
	{
		TWeakObjectPtr<ACameraActor> Camera;
		FString FileName;
		int32 Lines = 0;
	};

	void BeginStep();
	void BeginCapture();
	void EndCapture();
	void FinishStep();
	void Finish();

	void RunConsoleCommand(const TCHAR* Command) const;
	void WaitThen(float Seconds, void (ATDGBenchmarkRunner::*Next)());

	FString OutputFolder;
	TArray<FStep> Steps;
	int32 StepIndex = 0;

	TWeakObjectPtr<ATDGVisualStyleActor> StyleActor;

	/** Cópia do estilo do mapa, para mudar a altura da imagem sem alterar o asset. */
	UPROPERTY()
	TObjectPtr<UTDGVisualStyle> Style;

	FTimerHandle TimerHandle;
};
