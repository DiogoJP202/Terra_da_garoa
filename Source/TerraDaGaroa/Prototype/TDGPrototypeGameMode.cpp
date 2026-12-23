// Terra da Garoa

#include "Prototype/TDGPrototypeGameMode.h"

#include "Engine/World.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Prototype/TDGBenchmarkRunner.h"

void ATDGPrototypeGameMode::BeginPlay()
{
	Super::BeginPlay();

	FString BenchmarkName;
	if (FParse::Value(FCommandLine::Get(), TEXT("TDGBench="), BenchmarkName))
	{
		ATDGBenchmarkRunner* Runner = GetWorld()->SpawnActor<ATDGBenchmarkRunner>();
		Runner->Start(BenchmarkName);
		return; // A medição controla a própria resolução.
	}

	// Ampliação sem filtro: pixels nítidos em vez de imagem borrada.
	UKismetSystemLibrary::ExecuteConsoleCommand(this, FString::Printf(TEXT("r.ScreenPercentage %f"), InternalResolution));
	UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("r.Upscale.Quality 0"));
}
