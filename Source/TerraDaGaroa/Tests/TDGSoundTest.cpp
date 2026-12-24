// Terra da Garoa

#include "Misc/AutomationTest.h"
#include "Sound/TDGSoundRules.h"
#include "Tests/TDGTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGSoundMarginTest, "TerraDaGaroa.Sound.MarginRule", TDGTestFlags)

bool FTDGSoundMarginTest::RunTest(const FString& Parameters)
{
	struct FCase
	{
		const TCHAR* What;
		float Reach;
		float Hearing;
		float Path;
		float Barriers;
		float Background;
		float Expected;
	};

	// Contas prontas de Docs/AI/SOUND.md. Ela está parada escutando, com audição 1,5.
	const FCase Cases[] = {
		{ TEXT("T02: correr atrás de uma porta fechada, 12 x 1,5 - 5,4 - 6 - 0"), 12.f, 1.5f, 5.4f, 6.f, 0.f, 6.6f },
		{ TEXT("T03: correr com a porta aberta, 12 x 1,5 - 5,4 - 0 - 0"), 12.f, 1.5f, 5.4f, 0.f, 0.f, 12.6f },
		{ TEXT("T04: andar perto dela com a janela fechada, 5 x 1,5 - 2,5 - 0 - 0"), 5.f, 1.5f, 2.5f, 0.f, 0.f, 5.f },
		{ TEXT("T04: o mesmo, com a chuva entrando pela janela, 5 x 1,5 - 2,5 - 0 - 7"), 5.f, 1.5f, 2.5f, 0.f, 7.f, -2.f },
		{ TEXT("T05: bater uma porta, 18 x 1,5 - 7,6 - 6 - 0"), 18.f, 1.5f, 7.6f, 6.f, 0.f, 13.4f },
		{ TEXT("T05: bater a porta durante o trovão, 18 x 1,5 - 7,6 - 6 - 20"), 18.f, 1.5f, 7.6f, 6.f, 20.f, -6.6f },
	};
	for (const FCase& Case : Cases)
	{
		TestNearlyEqual(Case.What, TDGSoundRules::Margin(Case.Reach, Case.Hearing, Case.Path, Case.Barriers, Case.Background), Case.Expected, 0.01f);
	}
	return true;
}

#endif
