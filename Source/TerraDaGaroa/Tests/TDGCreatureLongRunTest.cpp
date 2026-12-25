// Terra da Garoa

#include "Misc/AutomationTest.h"
#include "Prototype/TDGCreatureText.h"
#include "Tests/TDGCreatureSeries.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TDGCreatureLongRunTest
{
	/** T27: minutos de ruídos e portas ao acaso. Ela não pode ficar parada sem motivo. */
	struct FNeverStuckScene : public FTDGCreatureScene
	{
		FRandomStream Random;
		float NextNoise = 0.f;
		float NextDoor = 0.f;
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
			Test.AddInfo(FString::Printf(TEXT("RONDA semente=%d segundos=%.0f maior_parada=%.1f desistiu=%d"), Random.GetInitialSeed(), Elapsed, LongestStill, GaveUp));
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
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGCreatureNeverStuckTest, "TerraDaGaroa.Creature.NeverStuck", TDGTestFlags)

bool FTDGCreatureNeverStuckTest::RunTest(const FString& Parameters)
{
	TDGPlayScene<TDGCreatureLongRunTest::FNeverStuckScene>(*this);
	return true;
}

TDG_MATCH_SERIES(FTDGCreatureLongRunTest, "TDGLong.Creature.NeverStuck", TDGCreatureLongRunTest::FLongRunSeries)

#endif // WITH_DEV_AUTOMATION_TESTS
