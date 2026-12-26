// Terra da Garoa

#include "Prototype/TDGPrototypeMatch.h"

#include "Components/BoxComponent.h"
#include "Documents/TDGDocumentsComponent.h"
#include "Enemy/TDGEnemy.h"
#include "Enemy/TDGEnemyController.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Player/TDGPlayerController.h"
#include "Prototype/TDGMatchRecorder.h"
#include "Prototype/TDGPrototypeDocument.h"
#include "Sound/TDGSoundSubsystem.h"
#include "TimerManager.h"
#include "UI/TDGInterfaceComponent.h"
#include "Weather/TDGWeatherActor.h"

#define LOCTEXT_NAMESPACE "TDGPrototype"

namespace
{
	TAutoConsoleVariable<int32> WeatherChoice(TEXT("TDG.Weather"), 0, TEXT("Clima das próximas partidas no mapa da criatura: 0 é seco e 1 é chuva forte, com trovões."));
	TAutoConsoleVariable<int32> SeedOverride(TEXT("TDG.Seed"), 0, TEXT("Semente das próximas partidas no mapa da criatura. Zero sorteia uma nova a cada partida."));

	constexpr int32 MaxRecentNoises = 6;
}

ATDGPrototypeMatch::ATDGPrototypeMatch()
{
	Exit = CreateDefaultSubobject<UBoxComponent>(TEXT("Exit"));
	Exit->SetCollisionProfileName(TEXT("Trigger"));
	Exit->SetCanEverAffectNavigation(false);
	SetRootComponent(Exit);

	Recorder = CreateDefaultSubobject<UTDGMatchRecorder>(TEXT("Recorder"));

	Objective = LOCTEXT("Objective", "Pegue o documento no escritório e volte para a rua. Tem alguém no prédio.");
	ReturnObjective = LOCTEXT("ReturnObjective", "Você tem o documento. Volte para a rua.");
}

void ATDGPrototypeMatch::BeginPlay()
{
	Super::BeginPlay();

	Seed = SeedOverride.GetValueOnGameThread() != 0 ? SeedOverride.GetValueOnGameThread() : FMath::RandRange(1, 99999);

	UTDGSoundSubsystem* Sound = GetWorld()->GetSubsystem<UTDGSoundSubsystem>();
	Sound->SetConfig(NoiseConfig);
	Sound->SetSeed(Seed);
	Sound->OnJudged.AddUObject(this, &ATDGPrototypeMatch::HandleJudged);

	if (TActorIterator<ATDGPrototypeDocument> It(GetWorld()); It)
	{
		Document = *It;
	}
	Exit->OnComponentBeginOverlap.AddDynamic(this, &ATDGPrototypeMatch::HandleExit);

	BindInput();
	StartWeather();
	PlaceCreature();
	Recorder->Begin(*this);
}

void ATDGPrototypeMatch::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UTDGSoundSubsystem* Sound = GetWorld()->GetSubsystem<UTDGSoundSubsystem>())
	{
		Sound->OnJudged.RemoveAll(this);
	}
	Super::EndPlay(EndPlayReason);
}

void ATDGPrototypeMatch::BindInput()
{
	EnableInput(GetWorld()->GetFirstPlayerController());
	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(InputComponent);
	if (Input && RestartAction && PanelAction && WeatherAction)
	{
		Input->BindAction(RestartAction, ETriggerEvent::Started, this, &ATDGPrototypeMatch::Restart);
		Input->BindAction(PanelAction, ETriggerEvent::Started, this, &ATDGPrototypeMatch::TogglePanel);
		Input->BindAction(WeatherAction, ETriggerEvent::Started, this, &ATDGPrototypeMatch::ChangeWeather);
	}
}

void ATDGPrototypeMatch::StartWeather()
{
	if (TActorIterator<ATDGWeatherActor> It(GetWorld()); It)
	{
		Weather = *It;
		Weather->SetSeed(Seed);
		Weather->SetRaining(WeatherChoice.GetValueOnGameThread() != 0);
	}
}

void ATDGPrototypeMatch::PlaceCreature()
{
	TActorIterator<ATDGEnemy> It(GetWorld());
	if (!It)
	{
		return;
	}
	Creature = *It;
	Mind = Cast<ATDGEnemyController>(Creature->GetController());
	if (!Mind.IsValid())
	{
		return;
	}
	Mind->SetSeed(Seed);
	Mind->OnCaught.AddUObject(this, &ATDGPrototypeMatch::HandleCaught);

	const FRandomStream Random(Seed);
	if (const AActor* Start = CreatureStarts.IsEmpty() ? nullptr : CreatureStarts[Random.RandHelper(CreatureStarts.Num())].Get())
	{
		Creature->SetActorLocationAndRotation(Start->GetActorLocation(), Start->GetActorRotation(), false, nullptr, ETeleportType::TeleportPhysics);
	}
}

bool ATDGPrototypeMatch::IsRaining() const
{
	return Weather.IsValid() && Weather->IsRaining();
}

bool ATDGPrototypeMatch::HasDocument() const
{
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	const UTDGDocumentsComponent* Documents = Player ? Player->FindComponentByClass<UTDGDocumentsComponent>() : nullptr;
	return Document.IsValid() && Documents && Documents->Has(Document->GetDocument());
}

float ATDGPrototypeMatch::GetSeconds() const
{
	return State == ETDGMatchState::Playing ? GetGameTimeSinceCreation() : FinalSeconds;
}

void ATDGPrototypeMatch::Restart()
{
	Recorder->Finish(TEXT("recomeçou"));

	// Ao jogar dentro do editor, a Unreal põe um prefixo no nome do mapa.
	UGameplayStatics::OpenLevel(this, FName(UWorld::RemovePIEPrefix(GetWorld()->GetOutermost()->GetName())));
}

void ATDGPrototypeMatch::ChangeWeather()
{
	// Com a prioridade do console, ou a tecla deixaria de valer depois de alguém digitar o comando.
	WeatherChoice->Set(IsRaining() ? 0 : 1, ECVF_SetByConsole);
	Restart();
}

void ATDGPrototypeMatch::HandleJudged(const FTDGNoise& Noise, const FTDGSoundSum& Sum)
{
	RecentNoises.RemoveAll([&Noise](const FTDGJudgedNoise& Old) { return Old.Noise.OriginId == Noise.OriginId; });
	RecentNoises.Insert({ Noise, Sum, GetWorld()->GetTimeSeconds() }, 0);
	RecentNoises.SetNum(FMath::Min(RecentNoises.Num(), MaxRecentNoises));
}

void ATDGPrototypeMatch::HandleExit(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent* Touching, int32, bool, const FHitResult&)
{
	const APawn* Someone = Cast<APawn>(Other);

	// Só o corpo conta. A esfera de interação alcança a rua de dentro do prédio, através da parede.
	if (HasDocument() && Someone && Someone->IsPlayerControlled() && Touching == Someone->GetRootComponent())
	{
		Finish(ETDGMatchState::Won);
	}
}

void ATDGPrototypeMatch::HandleCaught(APawn& Someone)
{
	if (State != ETDGMatchState::Playing)
	{
		return;
	}
	Finish(ETDGMatchState::Caught);

	// Preso até o mapa reabrir. Um menu pararia o relógio dessa espera.
	if (const ACharacter* Body = Cast<ACharacter>(&Someone))
	{
		Body->GetCharacterMovement()->DisableMovement();
	}
	if (const ATDGPlayerController* Player = Someone.GetController<ATDGPlayerController>())
	{
		Player->GetInterface()->Block(*this);
	}
	GetWorldTimerManager().SetTimer(RestartTimer, this, &ATDGPrototypeMatch::Restart, RestartSeconds, false);
}

void ATDGPrototypeMatch::Finish(ETDGMatchState Result)
{
	if (State == ETDGMatchState::Playing)
	{
		FinalSeconds = GetSeconds();
		State = Result;
		Recorder->Finish(Result == ETDGMatchState::Won ? TEXT("ganhou") : TEXT("pego"));
	}
}

#undef LOCTEXT_NAMESPACE
