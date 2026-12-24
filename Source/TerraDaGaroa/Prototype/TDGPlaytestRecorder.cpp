// Terra da Garoa

#include "Prototype/TDGPlaytestRecorder.h"

#include "Camera/PlayerCameraManager.h"
#include "Camera/TDGCameraDirectorComponent.h"
#include "Character/TDGCharacter.h"
#include "Combat/TDGCombatComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Prototype/TDGFrame.h"
#include "Prototype/TDGPrototypeController.h"
#include "Prototype/TDGPrototypeSwitch.h"
#include "Prototype/TDGPrototypeTarget.h"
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
	OutputFile = FPaths::ProjectSavedDir() / TEXT("Playtests") / TEXT("playtest_mira.csv");
}

void UTDGPlaytestRecorder::BeginPlay()
{
	Super::BeginPlay();

	ATDGPrototypeController* Player = CastChecked<ATDGPrototypeController>(GetOwner());
	Player->GetCameraDirector()->OnCameraCut.AddUObject(this, &UTDGPlaytestRecorder::HandleCameraCut);
	Player->OnPossessedPawnChanged.AddDynamic(this, &UTDGPlaytestRecorder::HandlePawnChanged);
	HandlePawnChanged(nullptr, Player->GetPawn());

	// Buscas globais feitas uma única vez, na abertura do mapa.
	for (TActorIterator<ATDGPrototypeSwitch> It(GetWorld()); It; ++It)
	{
		It->OnToggled.AddUObject(this, &UTDGPlaytestRecorder::HandleSwitchToggled);
	}
	for (TActorIterator<ATDGPrototypeTarget> It(GetWorld()); It; ++It)
	{
		It->OnDown.AddUObject(this, &UTDGPlaytestRecorder::HandleTargetDown);
		It->OnTouch.AddUObject(this, &UTDGPlaytestRecorder::HandleTargetTouch);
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
	Counters = FTDGRunCounters();
	AimStart = -1.0;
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
	if (!Velocity.IsNearlyZero(1.0))
	{
		StartRun();
	}
	if (State == ETDGRunState::Running && ReversalDetector.Update(Now(), Velocity))
	{
		++Counters.Reversals;
	}
}

void UTDGPlaytestRecorder::StartRun()
{
	if (State == ETDGRunState::Ready)
	{
		State = ETDGRunState::Running;
		StartTime = Now();
	}
}

void UTDGPlaytestRecorder::HandlePawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	if (OldPawn)
	{
		OldPawn->OnActorHit.RemoveDynamic(this, &UTDGPlaytestRecorder::HandleHit);
	}
	if (const ATDGCharacter* OldBody = Cast<ATDGCharacter>(OldPawn))
	{
		OldBody->GetCombat()->OnAimChanged.RemoveAll(this);
		OldBody->GetCombat()->OnAttack.RemoveAll(this);
	}
	if (NewPawn)
	{
		NewPawn->OnActorHit.AddUniqueDynamic(this, &UTDGPlaytestRecorder::HandleHit);
	}
	if (const ATDGCharacter* NewBody = Cast<ATDGCharacter>(NewPawn))
	{
		NewBody->GetCombat()->OnAimChanged.AddUObject(this, &UTDGPlaytestRecorder::HandleAimChanged);
		NewBody->GetCombat()->OnAttack.AddUObject(this, &UTDGPlaytestRecorder::HandleAttack);
	}
}

void UTDGPlaytestRecorder::HandleHit(AActor*, AActor* OtherActor, FVector, const FHitResult& Hit)
{
	// Esbarrar em um alvo não é errar o caminho.
	if (State != ETDGRunState::Running || FMath::Abs(Hit.ImpactNormal.Z) > WallNormalMaxZ || (OtherActor && OtherActor->IsA<ATDGPrototypeTarget>()))
	{
		return;
	}
	if (LastWallContact < 0.0 || Now() - LastWallContact > ContactGapSeconds)
	{
		++Counters.WallContacts;
	}
	LastWallContact = Now();
}

void UTDGPlaytestRecorder::HandleCameraCut(float, float)
{
	if (State == ETDGRunState::Running)
	{
		++Counters.Cuts;
		ReversalDetector.OnCut(Now(), GetPawnVelocity());
	}
}

void UTDGPlaytestRecorder::HandleSwitchToggled(bool)
{
	Complete();
}

void UTDGPlaytestRecorder::HandleAimChanged(bool bAiming)
{
	if (bAiming)
	{
		StartRun();
	}
	AimStart = bAiming ? Now() : -1.0;
}

void UTDGPlaytestRecorder::HandleAttack(const FTDGAttackResult& Result)
{
	StartRun();
	if (State != ETDGRunState::Running)
	{
		return;
	}

	if (!Result.bAimed)
	{
		++Counters.Stabs;
		Counters.StabHits += Result.bHitTarget ? 1 : 0;
		return;
	}

	++Counters.Shots;
	Counters.ShotHits += Result.bHitTarget ? 1 : 0;
	if (const AActor* Target = Result.LockedTarget.Get())
	{
		Counters.ShotsOffFrame += IsInFrame(*Target) ? 0 : 1;
	}
	if (Result.bHitTarget && AimStart >= 0.0)
	{
		// Só o primeiro acerto de cada vez que a arma sobe. Os seguintes medem cadência.
		Counters.AimToHitSeconds += Now() - AimStart;
		++Counters.AimsWithHit;
		AimStart = -1.0;
	}
}

void UTDGPlaytestRecorder::HandleTargetDown()
{
	StartRun(); // O alvo cai antes de o golpe ser anunciado.
	Counters.TargetsDown += State == ETDGRunState::Running ? 1 : 0;
}

void UTDGPlaytestRecorder::HandleTargetTouch()
{
	Counters.Touches += State == ETDGRunState::Running ? 1 : 0;
}

bool UTDGPlaytestRecorder::IsInFrame(const AActor& Target) const
{
	const APlayerController* Player = CastChecked<APlayerController>(GetOwner());
	const APlayerCameraManager* Camera = Player->PlayerCameraManager;
	if (!Camera)
	{
		return true;
	}
	int32 Width = 0;
	int32 Height = 0;
	Player->GetViewportSize(Width, Height);
	const float AspectRatio = Width > 0 && Height > 0 ? static_cast<float>(Width) / Height : 16.f / 9.f;
	return TDGProjectToFrame(Camera->GetCameraLocation(), Camera->GetCameraRotation(), Camera->GetFOVAngle(), AspectRatio, Target.GetTargetLocation()).bInside;
}

void UTDGPlaytestRecorder::WriteRow() const
{
	static const FString Session = FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S"));

	FString Text;
	if (!IFileManager::Get().FileExists(*OutputFile))
	{
		Text = TEXT("sessao;build;opcao;concluido;tempo_ms;contatos_parede;cortes;inversoes_apos_corte;"
			"disparos;acertos;facadas;facadas_certas;alvos_derrubados;tempo_ate_acerto_ms;disparos_fora_do_quadro;toques_do_alvo\n");
	}

	// Ponto e vírgula e tempo em milissegundos inteiros: o Excel em português abre
	// sem confundir separadores.
	// O tempo até o acerto fica vazio sem acertos: zero pareceria uma mira instantânea.
	const FString AimToHit = Counters.AimsWithHit > 0 ? FString::FromInt(FMath::RoundToInt32(Counters.AimToHitSeconds * 1000.0 / Counters.AimsWithHit)) : FString();
	Text += FString::Printf(TEXT("%s;%s;%s;%d;%d;%d;%d;%d;%d;%d;%d;%d;%d;%s;%d;%d\n"),
		*Session,
		*GetBuildLabel(),
		*StaticEnum<ETDGPrototypeSetup>()->GetNameStringByValue(static_cast<int64>(Setup)),
		State == ETDGRunState::Completed ? 1 : 0,
		FMath::RoundToInt32(GetElapsedSeconds() * 1000.0),
		Counters.WallContacts, Counters.Cuts, Counters.Reversals,
		Counters.Shots, Counters.ShotHits, Counters.Stabs, Counters.StabHits, Counters.TargetsDown,
		*AimToHit, Counters.ShotsOffFrame, Counters.Touches);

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
