// Terra da Garoa

#include "Prototype/TDGBenchmarkRunner.h"

#include "Camera/CameraActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/Paths.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "RHI.h"
#include "TerraDaGaroa.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace TDGBenchmark
{
	const FName CameraTag(TEXT("TDGBench"));

	// Carregamento do mapa e compilação de shaders e PSOs acontecem nesta espera.
	constexpr float InitialWarmup = 8.f;

	// Efeitos temporais (Lumen, TSR) acumulam vários quadros antes de estabilizar.
	constexpr float StepWarmup = 3.f;
	constexpr float CaptureSeconds = 5.f;
	constexpr float ScreenshotSeconds = 1.f;
}

void ATDGBenchmarkRunner::Start(const FString& InName)
{
	OutputFolder = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Benchmarks") / InName);

	TArray<ACameraActor*> Cameras;
	for (TActorIterator<ACameraActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TDGBenchmark::CameraTag) && It->Tags.Num() > 1)
		{
			Cameras.Add(*It);
		}
	}
	// A ordem dos atores no mapa não é garantida, e a comparação exige a mesma sequência.
	Cameras.Sort([](const ACameraActor& A, const ACameraActor& B) { return A.Tags[1].LexicalLess(B.Tags[1]); });

	for (const bool bLowResolution : { false, true })
	{
		for (ACameraActor* Camera : Cameras)
		{
			FStep& Step = Steps.AddDefaulted_GetRef();
			Step.Camera = Camera;
			Step.bLowResolution = bLowResolution;
			Step.FileName = FString::Printf(TEXT("%s_%s"), *Camera->Tags[1].ToString(), bLowResolution ? TEXT("033") : TEXT("100"));
		}
	}

	// Sem limite de quadros: um limitador esconderia a diferença entre configurações.
	RunConsoleCommand(TEXT("t.MaxFPS 0"));
	RunConsoleCommand(TEXT("r.VSync 0"));
	RunConsoleCommand(TEXT("DisableAllScreenMessages"));

	const IConsoleVariable* AntiAliasing = IConsoleManager::Get().FindConsoleVariable(TEXT("r.AntiAliasingMethod"));
	ConfiguredAntiAliasing = AntiAliasing ? AntiAliasing->GetInt() : 0;

	if (APlayerController* Player = GetWorld()->GetFirstPlayerController())
	{
		// O personagem e a interface não fazem parte do que está sendo medido.
		Player->bAutoManageActiveCameraTarget = false;
		Player->DisableInput(Player);
		if (Player->GetPawn())
		{
			Player->GetPawn()->SetActorHiddenInGame(true);
		}
		if (Player->GetHUD())
		{
			Player->GetHUD()->bShowHUD = false;
		}
	}

	UE_LOG(LogTDG, Display, TEXT("Medição '%s': %d passos, GPU '%s', antialiasing %d."), *InName, Steps.Num(), *GRHIAdapterName, ConfiguredAntiAliasing);
	WaitThen(TDGBenchmark::InitialWarmup, &ATDGBenchmarkRunner::BeginStep);
}

void ATDGBenchmarkRunner::BeginStep()
{
	APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (!Steps.IsValidIndex(StepIndex) || !Player)
	{
		Finish();
		return;
	}

	const FStep& Step = Steps[StepIndex];
	Player->SetViewTarget(Step.Camera.Get());

	// A resolução baixa simula o caminho provável do visual PSX: 640x360 ampliado
	// sem filtro e sem antialiasing temporal, que borraria os pixels.
	RunConsoleCommand(Step.bLowResolution ? TEXT("r.ScreenPercentage 33.333") : TEXT("r.ScreenPercentage 100"));
	RunConsoleCommand(*FString::Printf(TEXT("r.AntiAliasingMethod %d"), Step.bLowResolution ? 0 : ConfiguredAntiAliasing));
	RunConsoleCommand(Step.bLowResolution ? TEXT("r.Upscale.Quality 0") : TEXT("r.Upscale.Quality 3"));

	WaitThen(TDGBenchmark::StepWarmup, &ATDGBenchmarkRunner::BeginCapture);
}

void ATDGBenchmarkRunner::BeginCapture()
{
#if CSV_PROFILER
	FCsvProfiler::Get()->BeginCapture(-1, OutputFolder, Steps[StepIndex].FileName + TEXT(".csv"));
#else
	UE_LOG(LogTDG, Error, TEXT("Esta build não inclui o CSV Profiler. Use Development."));
#endif
	WaitThen(TDGBenchmark::CaptureSeconds, &ATDGBenchmarkRunner::EndCapture);
}

void ATDGBenchmarkRunner::EndCapture()
{
#if CSV_PROFILER
	FCsvProfiler::Get()->EndCapture();
#endif
	// Só depois da medição, porque ler a tela de volta trava a GPU por um instante.
	FScreenshotRequest::RequestScreenshot(OutputFolder / Steps[StepIndex].FileName + TEXT(".png"), false, false);
	WaitThen(TDGBenchmark::ScreenshotSeconds, &ATDGBenchmarkRunner::FinishStep);
}

void ATDGBenchmarkRunner::FinishStep()
{
	++StepIndex;
	BeginStep();
}

void ATDGBenchmarkRunner::Finish()
{
	UE_LOG(LogTDG, Display, TEXT("Medição concluída: %d de %d passos em %s"), StepIndex, Steps.Num(), *OutputFolder);
	UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
}

void ATDGBenchmarkRunner::RunConsoleCommand(const TCHAR* Command) const
{
	UKismetSystemLibrary::ExecuteConsoleCommand(this, Command);
}

void ATDGBenchmarkRunner::WaitThen(float Seconds, void (ATDGBenchmarkRunner::*Next)())
{
	GetWorldTimerManager().SetTimer(TimerHandle, this, Next, Seconds, false);
}
