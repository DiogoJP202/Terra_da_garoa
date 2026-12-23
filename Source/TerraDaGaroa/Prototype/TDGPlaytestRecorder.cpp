// Terra da Garoa

#include "Prototype/TDGPlaytestRecorder.h"

#include "Camera/TDGCameraDirectorComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Prototype/TDGPrototypeController.h"
#include "Prototype/TDGPrototypeSwitch.h"
#include "TerraDaGaroa.h"

namespace
{
	// Raspar na parede gera um evento por quadro. Contatos separados por menos que
	// isto contam como um só.
	constexpr double ContactGapSeconds = 0.25;

	// Acima disto a superfície é chão ou teto, não parede.
	constexpr double WallNormalMaxZ = 0.3;

	/** Commit do pacote, gravado por Scripts/New-Package.ps1. Fora de um pacote não há arquivo. */
	FString GetBuildLabel()
	{
		FString Label;
		return FFileHelper::LoadFileToString(Label, *(FPaths::ProjectDir() / TEXT("versao.txt"))) ? Label.TrimStartAndEnd() : TEXT("editor");
	}
}

UTDGPlaytestRecorder::UTDGPlaytestRecorder()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
	Setup = ETDGPrototypeSetup::A;
	OutputFile = FPaths::ProjectSavedDir() / TEXT("Playtests") / TEXT("playtest.csv");
}

void UTDGPlaytestRecorder::BeginPlay()
{
	Super::BeginPlay();

	ATDGPrototypeController* Player = CastChecked<ATDGPrototypeController>(GetOwner());
	Player->GetCameraDirector()->OnCameraCut.AddUObject(this, &UTDGPlaytestRecorder::HandleCameraCut);
	Player->OnPossessedPawnChanged.AddDynamic(this, &UTDGPlaytestRecorder::HandlePawnChanged);
	HandlePawnChanged(nullptr, Player->GetPawn());

	// Busca global feita uma única vez, na abertura do mapa.
	for (TActorIterator<ATDGPrototypeSwitch> It(GetWorld()); It; ++It)
	{
		It->OnToggled.AddUObject(this, &UTDGPlaytestRecorder::HandleSwitchToggled);
	}
}

void UTDGPlaytestRecorder::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Interrupt();
	Super::EndPlay(EndPlayReason);
}

void UTDGPlaytestRecorder::Prepare(ETDGPrototypeSetup InSetup)
{
	Interrupt();

	Setup = InSetup;
	State = ETDGRunState::Ready;
	WallContacts = 0;
	Cuts = 0;
	Reversals = 0;
	LastWallContact = -1.0;
	ReversalDetector = FTDGReversalDetector();
}

void UTDGPlaytestRecorder::Interrupt()
{
	Finish(ETDGRunState::Interrupted);
}

void UTDGPlaytestRecorder::Complete()
{
	Finish(ETDGRunState::Completed);
}

void UTDGPlaytestRecorder::Finish(ETDGRunState FinalState)
{
	if (State == ETDGRunState::Running)
	{
		State = FinalState;
		EndTime = Now();
		WriteRow();
	}
}

double UTDGPlaytestRecorder::GetElapsedSeconds() const
{
	switch (State)
	{
	case ETDGRunState::Ready:
		return 0.0;
	case ETDGRunState::Running:
		return Now() - StartTime;
	default:
		return EndTime - StartTime;
	}
}

void UTDGPlaytestRecorder::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const FVector Velocity = GetPawnVelocity();
	if (State == ETDGRunState::Ready && !Velocity.IsNearlyZero(1.0))
	{
		State = ETDGRunState::Running;
		StartTime = Now();
	}
	if (State == ETDGRunState::Running && ReversalDetector.Update(Now(), Velocity))
	{
		++Reversals;
	}
}

void UTDGPlaytestRecorder::HandlePawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	if (OldPawn)
	{
		OldPawn->OnActorHit.RemoveDynamic(this, &UTDGPlaytestRecorder::HandleHit);
	}
	if (NewPawn)
	{
		NewPawn->OnActorHit.AddUniqueDynamic(this, &UTDGPlaytestRecorder::HandleHit);
	}
}

void UTDGPlaytestRecorder::HandleHit(AActor*, AActor*, FVector, const FHitResult& Hit)
{
	if (State != ETDGRunState::Running || FMath::Abs(Hit.ImpactNormal.Z) > WallNormalMaxZ)
	{
		return;
	}
	if (LastWallContact < 0.0 || Now() - LastWallContact > ContactGapSeconds)
	{
		++WallContacts;
	}
	LastWallContact = Now();
}

void UTDGPlaytestRecorder::HandleCameraCut(float, float)
{
	if (State == ETDGRunState::Running)
	{
		++Cuts;
		ReversalDetector.OnCut(Now(), GetPawnVelocity());
	}
}

void UTDGPlaytestRecorder::HandleSwitchToggled(bool)
{
	Complete();
}

void UTDGPlaytestRecorder::WriteRow() const
{
	static const FString Session = FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S"));

	FString Text;
	if (!IFileManager::Get().FileExists(*OutputFile))
	{
		Text = TEXT("sessao;build;opcao;concluido;tempo_ms;contatos_parede;cortes;inversoes_apos_corte\n");
	}

	// Ponto e vírgula e tempo em milissegundos inteiros: o Excel em português abre
	// sem confundir separadores.
	Text += FString::Printf(TEXT("%s;%s;%s;%d;%d;%d;%d;%d\n"),
		*Session,
		*GetBuildLabel(),
		*StaticEnum<ETDGPrototypeSetup>()->GetNameStringByValue(static_cast<int64>(Setup)),
		State == ETDGRunState::Completed ? 1 : 0,
		FMath::RoundToInt32(GetElapsedSeconds() * 1000.0),
		WallContacts, Cuts, Reversals);

	if (!FFileHelper::SaveStringToFile(Text, *OutputFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append))
	{
		UE_LOG(LogTDG, Error, TEXT("Não foi possível gravar o playtest em %s. O arquivo está aberto em outro programa?"), *OutputFile);
	}
}

double UTDGPlaytestRecorder::Now() const
{
	return GetWorld()->GetTimeSeconds();
}

FVector UTDGPlaytestRecorder::GetPawnVelocity() const
{
	const APawn* Pawn = CastChecked<APlayerController>(GetOwner())->GetPawn();
	return Pawn ? Pawn->GetVelocity() * FVector(1.0, 1.0, 0.0) : FVector::ZeroVector;
}
