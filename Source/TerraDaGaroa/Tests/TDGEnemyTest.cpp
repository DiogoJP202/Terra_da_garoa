// Terra da Garoa

#include "Enemy/TDGEvidence.h"
#include "Misc/AutomationTest.h"
#include "Tests/TDGTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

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

#endif
