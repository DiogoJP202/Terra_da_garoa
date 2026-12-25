// Terra da Garoa

#include "Tests/TDGTestWorld.h"

// As regras valem para os assets de origem, que só existem no editor.
#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "AssetRegistry/IAssetRegistry.h"
#include "Camera/TDGCameraZone.h"
#include "Components/LocalLightComponent.h"
#include "Engine/Level.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Misc/AutomationTest.h"
#include "Visual/TDGVisualStyleActor.h"

/** Regras de Docs/ART_PIPELINE.md. Cada função devolve o que está errado, ou nada. */
namespace TDGArtRules
{
	constexpr int32 MaxTextureSize = 256;
	const FString Root = TEXT("/Game/TDG");
	const FString Prototypes = TEXT("/Game/TDG/Prototypes/");

	/** Prefixo de cada tipo. Um tipo fora da lista não tem regra de nome. */
	const TCHAR* FindPrefix(FName ClassName)
	{
		static const TMap<FName, const TCHAR*> Prefixes = {
			{ TEXT("StaticMesh"), TEXT("SM_") }, { TEXT("SkeletalMesh"), TEXT("SK_") }, { TEXT("Texture2D"), TEXT("T_") },
			{ TEXT("Material"), TEXT("M_") }, { TEXT("MaterialInstanceConstant"), TEXT("MI_") }, { TEXT("MaterialFunction"), TEXT("MF_") },
			{ TEXT("MaterialParameterCollection"), TEXT("MPC_") }, { TEXT("AnimSequence"), TEXT("A_") }, { TEXT("SoundWave"), TEXT("S_") },
			{ TEXT("Blueprint"), TEXT("BP_") }, { TEXT("World"), TEXT("L_") }, { TEXT("InputAction"), TEXT("IA_") }, { TEXT("InputMappingContext"), TEXT("IMC_") }
		};
		const TCHAR* const* Found = Prefixes.Find(ClassName);
		return Found ? *Found : nullptr;
	}

	TArray<FString> CheckName(const FString& Name, FName ClassName)
	{
		TArray<FString> Problems;
		const TCHAR* Prefix = FindPrefix(ClassName);
		if (Prefix && !Name.StartsWith(Prefix, ESearchCase::CaseSensitive))
		{
			Problems.Add(FString::Printf(TEXT("o nome deveria começar com %s"), Prefix));
		}
		for (const TCHAR Letter : Name)
		{
			if (Letter > 127 || !(FChar::IsAlnum(Letter) || Letter == TEXT('_')))
			{
				Problems.Add(TEXT("o nome só pode ter letras sem acento, números e _"));
				break;
			}
		}
		return Problems;
	}

	TArray<FString> CheckTexture(const UTexture2D& Texture)
	{
		TArray<FString> Problems;
		const int32 Width = Texture.Source.GetSizeX();
		const int32 Height = Texture.Source.GetSizeY();
		if (FMath::Max(Width, Height) > MaxTextureSize)
		{
			Problems.Add(FString::Printf(TEXT("tem %dx%d, e o máximo é %d"), Width, Height, MaxTextureSize));
		}
		if (!FMath::IsPowerOfTwo(Width) || !FMath::IsPowerOfTwo(Height))
		{
			Problems.Add(FString::Printf(TEXT("tem %dx%d, que não é potência de dois"), Width, Height));
		}
		if (Texture.Filter != TF_Nearest)
		{
			Problems.Add(TEXT("precisa do filtro Nearest, ou fica borrada"));
		}
		if (Texture.MipGenSettings != TMGS_NoMipmaps)
		{
			Problems.Add(TEXT("precisa de NoMipmaps, ou muda de resolução com a distância"));
		}
		return Problems;
	}

	TArray<FString> CheckMesh(const UStaticMesh& Mesh)
	{
		// O importador da Unreal liga o Nanite sozinho.
		return Mesh.GetNaniteSettings().bEnabled ? TArray<FString>{ TEXT("está com Nanite ligado") } : TArray<FString>();
	}

	/** Prototypes/ será descartada. O que depender dela deixaria de abrir. */
	TArray<FString> CheckDependencies(const FString& Package, const TArray<FName>& Dependencies)
	{
		TArray<FString> Problems;
		for (const FName Dependency : Dependencies)
		{
			if (!Package.StartsWith(Prototypes) && Dependency.ToString().StartsWith(Prototypes))
			{
				Problems.Add(FString::Printf(TEXT("é definitivo e depende de %s"), *Dependency.ToString()));
			}
		}
		return Problems;
	}

	TArray<FAssetData> FindAssets()
	{
		TArray<FAssetData> Assets;
		IAssetRegistry& Registry = IAssetRegistry::GetChecked();
		Registry.ScanPathsSynchronous({ Root });
		Registry.GetAssetsByPath(FName(*Root), Assets, true);
		return Assets;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGArtRulesCatchTest, "TerraDaGaroa.Art.RulesCatchMistakes", TDGTestFlags)

bool FTDGArtRulesCatchTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Nome certo"), TDGArtRules::CheckName(TEXT("SM_Phone_01"), TEXT("StaticMesh")).Num(), 0);
	TestEqual(TEXT("Prefixo errado"), TDGArtRules::CheckName(TEXT("Phone_01"), TEXT("StaticMesh")).Num(), 1);
	TestEqual(TEXT("Acento"), TDGArtRules::CheckName(TEXT("SM_Orelhão_01"), TEXT("StaticMesh")).Num(), 1);
	TestEqual(TEXT("Espaço"), TDGArtRules::CheckName(TEXT("T_Phone 01"), TEXT("Texture2D")).Num(), 1);

	UTexture2D* Texture = NewObject<UTexture2D>();
	Texture->Source.Init(256, 64, 1, 1, TSF_BGRA8);
	Texture->Filter = TF_Nearest;
	Texture->MipGenSettings = TMGS_NoMipmaps;
	TestEqual(TEXT("Textura certa"), TDGArtRules::CheckTexture(*Texture).Num(), 0);
	Texture->Filter = TF_Default;
	TestEqual(TEXT("Textura filtrada"), TDGArtRules::CheckTexture(*Texture).Num(), 1);
	Texture->MipGenSettings = TMGS_FromTextureGroup;
	Texture->Source.Init(300, 512, 1, 1, TSF_BGRA8);
	TestEqual(TEXT("Textura com tudo errado"), TDGArtRules::CheckTexture(*Texture).Num(), 4);

	UStaticMesh* Mesh = NewObject<UStaticMesh>();
	Mesh->GetNaniteSettings().bEnabled = false;
	TestEqual(TEXT("Malha certa"), TDGArtRules::CheckMesh(*Mesh).Num(), 0);
	Mesh->GetNaniteSettings().bEnabled = true;
	TestEqual(TEXT("Malha com Nanite"), TDGArtRules::CheckMesh(*Mesh).Num(), 1);

	const TArray<FName> Provisional = { TEXT("/Game/TDG/Prototypes/Street/T_Phone_D"), TEXT("/Game/TDG/Materials/M_PSX") };
	TestEqual(TEXT("Definitivo que usa provisório"), TDGArtRules::CheckDependencies(TEXT("/Game/TDG/Props/SM_Phone_01"), Provisional).Num(), 1);
	TestEqual(TEXT("Provisório pode usar provisório"), TDGArtRules::CheckDependencies(TEXT("/Game/TDG/Prototypes/Street/SM_Phone_01"), Provisional).Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGArtAssetsTest, "TerraDaGaroa.Art.AssetsFollowRules", TDGTestFlags)

bool FTDGArtAssetsTest::RunTest(const FString& Parameters)
{
	int32 Textures = 0;
	int32 Meshes = 0;
	const TArray<FAssetData> Assets = TDGArtRules::FindAssets();
	for (const FAssetData& Asset : Assets)
	{
		TArray<FString> Problems = TDGArtRules::CheckName(Asset.AssetName.ToString(), Asset.AssetClassPath.GetAssetName());

		TArray<FName> Dependencies;
		IAssetRegistry::GetChecked().GetDependencies(Asset.PackageName, Dependencies);
		Problems.Append(TDGArtRules::CheckDependencies(Asset.PackageName.ToString(), Dependencies));

		if (Asset.IsInstanceOf<UTexture2D>())
		{
			++Textures;
			Problems.Append(TDGArtRules::CheckTexture(*CastChecked<UTexture2D>(Asset.GetAsset())));
		}
		else if (Asset.IsInstanceOf<UStaticMesh>())
		{
			++Meshes;
			Problems.Append(TDGArtRules::CheckMesh(*CastChecked<UStaticMesh>(Asset.GetAsset())));
		}
		for (const FString& Problem : Problems)
		{
			AddError(FString::Printf(TEXT("%s: %s."), *Asset.PackageName.ToString(), *Problem));
		}
	}
	AddInfo(FString::Printf(TEXT("%d assets conferidos, com %d texturas e %d malhas."), Assets.Num(), Textures, Meshes));
	TestTrue(TEXT("A busca encontrou texturas e malhas"), Textures > 0 && Meshes > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGMapsTest, "TerraDaGaroa.Art.MapsFollowRules", TDGTestFlags)

bool FTDGMapsTest::RunTest(const FString& Parameters)
{
	int32 PlayableMaps = 0;
	for (const FAssetData& Asset : TDGArtRules::FindAssets())
	{
		const UWorld* World = Asset.IsInstanceOf<UWorld>() ? CastChecked<UWorld>(Asset.GetAsset()) : nullptr;
		if (!World)
		{
			continue;
		}

		const FString Map = World->GetName();
		int32 Styles = 0;
		int32 Zones = 0;
		int32 GlobalVolumes = 0;
		TArray<const ULocalLightComponent*> ShadowLights;
		for (const AActor* Actor : World->PersistentLevel->Actors)
		{
			if (!Actor)
			{
				continue;
			}
			Styles += Actor->IsA<ATDGVisualStyleActor>() ? 1 : 0;
			const APostProcessVolume* Volume = Cast<APostProcessVolume>(Actor);
			GlobalVolumes += Volume && Volume->bUnbound ? 1 : 0;
			if (const ATDGCameraZone* Zone = Cast<ATDGCameraZone>(Actor))
			{
				++Zones;
				TestNotNull(FString::Printf(TEXT("%s: %s tem câmera"), *Map, *Zone->GetActorNameOrLabel()), Zone->GetCamera());
			}
			Actor->ForEachComponent<ULocalLightComponent>(false, [&ShadowLights](ULocalLightComponent* Light)
			{
				if (Light->CastShadows && Light->Mobility == EComponentMobility::Movable)
				{
					Light->ConditionalUpdateComponentToWorld();
					ShadowLights.Add(Light);
				}
			});
		}

		if (Zones > 0)
		{
			++PlayableMaps;
			TestEqual(FString::Printf(TEXT("%s: há um único estilo visual"), *Map), Styles, 1);
			TestEqual(FString::Printf(TEXT("%s: há um único volume de pós-processo global"), *Map), GlobalVolumes, 1);
		}

		// O Forward tem quatro canais de sombra dinâmica (D-006). Com até três vizinhas,
		// cada luz sempre encontra um canal livre. Acima disso a engine desliga a sombra de alguma.
		constexpr int32 MaxNeighbors = 3;
		for (const ULocalLightComponent* Light : ShadowLights)
		{
			int32 Neighbors = 0;
			for (const ULocalLightComponent* Other : ShadowLights)
			{
				const double Reach = Light->AttenuationRadius + Other->AttenuationRadius;
				Neighbors += Other != Light && FVector::Dist(Light->GetComponentLocation(), Other->GetComponentLocation()) < Reach ? 1 : 0;
			}
			TestTrue(FString::Printf(TEXT("%s: %s alcança no máximo %d outras luzes com sombra (alcança %d)"), *Map, *Light->GetOwner()->GetActorNameOrLabel(), MaxNeighbors, Neighbors), Neighbors <= MaxNeighbors);
		}
	}
	TestTrue(TEXT("Os três mapas jogáveis foram conferidos"), PlayableMaps >= 3);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
