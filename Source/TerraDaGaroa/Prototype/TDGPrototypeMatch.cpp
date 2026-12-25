// Terra da Garoa

#include "Prototype/TDGPrototypeMatch.h"

#include "Components/BoxComponent.h"
#include "Enemy/TDGEnemy.h"
#include "Enemy/TDGEnemyController.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Prototype/TDGCreatureText.h"
#include "Prototype/TDGPrototypeDocument.h"
#include "Sound/TDGPortalComponent.h"
#include "Sound/TDGSoundSubsystem.h"
#include "TerraDaGaroa.h"
#include "TimerManager.h"
#include "Weather/TDGWeatherActor.h"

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
}

void ATDGPrototypeMatch::BeginPlay()
{
	Super::BeginPlay();

	Seed = SeedOverride.GetValueOnGameThread() != 0 ? SeedOverride.GetValueOnGameThread() : FMath::RandRange(1, 99999);

	UTDGSoundSubsystem* Sound = GetWorld()->GetSubsystem<UTDGSoundSubsystem>();
	Sound->SetConfig(NoiseConfig);
	Sound->SetSeed(Seed);
	Sound->OnNoise.AddUObject(this, &ATDGPrototypeMatch::HandleNoise);
	Sound->OnJudged.AddUObject(this, &ATDGPrototypeMatch::HandleJudged);

	if (TActorIterator<ATDGPrototypeDocument> It(GetWorld()); It)
	{
		Document = *It;
		Document->OnTaken.AddUObject(this, &ATDGPrototypeMatch::HandleDocument);
	}
	Exit->OnComponentBeginOverlap.AddDynamic(this, &ATDGPrototypeMatch::HandleExit);

	BindInput();
	StartWeather();
	PlaceCreature();
}

void ATDGPrototypeMatch::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UTDGSoundSubsystem* Sound = GetWorld()->GetSubsystem<UTDGSoundSubsystem>())
	{
		Sound->OnNoise.RemoveAll(this);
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
		Weather->OnLightning.AddUObject(this, &ATDGPrototypeMatch::HandleLightning);
		Weather->OnThunder.AddUObject(this, &ATDGPrototypeMatch::HandleThunder);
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
	Mind->OnStateChanged.AddUObject(this, &ATDGPrototypeMatch::HandleCreatureState);
	Mind->OnTouched.AddUObject(this, &ATDGPrototypeMatch::HandleTouched);
	Mind->OnCaught.AddUObject(this, &ATDGPrototypeMatch::HandleCaught);
	Mind->OnGaveUp.AddUObject(this, &ATDGPrototypeMatch::HandleGaveUp);

	const FRandomStream Random(Seed);
	if (const AActor* Start = CreatureStarts.IsEmpty() ? nullptr : CreatureStarts[Random.RandHelper(CreatureStarts.Num())].Get())
	{
		Creature->SetActorLocationAndRotation(Start->GetActorLocation(), Start->GetActorRotation(), false, nullptr, ETeleportType::TeleportPhysics);
	}
	Write(TEXT("partida"), FString::Printf(TEXT("semente %d, %s, criatura em %s"), Seed, IsRaining() ? TEXT("chuva") : TEXT("seco"), *Creature->GetActorLocation().ToCompactString()));
}

bool ATDGPrototypeMatch::IsRaining() const
{
	return Weather.IsValid() && Weather->IsRaining();
}

bool ATDGPrototypeMatch::HasDocument() const
{
	return Document.IsValid() && Document->IsTaken();
}

float ATDGPrototypeMatch::GetSeconds() const
{
	return State == ETDGMatchState::Playing ? GetGameTimeSinceCreation() : FinalSeconds;
}

void ATDGPrototypeMatch::Restart()
{
	// Ao jogar dentro do editor, a Unreal põe um prefixo no nome do mapa.
	UGameplayStatics::OpenLevel(this, FName(UWorld::RemovePIEPrefix(GetWorld()->GetOutermost()->GetName())));
}

void ATDGPrototypeMatch::ChangeWeather()
{
	// Com a prioridade do console, ou a tecla deixaria de valer depois de alguém digitar o comando.
	WeatherChoice->Set(IsRaining() ? 0 : 1, ECVF_SetByConsole);
	Restart();
}

void ATDGPrototypeMatch::HandleNoise(const FTDGNoise& Noise)
{
	Write(TEXT("ruído"), FString::Printf(TEXT("%s nº %d em %s"), *TDGCreatureText::Describe(Noise.Kind), Noise.OriginId, *Noise.Location.ToCompactString()));
}

void ATDGPrototypeMatch::HandleJudged(const FTDGNoise& Noise, const FTDGSoundSum& Sum)
{
	RecentNoises.RemoveAll([&Noise](const FTDGJudgedNoise& Old) { return Old.Noise.OriginId == Noise.OriginId; });
	RecentNoises.Insert({ Noise, Sum, GetWorld()->GetTimeSeconds() }, 0);
	RecentNoises.SetNum(FMath::Min(RecentNoises.Num(), MaxRecentNoises));
	if (Sum.GetMargin() > 0.f)
	{
		Write(TEXT("ela ouviu"), FString::Printf(TEXT("nº %d: %s"), Noise.OriginId, *TDGCreatureText::Describe(Sum)));
	}
}

void ATDGPrototypeMatch::HandleCreatureState(ETDGEnemyState Previous, ETDGEnemyState Next)
{
	const TOptional<FTDGEvidence>& Target = Mind->GetTarget();
	const FString Why = !Target ? TEXT("nada") : Target->bTouch ? TEXT("toque") : TDGCreatureText::Describe(Target->Heard.Kind);
	Write(TEXT("estado"), FString::Printf(TEXT("%s, por %s, em %s"), *TDGCreatureText::Describe(Next), *Why, *Creature->GetActorLocation().ToCompactString()));
}

void ATDGPrototypeMatch::HandleTouched(bool bFirst)
{
	Write(TEXT("encostou"), bFirst ? TEXT("primeira vez, dá folga") : TEXT("vai atacar"));
}

void ATDGPrototypeMatch::HandleGaveUp(const UTDGPortalComponent* NearestDoor)
{
	Write(TEXT("sem progresso"), NearestDoor ? NearestDoor->GetDisplayName().ToString() : FString());
}

void ATDGPrototypeMatch::HandleDocument()
{
	Write(TEXT("documento"), TEXT("pego"));
}

void ATDGPrototypeMatch::HandleLightning()
{
	Write(TEXT("clima"), TEXT("relâmpago"));
}

void ATDGPrototypeMatch::HandleThunder(bool bStarted)
{
	Write(TEXT("clima"), bStarted ? TEXT("trovão") : TEXT("fim do trovão"));
}

void ATDGPrototypeMatch::HandleExit(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
	const APawn* Someone = Cast<APawn>(Other);
	if (HasDocument() && Someone && Someone->IsPlayerControlled())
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

	// Preso até o mapa reabrir.
	if (const ACharacter* Body = Cast<ACharacter>(&Someone))
	{
		Body->GetCharacterMovement()->DisableMovement();
	}
	GetWorldTimerManager().SetTimer(RestartTimer, this, &ATDGPrototypeMatch::Restart, RestartSeconds, false);
}

void ATDGPrototypeMatch::Finish(ETDGMatchState Result)
{
	if (State == ETDGMatchState::Playing)
	{
		FinalSeconds = GetSeconds();
		State = Result;
		Write(TEXT("fim"), Result == ETDGMatchState::Won ? TEXT("ganhou") : HasDocument() ? TEXT("pego na volta") : TEXT("pego na ida"));
	}
}

void ATDGPrototypeMatch::Write(const TCHAR* Event, const FString& Detail)
{
	const FString& Line = Record.Add_GetRef(FString::Printf(TEXT("%.2f; %s; %s"), GetGameTimeSinceCreation(), Event, *Detail));
	UE_LOG(LogTDG, Log, TEXT("Criatura; %s"), *Line);
}
