// Terra da Garoa

#include "Misc/AutomationTest.h"
#include "Prototype/TDGCreatureText.h"
#include "Tests/TDGCreatureSeries.h"
#include "Tests/TDGVisitor.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TDGCreatureLongRunTest
{
	/** T27: minutos de ruídos e portas ao acaso, e de ligações, se o mapa tiver telefones. Ela não pode ficar parada sem motivo. */
	struct FNeverStuckScene : public FTDGCreatureScene
	{
		FRandomStream Random;
		float NextNoise = 0.f;
		float NextDoor = 0.f;
		float NextCall = 0.f;
		TArray<ATDGPrototypeRoomPhone*> Phones;
		int32 Calls = 0;
		int32 Answered = 0;
		float StillSince = 0.f;
		FVector StillAt = FVector::ZeroVector;
		float LongestStill = 0.f;
		TSet<const ATDGRoomVolume*> Visited;
		int32 GaveUp = 0;
		const float Seconds;

		explicit FNeverStuckScene(int32 Seed = 1, float InSeconds = 180.f) : Random(Seed), Seconds(InSeconds) {}

		virtual void Start(FAutomationTestBase& Test) override
		{
			Stage.MovePlayer(FVector2D(100, -500)); // Na rua, longe das portas.
			Stage.Respawn(FVector2D(350, 800), Random.GetInitialSeed());
			Stage.Mind->OnGaveUp.AddLambda([this](const UTDGPortalComponent*) { ++GaveUp; });
			for (TActorIterator<ATDGPrototypeRoomPhone> It(Stage.World); It; ++It)
			{
				Phones.Add(*It);
				It->OnChanged.AddLambda([this](ETDGRoomPhoneState State) { Answered += State == ETDGRoomPhoneState::OffHook ? 1 : 0; });
			}
		}

		virtual bool Tick(FAutomationTestBase& Test) override
		{
			if (Elapsed > NextNoise)
			{
				NextNoise = Elapsed + Random.FRandRange(2.f, 9.f);
				const ETDGNoiseKind Kinds[] = { ETDGNoiseKind::Step, ETDGNoiseKind::RunStep, ETDGNoiseKind::Door, ETDGNoiseKind::DoorSlam };
				Stage.MakeNoise(Kinds[Random.RandHelper(4)], FVector2D(Random.FRandRange(20.f, 1580.f), Random.FRandRange(-300.f, 980.f)));
			}
			if (Elapsed > NextDoor)
			{
				NextDoor = Elapsed + Random.FRandRange(3.f, 10.f);
				TArray<ATDGPrototypeOpening*> Openings;
				for (TActorIterator<ATDGPrototypeOpening> It(Stage.World); It; ++It)
				{
					Openings.Add(*It);
				}
				ATDGPrototypeOpening* Opening = Openings[Random.RandHelper(Openings.Num())];
				if (Opening->CanInteract())
				{
					Opening->Interact(nullptr);
				}
			}
			if (Elapsed > NextCall && !Phones.IsEmpty())
			{
				// Um telefone toca, ou alguém põe o fone caído de volta no gancho.
				NextCall = Elapsed + Random.FRandRange(15.f, 40.f);
				ATDGPrototypeRoomPhone* Phone = Phones[Random.RandHelper(Phones.Num())];
				if (Phone->CanInteract())
				{
					Phone->Interact(nullptr);
				}
				else
				{
					Calls += Phone->StartRinging() ? 1 : 0;
				}
			}

			const FVector Location = Stage.Creature->GetActorLocation();
			Visited.Add(Stage.GetRoom(Location));
			const ETDGEnemyState State = Stage.Mind->GetState();
			if (State == ETDGEnemyState::Listen || State == ETDGEnemyState::Attack || FVector::Dist2D(Location, StillAt) > 50.0)
			{
				StillAt = Location;
				StillSince = Elapsed;
			}
			LongestStill = FMath::Max(LongestStill, Elapsed - StillSince);
			if (LongestStill > 10.f)
			{
				Test.AddError(FString::Printf(TEXT("T27, semente %d: aos %.0f s, ela está parada há 10 s em X=%.0f Y=%.0f, em %s."),
					Random.GetInitialSeed(), Elapsed, Location.X, Location.Y, *TDGCreatureText::Describe(State)));
				return true;
			}
			if (Elapsed < Seconds)
			{
				return false;
			}
			Test.TestEqual(TEXT("T27: não desistiu de nenhum caminho livre"), GaveUp, 0);
			Test.TestEqual(TEXT("T27: passou pelos quatro cômodos"), Visited.Num(), 4);
			Test.AddInfo(FString::Printf(TEXT("RONDA semente=%d segundos=%.0f maior_parada=%.1f desistiu=%d ligacoes=%d atendidas=%d"), Random.GetInitialSeed(), Elapsed, LongestStill, GaveUp, Calls, Answered));
			return true;
		}
	};

	/**
	 * T27 completo: seis minutos de jogo por semente, as pares na chuva. São horas de jogo, e por
	 * isso fica fora da suíte. Uso: -TDGFrom=1 -TDGCount=5.
	 */
	struct FLongRunSeries : public FTDGMatchSeries
	{
		TUniquePtr<FNeverStuckScene> Round;

		FLongRunSeries()
		{
			ReadSeeds();
			bRaining = Rains(Seeds[0]);
		}

		static bool Rains(int32 Seed) { return Seed % 2 == 0; }

		virtual bool Tick(FAutomationTestBase& Test, ATDGPrototypeMatch& Match, ATDGPlayerController& Player) override
		{
			if (!Round)
			{
				Test.TestEqual(TEXT("As sementes pares são na chuva"), Match.IsRaining(), Rains(Seeds[Current]));
				Round = MakeUnique<FNeverStuckScene>(Seeds[Current], 360.f);
				Round->Stage.Find();
				Round->Start(Test);
			}
			Round->Elapsed += Match.GetWorld()->GetDeltaSeconds();
			if (!Round->Tick(Test))
			{
				return false;
			}
			Round.Reset();
			TDGSetNextWeather(Rains(Seeds[Current] + 1));
			return true;
		}
	};

	/**
	 * T19: depois de seis minutos disso, com fones caídos e portas de qualquer jeito, quem joga ainda
	 * resolve o puzzle por teclas, do bilhete à saída. Ela some no fim, porque ser pego é outro assunto.
	 */
	struct FStillSolvableSeries : public FLongRunSeries
	{
		FTDGVisitor Visitor;
		bool bSolving = false;
		float SolvingSince = 0.f;
		bool bRang = false;

		FStillSolvableSeries() { Package = TDGPhoneMapPackage; }

		virtual bool Tick(FAutomationTestBase& Test, ATDGPrototypeMatch& Match, ATDGPlayerController& Player) override
		{
			UWorld& World = *Match.GetWorld();
			if (!bSolving)
			{
				bSolving = FLongRunSeries::Tick(Test, Match, Player);
				if (bSolving)
				{
					TActorIterator<ATDGEnemy>(&World)->Destroy();
					Player.GetPawn()->SetActorLocation(FVector(300, -300, 90), false, nullptr, ETeleportType::TeleportPhysics);
					Visitor = FTDGVisitor();
					Visitor.Way = TDGNoteTrip;
					Visitor.Way.Append(TDGServiceTrip);
					Visitor.Way.Append(TDGCallTrip(TEXT("2131"), false));
					Visitor.Way.Append(TDGShortestWay);
					SolvingSince = Match.GetSeconds();
					bRang = false;
				}
				return false;
			}
			Visitor.Play(World, Player);
			bRang |= TDGFindRoomPhone(World, TEXT("2131"))->GetState() == ETDGRoomPhoneState::Ringing;
			if (Match.GetState() == ETDGMatchState::Playing && Match.GetSeconds() - SolvingSince < 150.f)
			{
				return false;
			}
			const bool bSolved = bRang && Match.GetState() == ETDGMatchState::Won;
			Test.TestTrue(FString::Printf(TEXT("T19, semente %d: o puzzle ainda se resolve (parada %d de %d)"), Seeds[Current], Visitor.Stop, Visitor.Way.Num()), bSolved);
			Test.AddInfo(FString::Printf(TEXT("PUZZLE semente=%d resolvido=%d segundos=%.0f"), Seeds[Current], bSolved ? 1 : 0, Match.GetSeconds() - SolvingSince));
			Visitor.Hands.HoldOnly(Player, {});
			bSolving = false;
			return true;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGCreatureNeverStuckTest, "TerraDaGaroa.Creature.NeverStuck", TDGTestFlags)

bool FTDGCreatureNeverStuckTest::RunTest(const FString& Parameters)
{
	TDGPlayScene<TDGCreatureLongRunTest::FNeverStuckScene>(*this);
	return true;
}

TDG_MATCH_SERIES(FTDGCreatureLongRunTest, "TDGLong.Creature.NeverStuck", TDGCreatureLongRunTest::FLongRunSeries)
TDG_MATCH_SERIES(FTDGPhoneLongRunTest, "TDGLong.Phone.StillSolvable", TDGCreatureLongRunTest::FStillSolvableSeries)

#endif // WITH_DEV_AUTOMATION_TESTS
