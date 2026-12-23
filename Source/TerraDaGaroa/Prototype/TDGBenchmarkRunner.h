// Terra da Garoa

#pragma once

#include "GameFramework/Actor.h"
#include "TDGBenchmarkRunner.generated.h"

class ACameraActor;

/**
 * Mede o custo de renderização sempre nas mesmas condições.
 *
 * Percorre as câmeras do mapa que têm a tag "TDGBench" em duas resoluções
 * internas. Para cada combinação espera a imagem estabilizar, grava um CSV e uma
 * captura de tela em Saved/Benchmarks/<nome>/ e, no fim, fecha o jogo.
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
		bool bLowResolution = false;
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

	/** Método de antialiasing da configuração medida, restaurado nos passos em resolução cheia. */
	int32 ConfiguredAntiAliasing = 0;

	FTimerHandle TimerHandle;
};
