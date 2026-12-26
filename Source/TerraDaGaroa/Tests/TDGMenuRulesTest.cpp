// Terra da Garoa

#include "UI/TDGMenuRules.h"

#include "InputCoreTypes.h"
#include "Misc/AutomationTest.h"
#include "Tests/TDGTestWorld.h"
#include "UI/TDGPixelScaleRule.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGMenuKeysTest, "TerraDaGaroa.Interface.MenuKeys", TDGTestFlags)

bool FTDGMenuKeysTest::RunTest(const FString& Parameters)
{
	using namespace TDGMenuRules;
	TestTrue(TEXT("W e a seta fazem o mesmo"), Translate(EKeys::W) == ETDGMenuCommand::Up && Translate(EKeys::Up) == ETDGMenuCommand::Up);
	TestTrue(TEXT("Enter confirma"), Translate(EKeys::Enter) == ETDGMenuCommand::Confirm);
	TestTrue(TEXT("Esc volta um passo"), Translate(EKeys::Escape) == ETDGMenuCommand::Back);
	TestTrue(TEXT("Tab e I fecham tudo"), Translate(EKeys::Tab) == ETDGMenuCommand::Close && Translate(EKeys::I) == ETDGMenuCommand::Close);
	TestTrue(TEXT("Uma tecla sem uso não faz nada"), Translate(EKeys::F7) == ETDGMenuCommand::None);

	// Grade de 2 colunas com 7 itens: a última linha tem um só.
	TestEqual(TEXT("Direita"), MoveInGrid(0, 7, 2, ETDGMenuCommand::Right), 1);
	TestEqual(TEXT("Na borda direita, fica"), MoveInGrid(1, 7, 2, ETDGMenuCommand::Right), 1);
	TestEqual(TEXT("Na borda esquerda, também"), MoveInGrid(2, 7, 2, ETDGMenuCommand::Left), 2);
	TestEqual(TEXT("Baixo desce uma linha"), MoveInGrid(1, 7, 2, ETDGMenuCommand::Down), 3);
	TestEqual(TEXT("Não desce para onde não há item"), MoveInGrid(5, 7, 2, ETDGMenuCommand::Down), 5);
	TestEqual(TEXT("Uma lista dá a volta"), Cycle(2, 3, 1), 0);
	TestEqual(TEXT("Para trás também"), Cycle(0, 3, -1), 2);
	TestEqual(TEXT("Uma lista vazia não tem seleção"), Cycle(0, 0, 1), static_cast<int32>(INDEX_NONE));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGPixelScaleTest, "TerraDaGaroa.Interface.WholePixels", TDGTestFlags)

bool FTDGPixelScaleTest::RunTest(const FString& Parameters)
{
	const UTDGPixelScaleRule& Rule = *GetDefault<UTDGPixelScaleRule>();
	TestEqual(TEXT("720p"), Rule.GetDPIScaleBasedOnSize({ 1280, 720 }), 2.f);
	TestEqual(TEXT("1080p"), Rule.GetDPIScaleBasedOnSize({ 1920, 1080 }), 3.f);
	TestEqual(TEXT("1440p"), Rule.GetDPIScaleBasedOnSize({ 2560, 1440 }), 4.f);
	TestEqual(TEXT("Janela estranha: o maior número inteiro que cabe"), Rule.GetDPIScaleBasedOnSize({ 1366, 768 }), 2.f);
	TestEqual(TEXT("Janela minúscula: nunca menos que 1"), Rule.GetDPIScaleBasedOnSize({ 320, 200 }), 1.f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
