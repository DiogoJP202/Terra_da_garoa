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
#include "Sound/TDGSoundSubsystem.h"
#include "TerraDaGaroa.h"
#include "Tests/TDGCreatureSeries.h"
#include "Tests/TDGVisitor.h"
#include "Weather/TDGWeatherActor.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TDGCreatureMatchTest
{
	/** Parada opcional, com o lugar dela no caminho: abrir a janela do corredor. */
	const FTDGVisitorStop WindowStop = { FVector2D(1290, 100), TEXT("Janela_Corredor") };
	constexpr int32 WindowIndex = 5;

	/** Dá para ganhar jogando de verdade, com ela solta. */
	struct FWinSeries : public FTDGMatchSeries
	{
		TArray<FTDGVisitorStop> Way = TDGShortestWay;
		FTDGVisitor Visitor;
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
				CheckVictory(Test, Match);
				Seeds.SetNum(Current + 1); // Uma vitória basta.
				return true;
			}
			++Caught;
			Visitor = FTDGVisitor();
			Visitor.Way = Way;
			Test.TestTrue(TEXT("Em seis partidas, quem só anda ganha pelo menos uma"), Current + 1 < Seeds.Num());
			return true;
		}

		virtual void CheckVictory(FAutomationTestBase& Test, const ATDGPrototypeMatch& Match) {}
	};

	/** O puzzle do telefone inteiro, por teclas: ler o bilhete, ligar para o serviço, esperar ela atender e entrar. */
	struct FPhoneWinSeries : public FWinSeries
	{
		FPhoneWinSeries()
		{
			Package = TDGPhoneMapPackage;
			Way = TDGNoteTrip;
			Way.Append(TDGCallTrip(TEXT("2131"), true));
			Way.Append(TDGShortestWay);
			Visitor.Way = Way;
		}

		virtual void CheckVictory(FAutomationTestBase& Test, const ATDGPrototypeMatch& Match) override
		{
			const TCHAR* Story[] = { TEXT(";bilhete;lido"), TEXT(";orelhão;linha livre"), TEXT(";orelhão;discando"), TEXT(";orelhão;chamando 2131"),
				TEXT(";orelhão;linha aberta 2131"), TEXT(";fim;ganhou") };
			int32 Told = 0;
			int32 PhoneLines = 0;
			for (const FString& Event : Match.GetRecorder().GetEvents())
			{
				Told += Told < UE_ARRAY_COUNT(Story) && Event.Contains(Story[Told]) ? 1 : 0;
				PhoneLines += Event.Contains(TEXT("disco")) || Event.Contains(TEXT("estalo")) ? 1 : 0;
			}
			Test.TestEqual(TEXT("O registro conta a ligação na ordem em que ela aconteceu"), Told, static_cast<int32>(UE_ARRAY_COUNT(Story)));
			Test.TestEqual(TEXT("sem uma linha por estalo do disco"), PhoneLines, 0);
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
				TActorIterator<ATDGPrototypeDocument>(Match.GetWorld())->Interact(Player.GetPawn());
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
				TActorIterator<ATDGPrototypeDocument>(Match.GetWorld())->Interact(Player.GetPawn());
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
		FTDGVisitor Visitor;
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
			Visitor = FTDGVisitor();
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
		FTDGVisitor Visitor;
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
			Visitor = FTDGVisitor();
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
	 *
	 * Com -TDGPhoneMap, no mapa do telefone. Lá, -TDGCall=2131 liga para esse ramal antes de entrar,
	 * -TDGNote busca o bilhete antes de ligar e -TDGWaits espera no fone até ela atender.
	 *
	 * -TDGEvents escreve no log tudo o que aconteceu em cada partida.
	 */
	struct FWinRateSeries : public FTDGMatchSeries
	{
		FTDGVisitor Visitor;
		int32 GaitIndex = 1;
		int32 Won = 0;
		int32 Lost = 0;
		int32 LostOnWayBack = 0;
		int32 Unfinished = 0;
		float Seconds = 0.f;
		float SpringSeconds = -1.f;
		FString Extension;

		/** Segundos de partida em que cada coisa aconteceu, ou -1. */
		struct FCallTimes
		{
			float Rang = -1.f;
			float Answered = -1.f;
			float Left = -1.f;
			float Document = -1.f;

			void Watch(const ATDGPrototypeMatch& Match, const FString& Extension)
			{
				const UWorld& World = *Match.GetWorld();
				const ATDGPrototypeRoomPhone& Phone = *TDGFindRoomPhone(World, Extension);
				const ETDGRoomPhoneState State = Phone.GetState();
				const auto Mark = [Now = Match.GetSeconds()](float& Time, bool bHappened) { Time = Time < 0.f && bHappened ? Now : Time; };
				Mark(Rang, State == ETDGRoomPhoneState::Ringing);
				Mark(Answered, Rang >= 0.f && State == ETDGRoomPhoneState::OffHook);
				Mark(Document, Match.HasDocument());
				if (Answered >= 0.f && Match.GetMind())
				{
					const UTDGSoundSubsystem* Sound = World.GetSubsystem<UTDGSoundSubsystem>();
					Mark(Left, Sound->GetRoomAt(Match.GetMind()->GetPawn()->GetActorLocation()) != Sound->GetRoomAt(Phone.GetActorLocation()));
				}
			}
		};
		FCallTimes Times;

		FWinRateSeries()
		{
			FParse::Value(FCommandLine::Get(), TEXT("TDGGait="), GaitIndex);
			FParse::Value(FCommandLine::Get(), TEXT("TDGSpring="), SpringSeconds);
			bRaining = FParse::Param(FCommandLine::Get(), TEXT("TDGRain"));
			FParse::Value(FCommandLine::Get(), TEXT("TDGCall="), Extension);
			if (FParse::Param(FCommandLine::Get(), TEXT("TDGPhoneMap")))
			{
				Package = TDGPhoneMapPackage;
			}
			ReadSeeds();
			Prepare();
		}

		void Prepare()
		{
			Visitor = FTDGVisitor();
			if (FParse::Param(FCommandLine::Get(), TEXT("TDGWindow")))
			{
				Visitor.Way.Insert(WindowStop, WindowIndex);
			}
			if (!Extension.IsEmpty())
			{
				Visitor.Way.Insert(TDGCallTrip(*Extension, FParse::Param(FCommandLine::Get(), TEXT("TDGWaits"))), 0);
			}
			if (FParse::Param(FCommandLine::Get(), TEXT("TDGNote")))
			{
				Visitor.Way.Insert(TDGNoteTrip, 0);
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
				if (!Extension.IsEmpty())
				{
					Times.Watch(Match, Extension);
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
			if (FParse::Param(FCommandLine::Get(), TEXT("TDGEvents")))
			{
				for (const FString& Event : Match.GetRecorder().GetEvents())
				{
					UE_LOG(LogTDG, Display, TEXT("ACONTECEU semente=%d %s"), Seeds[Current], *Event);
				}
			}
			if (!Extension.IsEmpty())
			{
				Test.AddInfo(FString::Printf(TEXT("LIGACAO semente=%d tocou=%.1f atendeu=%.1f saiu=%.1f documento=%.1f"), Seeds[Current], Times.Rang, Times.Answered, Times.Left, Times.Document));
				Times = FCallTimes();
			}
			return true;
		}

		virtual void Finish(FAutomationTestBase& Test) override
		{
			Test.AddInfo(FString::Printf(TEXT("RESULTADO jeito=%d ganhou=%d perdeu=%d na_volta=%d sem_fim=%d tempo_medio=%.0f"), GaitIndex, Won, Lost, LostOnWayBack, Unfinished, Won > 0 ? Seconds / Won : 0.f));
		}
	};
}

TDG_MATCH_SERIES(FTDGMatchWinTest, "TerraDaGaroa.Creature.Match.CanBeWon", TDGCreatureMatchTest::FWinSeries)
TDG_MATCH_SERIES(FTDGMatchPhoneWinTest, "TerraDaGaroa.Phone.CanBeWon", TDGCreatureMatchTest::FPhoneWinSeries)
TDG_MATCH_SERIES(FTDGMatchLoseTest, "TerraDaGaroa.Creature.Match.CaughtRestarts", TDGCreatureMatchTest::FLoseSeries)
TDG_MATCH_SERIES(FTDGMatchDocumentTest, "TerraDaGaroa.Creature.Match.NeedsTheDocument", TDGCreatureMatchTest::FEmptyHandedSeries)
TDG_MATCH_SERIES(FTDGMatchKeysTest, "TerraDaGaroa.Creature.Match.KeysWork", TDGCreatureMatchTest::FKeysSeries)
TDG_MATCH_SERIES(FTDGMatchSeedTest, "TerraDaGaroa.Creature.Match.SameSeedSameMatch", TDGCreatureMatchTest::FSameSeedSeries)
TDG_MATCH_SERIES(FTDGMatchScreensTest, "TDGLong.Creature.Screens", TDGCreatureMatchTest::FScreensSeries)
TDG_MATCH_SERIES(FTDGMatchWeatherScreensTest, "TDGLong.Creature.WeatherScreens", TDGCreatureMatchTest::FWeatherScreensSeries)
TDG_MATCH_SERIES(FTDGMatchWinRateTest, "TDGLong.Creature.WinRate", TDGCreatureMatchTest::FWinRateSeries)

#endif // WITH_DEV_AUTOMATION_TESTS
