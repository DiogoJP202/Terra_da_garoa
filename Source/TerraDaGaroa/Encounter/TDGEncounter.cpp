// Terra da Garoa

#include "Encounter/TDGEncounter.h"

#include "Encounter/TDGCapturePolicy.h"
#include "Enemy/TDGEnemy.h"
#include "Enemy/TDGEnemyController.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Health/TDGHealthComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Persistence/TDGSaveSubsystem.h"
#include "Persistence/TDGWorldStateSubsystem.h"
#include "Sound/TDGSoundSubsystem.h"
#include "TerraDaGaroa.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "TDGEncounter"

ATDGEncounter::ATDGEncounter()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

const UTDGCapturePolicy& ATDGEncounter::GetPolicy() const
{
	return Policy ? *Policy : *GetDefault<UTDGCapturePolicy>();
}

void ATDGEncounter::BeginPlay()
{
	Super::BeginPlay();
	GetWorld()->GetSubsystem<UTDGSoundSubsystem>()->SetConfig(NoiseConfig);

	if (TActorIterator<ATDGEnemy> It(GetWorld()); It)
	{
		Creature = *It;
		Mind = Cast<ATDGEnemyController>(It->GetController());
	}
	if (!Mind.IsValid())
	{
		UE_LOG(LogTDG, Error, TEXT("%s não encontrou nenhuma criatura neste mapa."), *GetName());
		return;
	}
	Mind->OnCaught.AddUObject(this, &ATDGEncounter::HandleCaught);
	Mind->OnStateChanged.AddUObject(this, &ATDGEncounter::HandleStateChanged);

	// Quem volta de um registro ainda não está no lugar dele, e a distância até ela depende disso.
	UTDGWorldStateSubsystem* State = GetWorld()->GetSubsystem<UTDGWorldStateSubsystem>();
	if (State->IsReady())
	{
		PlaceCreature();
	}
	else
	{
		State->OnReady.AddUObject(this, &ATDGEncounter::PlaceCreature);
	}
}

void ATDGEncounter::HandleStateChanged(ETDGEnemyState, ETDGEnemyState)
{
	UpdateSaving();
}

void ATDGEncounter::UpdateSaving()
{
	const ETDGEnemyState State = Mind.IsValid() ? Mind->GetState() : ETDGEnemyState::Patrol;
	UTDGWorldStateSubsystem* World = GetWorld()->GetSubsystem<UTDGWorldStateSubsystem>();
	if (Victim.IsValid() || State == ETDGEnemyState::Hunt || State == ETDGEnemyState::Attack)
	{
		World->BlockSaving(*this, LOCTEXT("Hunted", "Agora não. Ela está atrás de você."));
	}
	else
	{
		World->AllowSaving(*this);
	}
}

void ATDGEncounter::PlaceCreature()
{
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	const FVector Someone = Player ? Player->GetActorLocation() : FVector(UE_BIG_NUMBER);
	const auto GetDistance = [&Someone](const AActor* Start) { return FVector::Dist2D(Start->GetActorLocation(), Someone); };

	TArray<AActor*> Starts;
	for (AActor* Start : CreatureStarts)
	{
		if (Start)
		{
			Starts.Add(Start);
		}
	}
	if (Starts.IsEmpty())
	{
		return; // Começa onde foi posta.
	}
	Starts.Sort([&GetDistance](const AActor& A, const AActor& B) { return GetDistance(&A) > GetDistance(&B); });
	int32 Far = 1; // Se todas estiverem perto, a mais distante.
	while (Far < Starts.Num() && GetDistance(Starts[Far]) >= StartDistance)
	{
		++Far;
	}
	const AActor* Start = Starts[FMath::RandHelper(Far)];
	Creature->SetActorLocationAndRotation(Start->GetActorLocation(), Start->GetActorRotation(), false, nullptr, ETeleportType::TeleportPhysics);
}

void ATDGEncounter::HandleCaught(APawn& Someone)
{
	UTDGHealthComponent* Health = Someone.FindComponentByClass<UTDGHealthComponent>();
	if (Victim.IsValid() || !Health)
	{
		return;
	}
	Victim = Health;
	UpdateSaving();

	// Primeiro presa, depois ferida: quem escuta a vida já a encontra sem poder agir.
	Health->SetHeld(true);
	Health->Damage(GetPolicy().Damage);

	const bool bIsOver = Health->IsDead() || GetPolicy().Outcome == ETDGCaptureOutcome::ReturnToCheckpoint;
	FTimerManager& Timers = GetWorldTimerManager();
	if (bIsOver)
	{
		Timers.SetTimer(Timer, this, &ATDGEncounter::Return, GetPolicy().ReturnSeconds, false);
	}
	else
	{
		Timers.SetTimer(Timer, this, &ATDGEncounter::LetGo, GetPolicy().HoldSeconds, false);
	}
}

void ATDGEncounter::LetGo()
{
	// Ela fica inofensiva antes de o jogador voltar a se mexer.
	if (Mind.IsValid())
	{
		Mind->LetGo(GetPolicy().GraceSeconds);
	}
	if (Victim.IsValid())
	{
		Victim->SetHeld(false);
	}
	Victim.Reset();
	UpdateSaving();
}

void ATDGEncounter::Return()
{
	if (UTDGSaveSubsystem* Saves = UTDGSaveSubsystem::Find(*GetWorld()))
	{
		Saves->ReturnToRecord();
	}
}

#undef LOCTEXT_NAMESPACE
