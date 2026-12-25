// Terra da Garoa

#include "Camera/CameraActor.h"
#include "Components/StaticMeshComponent.h"
#include "Enemy/TDGEnemy.h"
#include "Enemy/TDGEnemyProfile.h"
#include "Engine/StaticMesh.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Prototype/TDGMatchRecorder.h"
#include "Prototype/TDGPrototypeDocument.h"
#include "Sound/TDGSoundSubsystem.h"
#include "Tests/TDGCreatureSeries.h"
#include "Tests/TDGKeyboardPlayer.h"
#include "Weather/TDGWeatherActor.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TDGCreatureMatchTest
{
	struct FStop
	{
		FVector2D Location;
		/** Porta a abrir daqui, se estiver fechada. */
		const TCHAR* Door = nullptr;
		bool bDocument = false;
	};

	/** O caminho mais curto da rua ao documento, e de volta. */
	const TArray<FStop> ShortestWay = {
		{ FVector2D(300, -90), TEXT("Porta_Rua") },
		{ FVector2D(300, 100) },
		{ FVector2D(330, 250) },
		{ FVector2D(500, 200) },
		{ FVector2D(760, 180) },
		{ FVector2D(1100, 170), TEXT("Porta_Escritorio") },
		{ FVector2D(1100, 400) },
		{ FVector2D(1340, 400) },
		{ FVector2D(1400, 660), nullptr, true },
		{ FVector2D(1340, 400) },
		{ FVector2D(1100, 400), TEXT("Porta_Escritorio") },
		{ FVector2D(1100, 170) },
		{ FVector2D(760, 180) },
		{ FVector2D(500, 200) },
		{ FVector2D(330, 250) },
		{ FVector2D(300, 100), TEXT("Porta_Rua") },
		{ FVector2D(300, -200) },
	};

	/** Parada opcional, com o lugar dela no caminho: abrir a janela do corredor. */
	const FStop WindowStop = { FVector2D(1290, 100), TEXT("Janela_Corredor") };
	constexpr int32 WindowIndex = 5;

	/**
	 * Decide como andar só pelo que se ouve dela, como na brincadeira de estátua: para quando ela
	 * para, pisa leve quando ela está perto e corre quando ela grita. Não olha onde ela está.
	 */
	struct FCarefulEar
	{
		struct FHeard
		{
			float Margin = 0.f;
			double Time = -100.0;
		};
		TSharedRef<FHeard> Step = MakeShared<FHeard>();
		TSharedRef<FHeard> Alert = MakeShared<FHeard>();
		TWeakObjectPtr<UTDGSoundSubsystem> Sound;

		void ListenTo(UWorld& World, const APawn& Body)
		{
			UTDGSoundSubsystem* Now = World.GetSubsystem<UTDGSoundSubsystem>();
			if (Sound == Now)
			{
				return;
			}
			Sound = Now;
			*Step = FHeard();
			*Alert = FHeard();
			Now->OnNoise.AddWeakLambda(&Body, [Now, &Body, Step = Step, Alert = Alert](const FTDGNoise& Noise)
			{
				const float Margin = Now->Measure(Noise, Body.GetActorLocation(), 1.f).GetMargin();
				if (Margin > 0.f && Noise.Kind == ETDGNoiseKind::EnemyStep)
				{
					*Step = { Margin, Now->GetWorld()->GetTimeSeconds() };
				}
				else if (Margin > 0.f && (Noise.Kind == ETDGNoiseKind::EnemyAlert || Noise.Kind == ETDGNoiseKind::EnemyWarning))
				{
					*Alert = { Margin, Now->GetWorld()->GetTimeSeconds() };
				}
			});
		}

		/** Vazio é ficar parado. */
		TOptional<ETDGGait> ChooseGait() const
		{
			const double Now = Sound->GetWorld()->GetTimeSeconds();
			if (Now - Alert->Time < 1.5)
			{
				return ETDGGait::Run;
			}
			const double Silence = Now - Step->Time;
			if (Silence > 4.0)
			{
				return ETDGGait::Walk; // Não se ouve um passo dela há tempo: está longe.
			}
			if (Silence > 0.8 && Step->Margin > 1.f)
			{
				return {}; // Os passos pararam. Ela está escutando.
			}
			return Step->Margin > 3.f ? ETDGGait::Soft : ETDGGait::Walk;
		}
	};

	/** Vai e volta pelo caminho mais curto, sem se esconder. Sempre no mesmo passo, ou escolhendo o passo pelo que ouve. */
	struct FVisitor
	{
		TArray<FStop> Way = ShortestWay;
		FTDGKeyboardPlayer Hands;
		ETDGGait Gait = ETDGGait::Walk;
		bool bCareful = false;
		FCarefulEar Ear;
		int32 Stop = 0;
		bool bAtStop = false;

		void Play(UWorld& World, ATDGPlayerController& Player)
		{
			Hands.Tick(World.GetDeltaSeconds());
			if (!Way.IsValidIndex(Stop))
			{
				Hands.HoldOnly(Player, {});
				return;
			}
			if (bCareful)
			{
				Ear.ListenTo(World, *Player.GetPawn());
				const TOptional<ETDGGait> Chosen = Ear.ChooseGait();
				if (!Chosen)
				{
					Hands.HoldOnly(Player, {});
					return;
				}
				Gait = *Chosen;
			}
			if (!bAtStop && IsShutOut(World, *Player.GetPawn()))
			{
				--Stop;
			}
			const FStop& Point = Way[Stop];
			if (!bAtStop && !Hands.WalkTo(Player, Point.Location, Gait))
			{
				return;
			}
			bAtStop = true;

			AActor* Target = nullptr;
			if (ATDGPrototypeOpening* Door = Point.Door ? TDGFindOpening(World, Point.Door) : nullptr)
			{
				if (Door->IsActorTickEnabled())
				{
					Hands.HoldOnly(Player, {});
					return; // Espera a folha parar.
				}
				Target = Door->GetPortal()->IsOpen() ? nullptr : Door;
			}
			else if (Point.bDocument && !TActorIterator<ATDGPrototypeDocument>(&World)->IsTaken())
			{
				Target = *TActorIterator<ATDGPrototypeDocument>(&World);
			}
			if (Target)
			{
				Hands.Use(Player, *Target, Gait);
				return;
			}
			++Stop;
			bAtStop = false;
		}

		/** Ele abriu uma porta com mola e demorou: ela se fechou, e ele ainda está do mesmo lado. */
		bool IsShutOut(const UWorld& World, const APawn& Body) const
		{
			const TCHAR* Door = Stop > 0 ? Way[Stop - 1].Door : nullptr;
			const UTDGPortalComponent* Portal = Door ? TDGFindOpening(World, Door)->GetPortal() : nullptr;
			if (!Portal || Portal->IsOpen())
			{
				return false;
			}
			const FVector2D Doorway(Portal->GetComponentLocation());
			return ((FVector2D(Body.GetActorLocation()) - Doorway) | (Way[Stop - 1].Location - Doorway)) > 0.0;
		}
	};

	/** Dá para ganhar jogando de verdade, com ela solta. */
	struct FWinSeries : public FTDGMatchSeries
	{
		FVisitor Visitor;
		int32 Caught = 0;

		FWinSeries() { Seeds = { 1, 2, 3, 4, 5, 6 }; }

		virtual bool Tick(FAutomationTestBase& Test, ATDGPrototypeMatch& Match, ATDGPlayerController& Player) override
		{
			if (Match.GetState() == ETDGMatchState::Playing && Match.GetSeconds() < 120.f)
			{
				Visitor.Play(*Match.GetWorld(), Player);
				return false;
			}
			Test.TestTrue(FString::Printf(TEXT("A partida %d termina em menos de 2 min"), Seeds[Current]), Match.GetState() != ETDGMatchState::Playing);
			if (Match.GetState() == ETDGMatchState::Won)
			{
				Test.TestTrue(TEXT("Só ganha com o documento"), Match.HasDocument());
				const UTDGSoundSubsystem* Sound = Match.GetWorld()->GetSubsystem<UTDGSoundSubsystem>();
				Test.TestTrue(TEXT("e só depois de sair do prédio"), Sound->GetRoomAt(Player.GetPawn()->GetActorLocation())->IsOutdoors());
				Test.AddInfo(FString::Printf(TEXT("Ganhou com a semente %d, em %.0f s, depois de ser pego %d vez(es)."), Seeds[Current], Match.GetSeconds(), Caught));
				Seeds.SetNum(Current + 1); // Uma vitória basta.
				return true;
			}
			++Caught;
			Visitor.Stop = 0;
			Visitor.bAtStop = false;
			Test.TestTrue(TEXT("Em seis partidas, quem só anda ganha pelo menos uma"), Current + 1 < Seeds.Num());
			return true;
		}
	};

	/** Ser pego acaba a partida, e ela recomeça sozinha do zero. */
	struct FLoseSeries : public FTDGMatchSeries
	{
		bool bWasCaught = false;
		bool bRestarted = false;

		FLoseSeries() { Seeds = { 3 }; }

		virtual bool Tick(FAutomationTestBase& Test, ATDGPrototypeMatch& Match, ATDGPlayerController& Player) override
		{
			if (bWasCaught && Match.GetState() == ETDGMatchState::Playing)
			{
				Test.TestFalse(TEXT("Na partida nova, o documento está de volta"), Match.HasDocument());
				Test.TestFalse(TEXT("e a porta que ele deixou aberta está fechada"), TDGFindOpening(*Match.GetWorld(), TEXT("Porta_Escritorio"))->GetPortal()->IsOpen());
				Test.TestTrue(TEXT("e o tempo começou de novo"), Match.GetSeconds() < 1.f);
				return true;
			}
			if (bWasCaught)
			{
				const bool bLate = Match.GetGameTimeSinceCreation() - Match.GetSeconds() > 3.f;
				Test.TestFalse(TEXT("A partida nova começa em até 3 s"), bLate);
				return bLate;
			}

			// Pega o documento, abre a porta e vai atrás dela, colado.
			if (!Match.HasDocument())
			{
				TActorIterator<ATDGPrototypeDocument>(Match.GetWorld())->Interact(nullptr);
				TDGFindOpening(*Match.GetWorld(), TEXT("Porta_Escritorio"))->Interact(nullptr);
			}
			const APawn* Creature = Match.GetMind() ? Match.GetMind()->GetPawn() : nullptr;
			if (Creature && Match.GetMind()->GetState() != ETDGEnemyState::Attack)
			{
				Player.GetPawn()->SetActorLocation(Creature->GetActorLocation() + Creature->GetActorForwardVector() * 64.0, false, nullptr, ETeleportType::TeleportPhysics);
			}
			if (Match.GetState() == ETDGMatchState::Caught)
			{
				bWasCaught = true;
				Test.TestTrue(TEXT("T33: do começo até ser pego, houve a folga e o aviso"), Match.GetSeconds() > 0.5f + 1.2f + 0.5f);
				TDGSetNextSeed(4);
			}
			else if (Match.GetSeconds() > 20.f)
			{
				Test.AddError(TEXT("Colado nela por 20 s, e ela não o pegou."));
				return true;
			}
			return false;
		}
	};

	/** Só ganha quem leva o documento até a rua. Encostar na parede dela, por dentro, não vale. */
	struct FEmptyHandedSeries : public FTDGMatchSeries
	{
		int32 Frame = 0;

		virtual bool Tick(FAutomationTestBase& Test, ATDGPrototypeMatch& Match, ATDGPlayerController& Player) override
		{
			const auto Teleport = [&Player](double X, double Y)
			{
				Player.GetPawn()->SetActorLocation(FVector(X, Y, 90), false, nullptr, ETeleportType::TeleportPhysics);
			};
			switch (++Frame)
			{
			case 1:
				Teleport(300.0, 200.0);
				break;
			case 5:
				Teleport(300.0, -200.0);
				break;
			case 10:
				Test.TestTrue(TEXT("Entrar e sair sem o documento não acaba a partida"), Match.GetState() == ETDGMatchState::Playing);
				TActorIterator<ATDGPrototypeDocument>(Match.GetWorld())->Interact(nullptr);
				Teleport(400.0, 450.0); // Longe da rua, para a volta contar como uma chegada nova.
				break;
			case 15:
				Teleport(1000.0, 60.0);
				break;
			case 20:
				Test.TestTrue(TEXT("Com ele, junto à parede do corredor, a partida continua"), Match.GetState() == ETDGMatchState::Playing);
				Teleport(400.0, 450.0);
				break;
			case 25:
				Teleport(300.0, 60.0);
				break;
			case 30:
				Test.TestTrue(TEXT("e junto à porta da rua fechada também"), Match.GetState() == ETDGMatchState::Playing);
				Teleport(300.0, -200.0);
				break;
			case 35:
				Test.TestTrue(TEXT("Na rua, acaba"), Match.GetState() == ETDGMatchState::Won);
				return true;
			}
			return false;
		}
	};

	/** P abre o painel, R recomeça e C recomeça com o outro clima, tudo pelas teclas. */
	struct FKeysSeries : public FTDGMatchSeries
	{
		struct FRestart
		{
			FKey Key;
			bool bRains;
		};
		const TArray<FRestart> Restarts = { { EKeys::R, false }, { EKeys::C, true }, { EKeys::R, true }, { EKeys::C, false } };
		int32 Done = -1;
		int32 Frame = 0;
		TWeakObjectPtr<ATDGPrototypeMatch> Now;

		virtual bool Tick(FAutomationTestBase& Test, ATDGPrototypeMatch& Match, ATDGPlayerController& Player) override
		{
			if (Now != &Match)
			{
				Now = &Match;
				Frame = 0;
				++Done;
				Test.TestFalse(TEXT("Cada partida começa com o painel fechado"), Match.IsPanelOpen());
				const bool bRains = Done > 0 && Restarts[Done - 1].bRains;
				Test.TestEqual(FString::Printf(TEXT("Chuva na partida %d"), Done + 1), Match.IsRaining(), bRains);
				int32 WithDrizzle = 0;
				for (TActorIterator<ACameraActor> It(Match.GetWorld()); It; ++It)
				{
					TInlineComponentArray<UStaticMeshComponent*> Meshes(*It);
					if (Meshes.ContainsByPredicate([](const UStaticMeshComponent* Mesh) { return GetNameSafe(Mesh->GetStaticMesh()).StartsWith(TEXT("SM_RainCard")); }))
					{
						++WithDrizzle;
						Test.TestEqual(TEXT("A garoa na frente da câmera aparece só quando chove"), !It->IsHidden(), bRains);
					}
				}
				Test.TestEqual(TEXT("As duas câmeras da rua têm garoa"), WithDrizzle, 2);
				if (Done == Restarts.Num())
				{
					return true;
				}
			}
			const FKey Key = Restarts[Done].Key;
			switch (++Frame)
			{
			case 1:
				TDGSendKey(Player, EKeys::P, IE_Pressed);
				break;
			case 8:
				TDGSendKey(Player, EKeys::P, IE_Released);
				Test.TestTrue(TEXT("P abre o painel"), Match.IsPanelOpen());
				break;
			case 10:
				TDGSendKey(Player, Key, IE_Pressed);
				break;
			case 120:
				Test.AddError(FString::Printf(TEXT("%s não recomeçou a partida."), *Key.ToString()));
				return true;
			}
			return false;
		}
	};

	/** T30: a mesma semente e os mesmos toques dão a mesma partida, ruído por ruído. */
	struct FSameSeedSeries : public FTDGMatchSeries
	{
		FVisitor Visitor;
		TArray<FString> First;
		bool bNoise = false;

		FSameSeedSeries()
		{
			Seeds = { 12, 12, 13 };
			bRaining = true; // Os trovões também saem da semente.
		}

		virtual bool Tick(FAutomationTestBase& Test, ATDGPrototypeMatch& Match, ATDGPlayerController& Player) override
		{
			if (Match.GetSeconds() < 25.f && Match.GetState() == ETDGMatchState::Playing)
			{
				if (!bNoise && Match.GetSeconds() > 1.f)
				{
					// Ao lado dela, para ela ter de imaginar de onde veio. Na chuva, o robô pode terminar sem ser ouvido.
					bNoise = true;
					UTDGSoundSubsystem& Sound = *Match.GetWorld()->GetSubsystem<UTDGSoundSubsystem>();
					const FVector Her = Match.GetMind()->GetPawn()->GetActorLocation();
					const FVector Middle = Sound.GetRoomAt(Her)->GetBounds().GetCenter();
					Sound.MakeNoise(ETDGNoiseKind::Step, Her + (Middle - Her).GetSafeNormal2D() * 100.0, nullptr);
				}
				Visitor.Play(*Match.GetWorld(), Player);
				return false;
			}
			Visitor.Hands.HoldOnly(Player, {});
			Visitor = FVisitor();
			bNoise = false;
			const TArray<FString>& Record = Match.GetRecorder().GetEvents();
			if (Current == 0)
			{
				First = Record;
				Test.TestTrue(FString::Printf(TEXT("T30: o registro tem o que comparar (%d linhas)"), First.Num()), First.Num() > 60);
				const auto Has = [&Record](const TCHAR* Part) { return Record.ContainsByPredicate([Part](const FString& Line) { return Line.Contains(Part); }); };
				Test.TestTrue(TEXT("T30: com tudo o que a semente sorteia, que é ronda, trovão e lugar imaginado"), Has(TEXT(";clima;relâmpago")) && Has(TEXT(", imagina em ")));
			}
			else if (Current == 1)
			{
				TDGCompareRecords(Test, TEXT("T30: a mesma semente dá a mesma partida"), First, Record);
			}
			else
			{
				Test.TestTrue(TEXT("T30: e outra semente dá outra partida"), Record != First);
			}
			return true;
		}
	};

	/** Duas partidas em imagens, com o painel aberto. Não confere nada sozinho: use com -TDGShots. */
	struct FScreensSeries : public FTDGMatchSeries
	{
		FVisitor Visitor;
		int32 Shot = 0;

		FScreensSeries() { Seeds = { 1, 3 }; }

		virtual bool Tick(FAutomationTestBase& Test, ATDGPrototypeMatch& Match, ATDGPlayerController& Player) override
		{
			const float Now = Match.GetGameTimeSinceCreation();
			if (Now > 1.5f * (Shot + 1))
			{
				TDGTakeShot(FString::Printf(TEXT("match_%d_%02d"), Seeds[Current], Shot++));
				if (Shot == 2 && Current == 0)
				{
					TDGSendKey(Player, EKeys::P, IE_Pressed);
				}
			}
			if (Match.GetState() == ETDGMatchState::Playing)
			{
				Visitor.Play(*Match.GetWorld(), Player);
				return false;
			}
			if (Now < Match.GetSeconds() + 1.6f)
			{
				return false;
			}
			Visitor = FVisitor();
			Shot = 0;
			return true;
		}
	};

	/** Troca números do perfil dela só na memória. Uso: -TDGSet=HuntSpeed:380,GraceSeconds:1. */
	void TryNumbers(const UTDGEnemyProfile& Profile)
	{
		FString List;
		FParse::Value(FCommandLine::Get(), TEXT("TDGSet="), List, false);
		TArray<FString> Pairs;
		List.ParseIntoArray(Pairs, TEXT(","));
		for (const FString& Pair : Pairs)
		{
			FString Name;
			FString Value;
			if (Pair.Split(TEXT(":"), &Name, &Value))
			{
				const FFloatProperty* Property = FindFProperty<FFloatProperty>(UTDGEnemyProfile::StaticClass(), *Name);
				check(Property);
				Property->SetPropertyValue_InContainer(const_cast<UTDGEnemyProfile*>(&Profile), FCString::Atof(*Value));
			}
		}
	}

	/** Fora da suíte. Com -TDGShots, fotografa a garoa em quadros seguidos e cada cômodo antes e durante o clarão. */
	struct FWeatherScreensSeries : public FTDGMatchSeries
	{
		const TArray<FVector2D> Places = { { 300, -300 }, { 1200, -300 }, { 300, 300 }, { 1000, 150 }, { 1250, 650 }, { 400, 800 } };
		int32 Place = -1;
		int32 RainFrame = 0;
		float ArrivedAt = 0.f;
		bool bBefore = false;
		TSharedRef<int32> SinceFlash = MakeShared<int32>(-1);
		ATDGWeatherActor* Weather = nullptr;

		FWeatherScreensSeries() { bRaining = true; }

		void GoTo(int32 Next, ATDGPlayerController& Player)
		{
			Place = Next;
			ArrivedAt = Weather->GetGameTimeSinceCreation();
			bBefore = false;
			*SinceFlash = -1;
			Player.GetPawn()->SetActorLocation(FVector(Places[Place], 90.0), false, nullptr, ETeleportType::TeleportPhysics);
			Weather->SetRaining(false); // Recomeçar a chuva traz o primeiro relâmpago logo.
			Weather->SetRaining(true);
		}

		virtual bool Tick(FAutomationTestBase& Test, ATDGPrototypeMatch& Match, ATDGPlayerController& Player) override
		{
			if (Place < 0)
			{
				Match.GetMind()->GetPawn()->Destroy(); // As imagens são do clima, e ela interromperia.
				Weather = *TActorIterator<ATDGWeatherActor>(Match.GetWorld());
				Weather->OnLightning.AddLambda([SinceFlash = SinceFlash]() { *SinceFlash = 0; });
				TDGFindOpening(*Match.GetWorld(), TEXT("Janela_Corredor"))->Interact(nullptr);
				GoTo(0, Player);
			}
			const float Here = Weather->GetGameTimeSinceCreation() - ArrivedAt;
			if (Place == 0 && Here > 2.f && RainFrame < 4)
			{
				TDGTakeShot(FString::Printf(TEXT("chuva_%d"), RainFrame++)); // Um por quadro, para ver para onde ela vai.
				return false;
			}
			if (!bBefore && Here > 3.f)
			{
				bBefore = true;
				TDGTakeShot(FString::Printf(TEXT("clarao_%d_antes"), Place));
			}
			if (*SinceFlash < 0 || ++*SinceFlash < 3)
			{
				return false;
			}
			if (*SinceFlash == 3)
			{
				TDGTakeShot(FString::Printf(TEXT("clarao_%d_durante"), Place));
				return false;
			}
			if (Place + 1 == Places.Num())
			{
				return true;
			}
			GoTo(Place + 1, Player);
			return false;
		}
	};

	/**
	 * Quantas partidas cada jeito de andar ganha. Não é um teste: serve para ajustar a
	 * dificuldade, e por isso fica fora da suíte. Uso: -TDGGait=0|1|2|3 -TDGFrom=1 -TDGCount=10,
	 * -TDGRain para chover, -TDGWindow para ele abrir a janela do corredor no caminho e -TDGSpring=0
	 * para tirar a mola da porta da rua. O jeito 3 escolhe o passo pelo que ouve dela.
	 */
	struct FWinRateSeries : public FTDGMatchSeries
	{
		FVisitor Visitor;
		int32 GaitIndex = 1;
		int32 Won = 0;
		int32 Lost = 0;
		int32 LostOnWayBack = 0;
		int32 Unfinished = 0;
		float Seconds = 0.f;
		float SpringSeconds = -1.f;

		FWinRateSeries()
		{
			FParse::Value(FCommandLine::Get(), TEXT("TDGGait="), GaitIndex);
			FParse::Value(FCommandLine::Get(), TEXT("TDGSpring="), SpringSeconds);
			bRaining = FParse::Param(FCommandLine::Get(), TEXT("TDGRain"));
			ReadSeeds();
			Prepare();
		}

		void Prepare()
		{
			Visitor = FVisitor();
			if (FParse::Param(FCommandLine::Get(), TEXT("TDGWindow")))
			{
				Visitor.Way.Insert(WindowStop, WindowIndex);
			}
			Visitor.bCareful = GaitIndex == 3;
			Visitor.Gait = Visitor.bCareful ? ETDGGait::Walk : static_cast<ETDGGait>(GaitIndex);
		}

		virtual bool Tick(FAutomationTestBase& Test, ATDGPrototypeMatch& Match, ATDGPlayerController& Player) override
		{
			if (Match.GetState() == ETDGMatchState::Playing && Match.GetSeconds() < 180.f)
			{
				if (Match.GetMind())
				{
					TryNumbers(CastChecked<ATDGEnemy>(Match.GetMind()->GetPawn())->GetProfile());
				}
				if (SpringSeconds >= 0.f)
				{
					TDGFindOpening(*Match.GetWorld(), TEXT("Porta_Rua"))->SetSpring(SpringSeconds);
				}
				Visitor.Play(*Match.GetWorld(), Player);
				return false;
			}
			const int32 Stop = Visitor.Stop;
			Visitor.Hands.HoldOnly(Player, {});
			Prepare();

			const bool bWon = Match.GetState() == ETDGMatchState::Won;
			const bool bLost = Match.GetState() == ETDGMatchState::Caught;
			(bWon ? Won : bLost ? Lost : Unfinished)++;
			LostOnWayBack += bLost && Match.HasDocument() ? 1 : 0;
			Seconds += bWon ? Match.GetSeconds() : 0.f;
			Test.AddInfo(FString::Printf(TEXT("PARTIDA semente=%d jeito=%d fim=%s tempo=%.0f ponto=%d"), Seeds[Current], GaitIndex,
				bWon ? TEXT("ganhou") : bLost ? TEXT("pego") : TEXT("tempo"), Match.GetSeconds(), Stop));
			return true;
		}

		virtual void Finish(FAutomationTestBase& Test) override
		{
			Test.AddInfo(FString::Printf(TEXT("RESULTADO jeito=%d ganhou=%d perdeu=%d na_volta=%d sem_fim=%d tempo_medio=%.0f"), GaitIndex, Won, Lost, LostOnWayBack, Unfinished, Won > 0 ? Seconds / Won : 0.f));
		}
	};
}

TDG_MATCH_SERIES(FTDGMatchWinTest, "TerraDaGaroa.Creature.Match.CanBeWon", TDGCreatureMatchTest::FWinSeries)
TDG_MATCH_SERIES(FTDGMatchLoseTest, "TerraDaGaroa.Creature.Match.CaughtRestarts", TDGCreatureMatchTest::FLoseSeries)
TDG_MATCH_SERIES(FTDGMatchDocumentTest, "TerraDaGaroa.Creature.Match.NeedsTheDocument", TDGCreatureMatchTest::FEmptyHandedSeries)
TDG_MATCH_SERIES(FTDGMatchKeysTest, "TerraDaGaroa.Creature.Match.KeysWork", TDGCreatureMatchTest::FKeysSeries)
TDG_MATCH_SERIES(FTDGMatchSeedTest, "TerraDaGaroa.Creature.Match.SameSeedSameMatch", TDGCreatureMatchTest::FSameSeedSeries)
TDG_MATCH_SERIES(FTDGMatchScreensTest, "TDGLong.Creature.Screens", TDGCreatureMatchTest::FScreensSeries)
TDG_MATCH_SERIES(FTDGMatchWeatherScreensTest, "TDGLong.Creature.WeatherScreens", TDGCreatureMatchTest::FWeatherScreensSeries)
TDG_MATCH_SERIES(FTDGMatchWinRateTest, "TDGLong.Creature.WinRate", TDGCreatureMatchTest::FWinRateSeries)

#endif // WITH_DEV_AUTOMATION_TESTS
