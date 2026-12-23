// Terra da Garoa

#include "TerraDaGaroa.h"

#include "GameMapsSettings.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "Modules/ModuleManager.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGModuleLoadedTest, "TerraDaGaroa.Smoke.ModuleLoaded",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FTDGModuleLoadedTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("O módulo principal está carregado"), FModuleManager::Get().IsModuleLoaded(TEXT("TerraDaGaroa")));
	return true;
}

// Renomear ou mover o mapa inicial fora do editor quebra o jogo empacotado sem
// gerar erro de compilação. Este teste detecta o problema antes do pacote.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGDefaultMapExistsTest, "TerraDaGaroa.Smoke.DefaultMapExists",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FTDGDefaultMapExistsTest::RunTest(const FString& Parameters)
{
	const FString MapPackage = FPackageName::ObjectPathToPackageName(UGameMapsSettings::GetGameDefaultMap());

	TestTrue(FString::Printf(TEXT("O mapa padrão pertence ao projeto: %s"), *MapPackage), MapPackage.StartsWith(TEXT("/Game/")));
	TestTrue(FString::Printf(TEXT("O mapa padrão existe: %s"), *MapPackage), FPackageName::DoesPackageExist(MapPackage));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
