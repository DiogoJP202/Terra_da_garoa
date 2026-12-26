// Terra da Garoa

#include "Prototype/TDGBenchmarkRunner.h"

#include "Camera/CameraActor.h"
#include "Components/CapsuleComponent.h"
#include "Enemy/TDGEnemy.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Persistence/TDGSaveSubsystem.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "RHI.h"
#include "Sound/TDGSoundSubsystem.h"
#include "TerraDaGaroa.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "Visual/TDGVisualStyle.h"
#include "Visual/TDGVisualStyleActor.h"

namespace TDGBenchmark
{
	const FName CameraTag(TEXT("TDGBench"));

	// Carregamento do mapa e compilação de shaders e PSOs acontecem nesta espera.
	constexpr float InitialWarmup = 8.f;

	// Efeitos temporais (Lumen, TSR) acumulam vários quadros antes de estabilizar.
	constexpr float StepWarmup = 3.f;
	constexpr float CaptureSeconds = 5.f;
	constexpr float ScreenshotSeconds = 1.f;

	// De um passo a outro de quem corre.
	constexpr float LureInterval = 0.35f;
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

	TActorIterator<ATDGVisualStyleActor> StyleIt(GetWorld());
	if (!StyleIt || !StyleIt->GetStyle())
	{
		UE_LOG(LogTDG, Error, TEXT("O mapa não tem estilo visual. A medição não representaria o jogo."));
		Finish();
		return;
	}
	StyleActor = *StyleIt;

	// -TDGStyle=DA_Style_Soft mede e fotografa outro estilo, para comparar com o do mapa.
	FString StyleName;
	const UTDGVisualStyle* Source = FParse::Value(FCommandLine::Get(), TEXT("TDGStyle="), StyleName)
		? LoadObject<UTDGVisualStyle>(nullptr, *FString::Printf(TEXT("/Game/TDG/Data/%s.%s"), *StyleName, *StyleName))
		: StyleIt->GetStyle();
	if (!Source)
	{
		UE_LOG(LogTDG, Error, TEXT("Estilo %s não encontrado."), *StyleName);
		Finish();
		return;
	}
	Style = DuplicateObject(Source, this);

	for (const int32 Lines : { 360, 270 })
	{
		for (ACameraActor* Camera : Cameras)
		{
			FStep& Step = Steps.AddDefaulted_GetRef();
			Step.Camera = Camera;
			Step.Lines = Lines;
			Step.FileName = FString::Printf(TEXT("%s_%d"), *Camera->Tags[1].ToString(), Lines);
		}
	}

	// Sem limite de quadros: um limitador esconderia a diferença entre configurações.
	RunConsoleCommand(TEXT("t.MaxFPS 0"));
	RunConsoleCommand(TEXT("r.VSync 0"));
	RunConsoleCommand(TEXT("DisableAllScreenMessages"));

	if (UTDGSaveSubsystem* Saves = UTDGSaveSubsystem::Find(*GetWorld()))
	{
		Saves->StartHere(); // Sem isto, a tela de início pararia o jogo à espera de alguém.
	}
	if (APlayerController* Player = GetWorld()->GetFirstPlayerController())
	{
		// A interface não faz parte do que está sendo medido.
		Player->bAutoManageActiveCameraTarget = false;
		Player->DisableInput(Player);
		if (Player->GetHUD())
		{
			Player->GetHUD()->bShowHUD = false;
		}

		// O personagem só posa. Sem colisão, a criatura não o encontra, e a medição não acaba em derrota.
		if (ACharacter* Body = Player->GetPawn<ACharacter>())
		{
			Body->GetCharacterMovement()->DisableMovement();
			Body->SetActorEnableCollision(false);
		}
	}

	UE_LOG(LogTDG, Display, TEXT("Medição '%s': %d passos, GPU '%s', estilo %s."), *InName, Steps.Num(), *GRHIAdapterName, *Source->GetName());
	if (TActorIterator<ATDGEnemy>(GetWorld()))
	{
		GetWorldTimerManager().SetTimer(LureTimer, this, &ATDGBenchmarkRunner::LureCreature, TDGBenchmark::LureInterval, true);
	}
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
	PlaceCharacter(*Step.Camera);

	Style->TargetLines = Step.Lines;
	StyleActor->SetStyle(Style);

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

void ATDGBenchmarkRunner::PlaceCharacter(const ACameraActor& Camera) const
{
	constexpr double WallGap = 40.0;
	constexpr double CloseUpDistance = 150.0;

	ACharacter* Body = GetWorld()->GetFirstPlayerController()->GetPawn<ACharacter>();
	if (!Body)
	{
		return;
	}

	// O meio do corpo no meio da imagem. Se a câmera vir uma parede ali, à frente dela.
	const double HalfHeight = Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FVector Eye = Camera.GetActorLocation();
	const FVector Forward = Camera.GetActorForwardVector();
	FVector Place = Eye + Forward * ((Eye.Z - HalfHeight) / FMath::Max(-Forward.Z, 0.1));
	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByChannel(Hit, Eye, Place, ECC_Visibility))
	{
		Place = Hit.ImpactPoint + Hit.ImpactNormal * WallGap;
	}
	if (GetWorld()->LineTraceSingleByChannel(Hit, Place, Place - FVector(0.0, 0.0, 1000.0), ECC_Visibility))
	{
		Place.Z = Hit.ImpactPoint.Z + HalfHeight;
	}
	Body->SetActorLocationAndRotation(Place, FRotator(0.0, Camera.GetActorRotation().Yaw + 180.0, 0.0));

	// De tão perto, como no orelhão, ele taparia a imagem. Na partida o jogo também o esconde.
	Body->SetActorHiddenInGame(FVector::Dist(Eye, Place) < CloseUpDistance);
}

void ATDGBenchmarkRunner::LureCreature()
{
	const ACameraActor* Camera = Steps.IsValidIndex(StepIndex) ? Steps[StepIndex].Camera.Get() : nullptr;
	if (Camera)
	{
		const FVector Eye = Camera->GetActorLocation();
		const FVector Forward = Camera->GetActorForwardVector();
		const FVector Floor = Eye + Forward * (Eye.Z / FMath::Max(-Forward.Z, 0.1));
		const double Side = ++LureSteps % 2 == 0 ? 120.0 : -120.0; // Vai e vem, para ela nunca parar.
		GetWorld()->GetSubsystem<UTDGSoundSubsystem>()->MakeNoise(ETDGNoiseKind::RunStep, Floor + Camera->GetActorRightVector() * Side, nullptr);
	}
}

void ATDGBenchmarkRunner::RunConsoleCommand(const TCHAR* Command) const
{
	UKismetSystemLibrary::ExecuteConsoleCommand(this, Command);
}

void ATDGBenchmarkRunner::WaitThen(float Seconds, void (ATDGBenchmarkRunner::*Next)())
{
	GetWorldTimerManager().SetTimer(TimerHandle, this, Next, Seconds, false);
}
