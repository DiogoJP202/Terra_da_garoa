// Terra da Garoa

#include "Prototype/TDGPrototypeGameMode.h"

#include "Engine/World.h"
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
	}
}
