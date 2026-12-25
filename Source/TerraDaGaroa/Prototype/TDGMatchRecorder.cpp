// Terra da Garoa

#include "Prototype/TDGMatchRecorder.h"

#include "Character/TDGCharacter.h"
#include "Character/TDGLocomotionComponent.h"
#include "CoreGlobals.h"
#include "Enemy/TDGEnemyController.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Misc/Paths.h"
#include "Prototype/TDGCreatureText.h"
#include "Prototype/TDGPhoneCallComponent.h"
#include "Prototype/TDGPlaytestFile.h"
#include "Prototype/TDGPrototypeDocument.h"
#include "Prototype/TDGPrototypeMatch.h"
#include "Prototype/TDGPrototypeNote.h"
#include "Prototype/TDGPrototypePayphone.h"
#include "Sound/TDGPortalComponent.h"
#include "Sound/TDGSoundSubsystem.h"
#include "TerraDaGaroa.h"
#include "Weather/TDGWeatherActor.h"

namespace
{
	/** Abaixo disto o jogador está parado, em cm/s. */
	constexpr double StandingSpeed = 10.0;

	int32 Milliseconds(float Seconds)
	{
		return FMath::RoundToInt32(Seconds * 1000.f);
	}
}

UTDGMatchRecorder::UTDGMatchRecorder()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

FString UTDGMatchRecorder::GetSummaryFile() const
{
	return Folder / TEXT("criatura_v1.csv");
}

FString UTDGMatchRecorder::GetEventsFile() const
{
	return Folder / TEXT("criatura_v1_eventos.csv");
}

void UTDGMatchRecorder::Begin(const ATDGPrototypeMatch& InMatch)
{
	static int32 LastNumber = 0;
	Number = ++LastNumber;
	bRunning = true;
	if (!GIsAutomationTesting)
	{
		Folder = FPaths::ProjectSavedDir() / TEXT("Playtests");
	}
	SetComponentTickEnabled(true);

	Match = &InMatch;
	GetSound().OnNoise.AddUObject(this, &UTDGMatchRecorder::HandleNoise);
	GetSound().OnJudged.AddUObject(this, &UTDGMatchRecorder::HandleJudged);
	if (ATDGPrototypeDocument* Document = InMatch.GetDocument())
	{
		Document->OnTaken.AddUObject(this, &UTDGMatchRecorder::HandleDocument);
	}
	for (TActorIterator<ATDGPrototypeNote> It(GetWorld()); It; ++It)
	{
		It->OnRead.AddUObject(this, &UTDGMatchRecorder::HandleNote);
	}
	for (TActorIterator<ATDGPrototypePayphone> It(GetWorld()); It; ++It)
	{
		It->GetCall().OnChanged.AddUObject(this, &UTDGMatchRecorder::HandleCall, static_cast<const ATDGPrototypePayphone*>(*It));
	}
	if (ATDGWeatherActor* Sky = InMatch.GetWeather())
	{
		Weather = Sky;
		Sky->OnLightning.AddUObject(this, &UTDGMatchRecorder::HandleLightning);
		Sky->OnThunder.AddUObject(this, &UTDGMatchRecorder::HandleThunder);
	}
	FString Start = TEXT("sem criatura");
	if (ATDGEnemyController* Creature = InMatch.GetMind())
	{
		Mind = Creature;
		Creature->OnStateChanged.AddUObject(this, &UTDGMatchRecorder::HandleState);
		Creature->OnFollowed.AddUObject(this, &UTDGMatchRecorder::HandleFollowed);
		Creature->OnTouched.AddUObject(this, &UTDGMatchRecorder::HandleTouched);
		Creature->OnGaveUp.AddUObject(this, &UTDGMatchRecorder::HandleGaveUp);
		Start = FString::Printf(TEXT("criatura em %s"), *Creature->GetPawn()->GetActorLocation().ToCompactString());
	}
	Write(TEXT("partida"), FString::Printf(TEXT("semente %d, %s, %s"), InMatch.GetSeed(), InMatch.IsRaining() ? TEXT("chuva") : TEXT("seco"), *Start));
}

void UTDGMatchRecorder::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Finish(TEXT("saiu"));
	if (UTDGSoundSubsystem* Sound = GetWorld()->GetSubsystem<UTDGSoundSubsystem>())
	{
		Sound->OnNoise.RemoveAll(this);
		Sound->OnJudged.RemoveAll(this);
	}
	Super::EndPlay(EndPlayReason);
}

void UTDGMatchRecorder::Finish(const TCHAR* Ending)
{
	if (bRunning)
	{
		Write(TEXT("fim"), Ending);
		if (!Folder.IsEmpty())
		{
			Save(Ending);
		}
		bRunning = false;
		SetComponentTickEnabled(false);
	}
}

void UTDGMatchRecorder::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const ATDGCharacter* Player = Cast<ATDGCharacter>(GetPlayer());
	if (!Player)
	{
		return;
	}
	if (Player->GetVelocity().Size2D() < StandingSpeed)
	{
		Counters.Still += DeltaTime;
		return;
	}
	switch (Player->GetLocomotion()->GetGait())
	{
	case ETDGGait::Soft:
		Counters.Soft += DeltaTime;
		break;
	case ETDGGait::Walk:
		Counters.Walk += DeltaTime;
		break;
	case ETDGGait::Run:
		Counters.Run += DeltaTime;
		Counters.RunInThunder += Weather.IsValid() && Weather->IsThundering() ? DeltaTime : 0.f;
		break;
	}
}

void UTDGMatchRecorder::HandleNoise(const FTDGNoise& Noise)
{
	if (Noise.Kind == ETDGNoiseKind::DialTurn || Noise.Kind == ETDGNoiseKind::DialClick)
	{
		return; // Uma ligação daria dezenas de linhas. O número discado já aparece em "orelhão".
	}
	Write(TEXT("ruído"), FString::Printf(TEXT("%s nº %d em %s"), *TDGCreatureText::Describe(Noise.Kind), Noise.OriginId, *Noise.Location.ToCompactString()));

	const APawn* Player = GetPlayer();
	switch (Noise.Kind)
	{
	case ETDGNoiseKind::TV:
		++Counters.TurnedTVOn;
		break;
	case ETDGNoiseKind::DoorSoft:
	case ETDGNoiseKind::Door:
	case ETDGNoiseKind::DoorSlam:
		if (Player && Noise.EmitterId == Player->GetUniqueID())
		{
			CountOpening(Noise);
		}
		break;
	case ETDGNoiseKind::EnemyAlert:
	case ETDGNoiseKind::EnemyWarning:
		if (Player && GetSound().Measure(Noise, Player->GetActorLocation(), 1.f).GetMargin() > 0.f)
		{
			LastWarning = GetSeconds();
		}
		break;
	default:
		break;
	}
}

void UTDGMatchRecorder::CountOpening(const FTDGNoise& Noise)
{
	// O ruído sai do meio do vão, com a porta já no estado novo.
	for (const UTDGPortalComponent* Portal : GetSound().GetPortals())
	{
		if (Portal->GetComponentLocation().Equals(Noise.Location, 1.0))
		{
			int32& Count = Portal->IsWalkable()
				? (Portal->IsOpen() ? Counters.DoorsOpened : Counters.DoorsClosed)
				: (Portal->IsOpen() ? Counters.WindowsOpened : Counters.WindowsClosed);
			++Count;
		}
	}
	Counters.MovedSoftly += Noise.Kind == ETDGNoiseKind::DoorSoft ? 1 : 0;
	Counters.Slammed += Noise.Kind == ETDGNoiseKind::DoorSlam ? 1 : 0;
	Counters.MovedInThunder += Weather.IsValid() && Weather->IsThundering() ? 1 : 0;
}

void UTDGMatchRecorder::HandleJudged(const FTDGNoise& Noise, const FTDGSoundSum& Sum)
{
	const bool bHeard = Sum.GetMargin() > 0.f;
	const bool bCovered = !bHeard && Sum.GetMargin() + Sum.Background > 0.f;
	if (bHeard || bCovered)
	{
		Write(bHeard ? TEXT("ela ouviu") : TEXT("encoberto"), FString::Printf(TEXT("nº %d: %s"), Noise.OriginId, *TDGCreatureText::Describe(Sum)));
	}

	const APawn* Player = GetPlayer();
	if (Player && Noise.EmitterId == Player->GetUniqueID() && Noise.Kind != ETDGNoiseKind::Breath)
	{
		Counters.NoisesHeard += bHeard ? 1 : 0;
		Counters.NoisesCovered += bCovered ? 1 : 0;
	}
}

void UTDGMatchRecorder::HandleState(ETDGEnemyState Previous, ETDGEnemyState Next)
{
	const TOptional<FTDGEvidence>& Target = Mind->GetTarget();
	const FString Why = !Target ? TEXT("nada") : Target->bTouch ? TEXT("toque") : TDGCreatureText::Describe(Target->Heard.Kind);
	Write(TEXT("estado"), FString::Printf(TEXT("%s, por %s, em %s"), *TDGCreatureText::Describe(Next), *Why, *Mind->GetPawn()->GetActorLocation().ToCompactString()));

	Counters.Investigations += Next == ETDGEnemyState::Investigate ? 1 : 0;
	Counters.Hunts += Next == ETDGEnemyState::Hunt && Previous != ETDGEnemyState::Attack ? 1 : 0;
}

void UTDGMatchRecorder::HandleFollowed(const FTDGEvidence& Evidence)
{
	const bool bNew = !Lead || Lead->OriginId != Evidence.Heard.OriginId;
	Lead = FLead{ TDGCreatureText::Describe(Evidence.Heard.Kind), TDGCreatureText::DescribePlace(Evidence.Heard), Evidence.Heard.Sum.GetMargin(), GetSeconds(), Evidence.Heard.OriginId };
	if (bNew)
	{
		Write(TEXT("segue"), FString::Printf(TEXT("%s nº %d, %s, imagina em %s"), *Lead->Kind, Lead->OriginId, *Lead->Place, *Evidence.Heard.Place.ToCompactString()));
	}
}

void UTDGMatchRecorder::HandleTouched(bool bFirst)
{
	++Counters.Touches;
	Write(TEXT("encostou"), bFirst ? TEXT("primeira vez, dá folga") : TEXT("vai atacar"));
}

void UTDGMatchRecorder::HandleGaveUp(const UTDGPortalComponent* NearestDoor)
{
	Write(TEXT("sem progresso"), NearestDoor ? NearestDoor->GetDisplayName().ToString() : FString());
}

void UTDGMatchRecorder::HandleDocument()
{
	Write(TEXT("documento"), TEXT("pego"));
}

void UTDGMatchRecorder::HandleNote()
{
	Write(TEXT("bilhete"), TEXT("lido"));
}

void UTDGMatchRecorder::HandleCall(ETDGCallState State, const ATDGPrototypePayphone* Phone)
{
	const bool bNumbered = State == ETDGCallState::Ringing || State == ETDGCallState::Open || State == ETDGCallState::Busy;
	Write(TEXT("orelhão"), TDGCreatureText::Describe(State) + (bNumbered ? TEXT(" ") + Phone->GetTyped() : FString()));
}

void UTDGMatchRecorder::HandleLightning()
{
	Write(TEXT("clima"), TEXT("relâmpago"));
}

void UTDGMatchRecorder::HandleThunder(bool bStarted)
{
	Counters.Thunders += bStarted ? 1 : 0;
	Write(TEXT("clima"), bStarted ? TEXT("trovão") : TEXT("fim do trovão"));
}

void UTDGMatchRecorder::Write(const TCHAR* Event, const FString& Detail)
{
	if (bRunning)
	{
		Events.Add(FString::Printf(TEXT("%d;%s;%s"), Milliseconds(GetSeconds()), Event, *Detail));
		UE_LOG(LogTDG, Log, TEXT("Criatura; %.2f; %s; %s"), GetSeconds(), Event, *Detail);
	}
}

void UTDGMatchRecorder::Save(const TCHAR* Ending) const
{
	const FString Key = FString::Printf(TEXT("%s;%d"), *TDGPlaytestFile::GetSession(), Number);

	// Tempos em milissegundos e distâncias em centímetros, sempre inteiros: o Excel em português
	// abre sem confundir separadores. Vazio quer dizer que não aconteceu.
	const auto Before = [this](float Seconds) { return FString::FromInt(Milliseconds(GetSeconds() - Seconds)); };
	const FTDGMatchCounters& C = Counters;
	FString Row = FString::Printf(TEXT("%s;%s;%d;%s;%s;%d;%d;"), *Key, *TDGPlaytestFile::GetBuildLabel(), Match.IsValid() ? Match->GetSeed() : 0,
		Match.IsValid() && Match->IsRaining() ? TEXT("chuva") : TEXT("seco"), Ending, Match.IsValid() && Match->HasDocument() ? 1 : 0, Milliseconds(GetSeconds()));
	Row += FString::Printf(TEXT("%d;%d;%d;%d;"), Milliseconds(C.Still), Milliseconds(C.Soft), Milliseconds(C.Walk), Milliseconds(C.Run));
	Row += FString::Printf(TEXT("%d;%d;%d;%d;%d;%d;%d;"), C.DoorsOpened, C.DoorsClosed, C.WindowsOpened, C.WindowsClosed, C.MovedSoftly, C.Slammed, C.TurnedTVOn);
	Row += FString::Printf(TEXT("%d;%d;%d;"), C.Thunders, C.MovedInThunder, Milliseconds(C.RunInThunder));
	Row += FString::Printf(TEXT("%d;%d;%d;%d;%d;"), C.NoisesHeard, C.NoisesCovered, C.Investigations, C.Hunts, C.Touches);
	Row += Lead ? FString::Printf(TEXT("%s;%s;%d;%s;"), *Lead->Kind, *Lead->Place, FMath::RoundToInt32(Lead->Margin * 100.f), *Before(Lead->Seconds)) : FString(TEXT(";;;;"));
	Row += LastWarning ? Before(*LastWarning) : FString();

	TDGPlaytestFile::Append(GetSummaryFile(), TEXT("sessao;partida;build;semente;clima;fim;documento;tempo_ms;"
		"parado_ms;leve_ms;andando_ms;correndo_ms;"
		"portas_abertas;portas_fechadas;janela_aberta;janela_fechada;com_cuidado;batidas;tv_ligada;"
		"trovoes;aberturas_no_trovao;correndo_no_trovao_ms;"
		"ruidos_ouvidos;ruidos_encobertos;investigacoes;cacadas;encontroes;"
		"ultimo_indicio;ultimo_indicio_lugar;ultimo_indicio_margem_cm;ultimo_indicio_antes_ms;ultimo_aviso_antes_ms"), Row + TEXT("\n"));

	FString Lines;
	for (const FString& Event : Events)
	{
		Lines += Key + TEXT(";") + Event + TEXT("\n");
	}
	TDGPlaytestFile::Append(GetEventsFile(), TEXT("sessao;partida;ms;acontecimento;detalhe"), Lines);
}

UTDGSoundSubsystem& UTDGMatchRecorder::GetSound() const
{
	return *GetWorld()->GetSubsystem<UTDGSoundSubsystem>();
}

APawn* UTDGMatchRecorder::GetPlayer() const
{
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	return Player ? Player->GetPawn() : nullptr;
}

float UTDGMatchRecorder::GetSeconds() const
{
	return GetOwner()->GetGameTimeSinceCreation();
}
