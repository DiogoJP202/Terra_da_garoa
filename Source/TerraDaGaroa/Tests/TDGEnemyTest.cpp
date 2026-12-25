// Terra da Garoa

#include "Enemy/TDGEnemy.h"
#include "Enemy/TDGEnemyController.h"
#include "Enemy/TDGEnemyProfile.h"
#include "Enemy/TDGEnemyRules.h"
#include "Enemy/TDGEvidence.h"
#include "Misc/AutomationTest.h"
#include "Sound/TDGPortalComponent.h"
#include "Sound/TDGRoomVolume.h"
#include "Sound/TDGSoundSubsystem.h"
#include "Tests/TDGTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TDGEnemyTest
{
	/** Um cômodo vazio com a criatura no centro e o jogador na frente dela. */
	struct FArena : public FTDGTestWorld
	{
		ATDGEnemy* Creature = nullptr;
		ATDGEnemyController* Mind = nullptr;
		ATDGCharacter* Player = nullptr;

		explicit FArena(double PlayerDistance)
		{
			GetTestWorld()->SpawnActor<ATDGRoomVolume>(FVector(0, 0, 150), FRotator::ZeroRotator)->Setup(FVector(1000, 1000, 150), false);
			Player = SpawnPlayer<ATDGPlayerController>(FVector(PlayerDistance, 0, 90));
			Creature = GetTestWorld()->SpawnActor<ATDGEnemy>(FVector(0, 0, 90), FRotator::ZeroRotator);
			Mind = CastChecked<ATDGEnemyController>(Creature->GetController());
			Mind->SetSeed(1);
		}

		double GetTime() { return GetTestWorld()->GetTimeSeconds(); }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGEnemyRulesTest, "TerraDaGaroa.Enemy.StateRules", TDGTestFlags)

bool FTDGEnemyRulesTest::RunTest(const FString& Parameters)
{
	using enum ETDGEnemyState;

	struct FCase
	{
		const TCHAR* What;
		ETDGEnemyState From;
		FTDGEnemySituation Now;
		ETDGEnemyState To;
	};
	const auto Hears = [](float News) { FTDGEnemySituation Now; Now.News = News; return Now; };
	const auto HearsOutside = [](float News) { FTDGEnemySituation Now; Now.News = News; Now.bNowhereToGo = true; return Now; };
	const auto Ends = [](bool bSearching) { FTDGEnemySituation Now; Now.bDone = true; Now.bSearching = bSearching; return Now; };
	const auto Touches = [](bool bFirst) { FTDGEnemySituation Now; Now.bTouched = true; Now.bFirstTouch = bFirst; return Now; };

	const FCase Cases[] = {
		{ TEXT("Nada muda"), Patrol, FTDGEnemySituation(), Patrol },
		{ TEXT("Na ronda, um ruído fraco a faz parar e escutar"), Patrol, Hears(2.f), Listen },
		{ TEXT("Três metros de margem ainda é pouco"), Patrol, Hears(3.f), Listen },
		{ TEXT("Acima disso, ela vai conferir"), Patrol, Hears(3.1f), Investigate },
		{ TEXT("Com oito, ainda anda"), Patrol, Hears(8.f), Investigate },
		{ TEXT("Acima disso, corre"), Patrol, Hears(8.1f), Hunt },
		{ TEXT("De tempos em tempos, para e escuta"), Patrol, Ends(false), Listen },
		{ TEXT("Escutou e não ouviu nada"), Listen, Ends(false), Patrol },
		{ TEXT("Escutou na porta e entra para procurar"), Listen, Ends(true), Investigate },
		{ TEXT("Um ruído fraco não a tira da escuta"), Listen, Hears(2.f), Listen },
		{ TEXT("Um claro tira"), Listen, Hears(5.f), Investigate },
		{ TEXT("Procurou em tudo"), Investigate, Ends(true), Listen },
		{ TEXT("Um ruído forte a faz correr"), Investigate, Hears(9.f), Hunt },
		{ TEXT("Correndo, um ruído fraco não a acalma"), Hunt, Hears(1.f), Hunt },
		{ TEXT("Chegou correndo e procura"), Hunt, Ends(true), Investigate },
		{ TEXT("Chegou correndo aonde não pode entrar"), Hunt, Ends(false), Listen },
		{ TEXT("T33: o primeiro encontrão só a faz caçar"), Patrol, Touches(true), Hunt },
		{ TEXT("T33: até no meio de uma caça"), Hunt, Touches(true), Hunt },
		{ TEXT("T33: o segundo é ataque"), Hunt, Touches(false), Attack },
		{ TEXT("Encostar vale em qualquer estado"), Listen, Touches(false), Attack },
		{ TEXT("Já está na porta da rua, e o ruído vem de fora: escuta"), Patrol, HearsOutside(5.f), Listen },
		{ TEXT("Continua a ouvir alguém lá fora: continua escutando"), Listen, HearsOutside(5.f), Listen },
		{ TEXT("Nem um ruído forte a faz correr sem sair do lugar"), Listen, HearsOutside(20.f), Listen },
		{ TEXT("Nada interrompe o golpe"), Attack, Hears(20.f), Attack },
		{ TEXT("Nem um ruído da rua"), Attack, HearsOutside(20.f), Attack },
		{ TEXT("Errou o golpe e volta a caçar"), Attack, Ends(true), Hunt },
	};
	for (const FCase& Case : Cases)
	{
		const ETDGEnemyState Next = TDGEnemyRules::NextState(Case.From, Case.Now, 3.f, 8.f);
		TestEqual(Case.What, UEnum::GetDisplayValueAsText(Next).ToString(), UEnum::GetDisplayValueAsText(Case.To).ToString());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGMemoryFadesTest, "TerraDaGaroa.Enemy.MemoryFades", TDGTestFlags)

bool FTDGMemoryFadesTest::RunTest(const FString& Parameters)
{
	const auto After = [](float Seconds) { return TDGEvidenceRules::StrengthAt(8.f, Seconds, 10.f); };
	TestNearlyEqual(TEXT("T08: na hora em que ouviu, vale tudo"), After(0.f), 8.f, 0.01f);
	TestNearlyEqual(TEXT("T08: em 5 s, a queda é uma curva e não uma reta"), After(5.f), 5.657f, 0.01f);
	TestNearlyEqual(TEXT("T08: em 10 s, vale a metade"), After(10.f), 4.f, 0.01f);
	TestNearlyEqual(TEXT("T08: em 20 s, vale um quarto"), After(20.f), 2.f, 0.01f);
	TestNearlyEqual(TEXT("T08: em 40 s, chega ao limite de esquecer"), After(40.f), 0.5f, 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGHabitTest, "TerraDaGaroa.Enemy.HabitHasFloor", TDGTestFlags)

bool FTDGHabitTest::RunTest(const FString& Parameters)
{
	constexpr float Factor = 0.6f;
	constexpr float Floor = 0.3f;
	constexpr float Recovery = 180.f;

	float Novelty = 1.f;
	for (const float Expected : { 1.f, 0.6f, 0.36f, 0.3f, 0.3f, 0.3f })
	{
		TestNearlyEqual(TEXT("T34: o mesmo ruído interessa cada vez menos, até o piso"), Novelty, Expected, 0.001f);
		Novelty = TDGEvidenceRules::NoveltyAfterMiss(Novelty, Factor, Floor);
	}

	TestNearlyEqual(TEXT("T34: em um minuto e meio, volta pela metade"), TDGEvidenceRules::NoveltyAt(Floor, 90.f, Floor, Recovery), 0.65f, 0.001f);
	TestNearlyEqual(TEXT("T34: em três minutos, volta a ser novidade"), TDGEvidenceRules::NoveltyAt(Floor, 180.f, Floor, Recovery), 1.f, 0.001f);
	TestNearlyEqual(TEXT("T34: e nunca passa disso"), TDGEvidenceRules::NoveltyAt(0.6f, 600.f, Floor, Recovery), 1.f, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGMemoryTest, "TerraDaGaroa.Enemy.MemoryKeepsWhatMatters", TDGTestFlags)

bool FTDGMemoryTest::RunTest(const FString& Parameters)
{
	FTDGTestWorld World;
	ATDGRoomVolume* Room = World.GetTestWorld()->SpawnActor<ATDGRoomVolume>(FVector::ZeroVector, FRotator::ZeroRotator);
	ATDGRoomVolume* Other = World.GetTestWorld()->SpawnActor<ATDGRoomVolume>(FVector(2000, 0, 0), FRotator::ZeroRotator);
	const UTDGEnemyProfile& Profile = *GetDefault<UTDGEnemyProfile>();

	// Um ruído ouvido com esta margem, a tantos metros de onde ela está.
	const auto Hear = [](int32 Id, float Margin, double Meters, const ATDGRoomVolume* In, ETDGNoiseKind Kind = ETDGNoiseKind::Step)
	{
		FTDGHeardNoise Heard;
		Heard.Kind = Kind;
		Heard.OriginId = Id;
		Heard.Place = FVector(Meters * 100.0, 0, 0);
		Heard.Room = In;
		Heard.Sum.Reach = Margin;
		return Heard;
	};
	const auto Best = [](const FTDGEnemyMemory& Memory, double Now, double After = -1.0)
	{
		const TOptional<FTDGEvidence> Found = Memory.FindBest(FVector::ZeroVector, Now, After);
		return Found ? Found->Heard.OriginId : 0;
	};

	FTDGEnemyMemory Memory;
	Memory.Reset(Profile);
	TestEqual(TEXT("Sem lembranças, não há o que seguir"), Best(Memory, 0.0), 0);

	Memory.Remember(Hear(1, 6.f, 2.0, Room), 0.0);
	Memory.Remember(Hear(1, 7.f, 3.0, Room), 1.0);
	TestEqual(TEXT("Os passos de uma caminhada são uma lembrança só"), Memory.GetAll().Num(), 1);
	TestNearlyEqual(TEXT("com o último lugar"), Memory.GetAll()[0].Heard.Place.X, 300.0, 0.1);

	Memory.Remember(Hear(2, 7.f, 12.0, Other), 1.0);
	TestEqual(TEXT("Entre dois ruídos iguais, vale o mais perto"), Best(Memory, 1.0), 1);
	TestEqual(TEXT("Depois de 1 s, nada mais novo"), Best(Memory, 1.0, 1.0), 0);
	Memory.Remember(Hear(3, 2.f, 1.0, Room), 1.0);
	TestEqual(TEXT("Um ruído fraco não vale a caminhada, mesmo ao lado"), Best(Memory, 1.0), 1);

	FTDGEvidence Searched = Memory.GetAll()[0];
	Searched.Time = 1.0;
	Memory.Settle(Searched, 5.0);
	TestEqual(TEXT("Depois de procurar, esquece o que ouviu ali e lembra do outro cômodo"), Best(Memory, 5.0), 2);
	Memory.Remember(Hear(1, 7.f, 3.0, Room), 6.0);
	TestEqual(TEXT("Se os passos continuam, voltam a interessar"), Best(Memory, 6.0), 1);

	Memory.Reset(Profile);
	for (int32 Id = 1; Id <= Profile.MaxMemories + 1; ++Id)
	{
		Memory.Remember(Hear(Id, Id == 4 ? 1.f : 5.f, 5.0, Room), 0.0);
	}
	TestEqual(TEXT("A memória tem limite"), Memory.GetAll().Num(), Profile.MaxMemories);
	TestFalse(TEXT("e perde primeiro a lembrança mais fraca"), Memory.GetAll().ContainsByPredicate([](const FTDGEvidence& Evidence) { return Evidence.Heard.OriginId == 4; }));
	Memory.Remember(Hear(50, 5.f, 5.0, Room), 60.0);
	TestEqual(TEXT("T08: um minuto depois, só resta o ruído novo"), Memory.GetAll().Num(), 1);

	// Costume: uma TV que ela já foi ver.
	Memory.Reset(Profile);
	FTDGHeardNoise TV = Hear(1, 7.f, 3.0, Room, ETDGNoiseKind::TV);
	TV.bContinuous = true;
	Memory.Settle(*Memory.Remember(TV, 0.0), 0.0);
	TestFalse(TEXT("T09: a mesma TV ligada não a chama duas vezes"), Memory.Remember(TV, 1.0).IsSet());
	TV.OriginId = 2;
	TestNearlyEqual(TEXT("T34: desligada e ligada de novo, chama menos"), Memory.Remember(TV, 1.0)->Strength, 7.f * (0.6f + 0.7f / 180.f), 0.01f);
	TV.Room = Other;
	TV.OriginId = 3;
	TestNearlyEqual(TEXT("T34: em outro cômodo é novidade"), Memory.Remember(TV, 1.0)->Strength, 7.f, 0.01f);
	Memory.Settle(*Memory.Remember(Hear(9, 7.f, 3.0, Room), 1.0), 1.0);
	TestNearlyEqual(TEXT("T34: ela nunca se acostuma com passos"), Memory.GetNovelty(ETDGNoiseKind::Step, Room, 1.0), 1.f, 0.001f);
	Memory.Settle(*Memory.Remember(Hear(10, 7.f, 3.0, Room, ETDGNoiseKind::DoorSpring), 1.0), 1.0);
	TestNearlyEqual(TEXT("T34: mas se acostuma com uma porta que se fecha sozinha"), Memory.GetNovelty(ETDGNoiseKind::DoorSpring, Room, 1.0), 0.6f, 0.001f);
	Memory.Settle(*Memory.Remember(Hear(11, 7.f, 3.0, Room, ETDGNoiseKind::PhoneRing), 1.0), 1.0);
	TestNearlyEqual(TEXT("T34: e com um telefone que toca"), Memory.GetNovelty(ETDGNoiseKind::PhoneRing, Room, 1.0), 0.6f, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGFirstTouchTest, "TerraDaGaroa.Enemy.FirstTouchGivesTime", TDGTestFlags)

bool FTDGFirstTouchTest::RunTest(const FString& Parameters)
{
	using namespace TDGEnemyTest;
	TDGExpectMissingInputAssets(*this);

	FArena Arena(64.0);
	int32 Caught = 0;
	TArray<TPair<ETDGEnemyState, double>> States;
	Arena.Mind->OnCaught.AddLambda([&Caught](APawn&) { ++Caught; });
	Arena.Mind->OnStateChanged.AddLambda([&](ETDGEnemyState, ETDGEnemyState Next) { States.Emplace(Next, Arena.GetTime()); });

	Arena.Advance(0.5f);
	TestTrue(TEXT("T33: encostou e passou a caçar"), Arena.Mind->GetState() == ETDGEnemyState::Hunt);
	const double FirstTouch = States.IsEmpty() ? 0.0 : States.Last().Value;
	Arena.Advance(0.8f);
	TestTrue(TEXT("T33: mas dá tempo de fugir"), Arena.Mind->GetState() == ETDGEnemyState::Hunt);
	TestTrue(TEXT("T33: e não sai do lugar enquanto isso"), Arena.Creature->GetActorLocation().Size2D() < 5.0);
	Arena.Advance(1.f);
	TestEqual(TEXT("T33: quem ficou parado é pego"), Caught, 1);
	Arena.Advance(3.f);
	TestTrue(TEXT("Depois de pegar, ela só segura"), Caught == 1 && Arena.Mind->GetState() == ETDGEnemyState::Attack);
	const TPair<ETDGEnemyState, double>* Attack = States.FindByPredicate([](const TPair<ETDGEnemyState, double>& State) { return State.Key == ETDGEnemyState::Attack; });
	if (TestNotNull(TEXT("T33: depois da folga, ela ataca"), Attack))
	{
		const float Grace = static_cast<float>(Attack->Value - FirstTouch);
		TestTrue(FString::Printf(TEXT("T33: a folga dura 1,2 s (%.2f)"), Grace), Grace >= 1.19f && Grace < 1.4f);
	}

	// Outra partida: quem foge na folga escapa.
	FArena Second(64.0);
	Caught = 0;
	Second.Mind->OnCaught.AddLambda([&Caught](APawn&) { ++Caught; });
	Second.Advance(0.4f);
	TestTrue(TEXT("T33: encostou"), Second.Mind->GetState() == ETDGEnemyState::Hunt);
	Second.Player->SetActorLocation(FVector(600, 0, 90));
	Second.Advance(3.f);
	TestEqual(TEXT("T33: quem fugiu na folga não é pego"), Caught, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGAttackWarningTest, "TerraDaGaroa.Enemy.EveryAttackWarns", TDGTestFlags)

bool FTDGAttackWarningTest::RunTest(const FString& Parameters)
{
	using namespace TDGEnemyTest;
	TDGExpectMissingInputAssets(*this);

	FArena Arena(64.0);
	double LastWarning = -1.0;
	double Shortest = 100.0;
	int32 Warnings = 0;
	int32 Caught = 0;
	Arena.GetTestWorld()->GetSubsystem<UTDGSoundSubsystem>()->OnNoise.AddLambda([&](const FTDGNoise& Noise)
	{
		if (Noise.Kind == ETDGNoiseKind::EnemyWarning)
		{
			LastWarning = Arena.GetTime();
			++Warnings;
		}
	});
	Arena.Mind->OnCaught.AddLambda([&](APawn&)
	{
		++Caught;
		Shortest = FMath::Min(Shortest, Arena.GetTime() - LastWarning);
		LastWarning = Arena.GetTime();
	});

	// Metade das vezes o jogador fica; na outra, dá um passo para trás no aviso.
	int32 Escaped = 0;
	bool bEscaping = false;
	for (int32 Frame = 0; Frame < 60 * 200 && Warnings < 100; ++Frame)
	{
		const int32 Before = Warnings;
		const int32 CaughtBefore = Caught;
		Arena.Advance(FTDGTestWorld::FrameTime);
		if (Caught != CaughtBefore)
		{
			// Solta quem pegou e volta à ronda.
			Arena.Mind->UnPossess();
			Arena.Mind->Possess(Arena.Creature);
		}
		if (Warnings != Before)
		{
			bEscaping = Warnings % 2 == 0;
			Escaped += bEscaping ? 1 : 0;
			Arena.Player->SetActorLocation(FVector(bEscaping ? 200.0 : 64.0, 0, 90));
		}
		else if (Arena.Mind->GetState() != ETDGEnemyState::Attack)
		{
			Arena.Creature->SetActorLocation(FVector(0, 0, 90));
			Arena.Player->SetActorLocation(FVector(64, 0, 90));
		}
	}
	Arena.Advance(1.f);
	TestEqual(TEXT("T26: cem ataques"), Warnings, 100);
	TestTrue(FString::Printf(TEXT("T26: o aviso mais curto dura %.2f s, e nunca menos de 0,5"), Shortest), Shortest >= 0.5);
	TestEqual(TEXT("T26: só é pego quem ficou"), Caught, Warnings - Escaped);

	// Uma parede no meio protege. A folga entre os dois corpos é de 4 cm, com e sem ela.
	for (const bool bWall : { false, true })
	{
		FArena Close(68.0);
		if (bWall)
		{
			Close.SpawnBlock(FVector(32, 0, 90), FVector(1, 100, 90));
		}
		int32 Touches = 0;
		Close.Mind->OnTouched.AddLambda([&Touches](bool) { ++Touches; });
		Close.Advance(1.f);
		TestEqual(bWall ? TEXT("T26: através da parede, ela não encosta") : TEXT("T26: sem parede, encosta"), Touches, bWall ? 0 : 1);
	}
	return true;
}

#endif
