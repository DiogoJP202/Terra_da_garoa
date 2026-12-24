// Terra da Garoa

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/PostProcessComponent.h"
#include "MaterialCachedData.h"
#include "Materials/Material.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Tests/TDGTestWorld.h"
#include "Visual/TDGPixelSize.h"
#include "Visual/TDGVisualStyle.h"
#include "Visual/TDGVisualStyleActor.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGPixelSizeTest, "TerraDaGaroa.Visual.PixelsKeepOneSize", TDGTestFlags)

bool FTDGPixelSizeTest::RunTest(const FString& Parameters)
{
	struct FCase { int32 Screen; int32 Lines; int32 Expected; };
	for (const FCase& Case : { FCase{ 720, 360, 2 }, { 768, 360, 2 }, { 900, 360, 3 }, { 1080, 360, 3 }, { 1440, 360, 4 }, { 2160, 360, 6 },
		{ 720, 270, 3 }, { 1080, 270, 4 }, { 1440, 270, 5 }, { 2160, 270, 8 } })
	{
		TestEqual(FString::Printf(TEXT("Tela de %d linhas para %d"), Case.Screen, Case.Lines), TDGPixelSize::Choose(Case.Screen, Case.Lines), Case.Expected);
	}
	TestEqual(TEXT("Uma janela menor que a imagem não a reduz"), TDGPixelSize::Choose(200, 360), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGVisualStyleTest, "TerraDaGaroa.Visual.StyleReachesMaterials", TDGTestFlags)

bool FTDGVisualStyleTest::RunTest(const FString& Parameters)
{
	UClass* ActorClass = LoadClass<ATDGVisualStyleActor>(nullptr, TEXT("/Game/TDG/Data/BP_VisualStyle.BP_VisualStyle_C"));
	UMaterialParameterCollection* Collection = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/TDG/Materials/MPC_VisualStyle.MPC_VisualStyle"));
	if (!TestNotNull(TEXT("BP_VisualStyle existe"), ActorClass) || !TestNotNull(TEXT("MPC_VisualStyle existe"), Collection))
	{
		return false;
	}

	// Um material fora da coleção ignoraria o estilo em silêncio.
	for (const TCHAR* Path : { TEXT("/Game/TDG/Materials/M_PostPSX.M_PostPSX"), TEXT("/Game/TDG/Materials/M_PSX.M_PSX"), TEXT("/Game/TDG/Prototypes/Camera/M_Greybox.M_Greybox") })
	{
		const UMaterial* Material = LoadObject<UMaterial>(nullptr, Path);
		TestTrue(FString::Printf(TEXT("%s lê os parâmetros do estilo"), Path), Material && Material->GetCachedExpressionData().ParameterCollectionInfos.ContainsByPredicate(
			[Collection](const FMaterialParameterCollectionInfo& Info) { return Info.ParameterCollection == Collection; }));
	}

	FTDGTestWorld World;
	ATDGVisualStyleActor* Actor = World.GetTestWorld()->SpawnActor<ATDGVisualStyleActor>(ActorClass);
	const UPostProcessComponent* PostProcess = Actor->FindComponentByClass<UPostProcessComponent>();
	TestTrue(TEXT("O pós-processo vale para o mapa inteiro"), PostProcess->bUnbound);
	TestEqual(TEXT("E tem o material das cores"), PostProcess->Settings.WeightedBlendables.Array.Num(), 1);

	for (const TCHAR* Name : { TEXT("DA_Style_PS1"), TEXT("DA_Style_Soft"), TEXT("DA_Style_Clean") })
	{
		const UTDGVisualStyle* Style = LoadObject<UTDGVisualStyle>(nullptr, *FString::Printf(TEXT("/Game/TDG/Data/%s.%s"), Name, Name));
		if (!TestNotNull(Name, Style))
		{
			continue;
		}
		Actor->SetStyle(Style);

		const auto TestValue = [&](const TCHAR* Parameter, float Expected)
		{
			float Value = -1.f;
			World.GetTestWorld()->GetParameterCollectionInstance(Collection)->GetScalarParameterValue(Parameter, Value);
			TestEqual(FString::Printf(TEXT("%s: %s"), Name, Parameter), Value, Expected);
		};
		TestValue(TEXT("ColorLevels"), Style->ColorLevels);
		TestValue(TEXT("Dither"), Style->Dither);
		TestValue(TEXT("VertexGridLines"), Style->VertexGridLines);
		TestValue(TEXT("TextureWarp"), Style->TextureWarp);
		TestEqual(FString::Printf(TEXT("%s: sem redução de cores não há pós-processo a pagar"), Name), static_cast<bool>(PostProcess->bEnabled), Style->ColorLevels > 0);
		TestFalse(FString::Printf(TEXT("%s: tem nome para mostrar"), Name), Style->DisplayName.IsEmpty());
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
