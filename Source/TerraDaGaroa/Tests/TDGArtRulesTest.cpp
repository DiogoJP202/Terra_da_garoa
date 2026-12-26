// Terra da Garoa

#include "Tests/TDGTestWorld.h"

// As regras valem para os assets de origem, que só existem no editor.
#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Animation/AnimData/IAnimationDataModel.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "AnimationRuntime.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Camera/TDGCameraZone.h"
#include "Components/LocalLightComponent.h"
#include "Data/TDGCatalog.h"
#include "Data/TDGDefinition.h"
#include "Engine/Level.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Environment/TDGCheckpoint.h"
#include "Environment/TDGLockComponent.h"
#include "Environment/TDGOpening.h"
#include "Environment/TDGWorldItem.h"
#include "Inspection/TDGObjectDefinition.h"
#include "Interaction/TDGInteractionChannel.h"
#include "Materials/Material.h"
#include "Misc/AutomationTest.h"
#include "Inventory/TDGInventoryComponent.h"
#include "Inventory/TDGItemDefinition.h"
#include "NavigationData.h"
#include "Persistence/TDGPersistentComponent.h"
#include "Puzzles/TDGPuzzleComponent.h"
#include "Rendering/SkeletalMeshRenderData.h"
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
			{ TEXT("Blueprint"), TEXT("BP_") }, { TEXT("World"), TEXT("L_") }, { TEXT("InputAction"), TEXT("IA_") }, { TEXT("InputMappingContext"), TEXT("IMC_") },
			{ TEXT("Skeleton"), TEXT("SKEL_") }, { TEXT("BlendSpace1D"), TEXT("BS_") }, { TEXT("AnimBlueprint"), TEXT("ABP_") },
			{ TEXT("WidgetBlueprint"), TEXT("WBP_") }, { TEXT("Font"), TEXT("Font_") }, { TEXT("FontFace"), TEXT("FontFace_") },
			{ TEXT("TDGItemDefinition"), TEXT("DA_Item_") }, { TEXT("TDGItemRecipe"), TEXT("DA_Recipe_") }, { TEXT("TDGDocumentDefinition"), TEXT("DA_Doc_") }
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

	/** As fichas já conferidas, cada uma com o seu tipo. */
	struct FKnownDefinitions
	{
		TSet<FPrimaryAssetId> Files;
		TSet<FPrimaryAssetId> Ids;
	};

	/**
	 * O jogo procura uma ficha pelo Id, mas a Unreal a guarda pelo nome do arquivo. Se um dos dois se repete, ou se o
	 * arquivo traz um registro antigo, a ficha some do catálogo. O registro antigo só aparece ao gerar o pacote.
	 */
	TArray<FString> CheckDefinition(const UTDGDefinition& Definition, const FPrimaryAssetId& Registered, FKnownDefinitions& Known)
	{
		TArray<FString> Problems;
		const FName Type = Definition.GetClass()->GetFName();
		bool bRepeated = false;
		Known.Files.Add(FPrimaryAssetId(Type, Definition.GetFName()), &bRepeated);
		if (bRepeated)
		{
			Problems.Add(TEXT("tem o nome de arquivo de outra ficha do mesmo tipo, e a Unreal só guardaria uma, mesmo em pastas diferentes"));
		}
		Known.Ids.Add(FPrimaryAssetId(Type, Definition.Id), &bRepeated);
		if (Definition.Id.IsNone() || bRepeated)
		{
			Problems.Add(Definition.Id.IsNone() ? TEXT("não tem Id") : TEXT("tem o Id de outra ficha do mesmo tipo"));
		}
		if (Registered != Definition.GetPrimaryAssetId())
		{
			Problems.Add(TEXT("traz um registro antigo: abra no editor e salve de novo"));
		}
		return Problems;
	}

	/**
	 * Um personagem com a escala ou a frente errada aparece certo parado. O defeito só se vê
	 * quando ele recebe uma animação ou um objeto na mão, sem nenhuma mensagem.
	 */
	TArray<FString> CheckSkeleton(const FReferenceSkeleton& Skeleton)
	{
		TArray<FString> Problems;
		const TArray<FTransform>& Pose = Skeleton.GetRefBonePose();
		if (const FTransform* Wrong = Pose.FindByPredicate([](const FTransform& Bone) { return !Bone.GetScale3D().Equals(FVector::OneVector, 0.01); }))
		{
			Problems.Add(FString::Printf(TEXT("tem osso com escala %.2f: personagem se modela em centímetros"), Wrong->GetScale3D().X));
		}

		const int32 LeftThigh = Skeleton.FindBoneIndex(TEXT("thigh_l"));
		if (LeftThigh == INDEX_NONE)
		{
			Problems.Add(TEXT("não tem o osso thigh_l: use os nomes do manequim da Unreal"));
			return Problems;
		}
		const FVector Left = FAnimationRuntime::GetComponentSpaceTransformRefPose(Skeleton, LeftThigh).GetLocation();
		if (Left.X <= FMath::Abs(Left.Y))
		{
			Problems.Add(TEXT("não está de frente para +Y, como o manequim da Unreal"));
		}
		return Problems;
	}

	TArray<FString> CheckSkin(const TArray<FSkeletalMaterial>& Skin)
	{
		TArray<FString> Problems;
		for (const FSkeletalMaterial& Part : Skin)
		{
			const UMaterial* Base = Part.MaterialInterface ? Part.MaterialInterface->GetBaseMaterial() : nullptr;
			if (!Base || Base->GetPathName() != TEXT("/Game/TDG/Materials/M_PSX.M_PSX"))
			{
				Problems.Add(FString::Printf(TEXT("a parte %s não usa uma instância do M_PSX"), *Part.MaterialSlotName.ToString()));
			}
			else if (!Base->GetUsageByFlag(MATUSAGE_SkeletalMesh))
			{
				Problems.Add(TEXT("usa um M_PSX que não aceita personagens, e ficaria cinza no pacote"));
			}
		}
		return Problems;
	}

	/**
	 * A Unreal só desenha o lado de fora de cada face, e o Blender mostra os dois. Uma peça do
	 * avesso mostra as costas, vistas por dentro, no lugar da frente, e a luz bate ao contrário.
	 *
	 * Corners traz três cantos por triângulo. Triângulos que dividem um lugar são da mesma peça.
	 */
	TArray<FString> CheckFaces(const TArray<FVector>& Points, const TArray<uint32>& Corners)
	{
		TMap<FIntVector, int32> Places;
		TArray<int32> Pieces; // De cada lugar.
		TArray<int32> Where;  // O lugar de cada canto.
		for (const uint32 Corner : Corners)
		{
			const int32 Place = Places.FindOrAdd(FIntVector(Points[Corner] * 10.0), Places.Num());
			if (Place == Pieces.Num())
			{
				Pieces.Add(Place);
			}
			Where.Add(Place);
		}
		for (int32 Index = 0; Index < Corners.Num(); ++Index)
		{
			const int32 Joined = Pieces[Where[Index]];
			const int32 Piece = Pieces[Where[Index - Index % 3]];
			if (Joined != Piece)
			{
				for (int32& Candidate : Pieces)
				{
					Candidate = Candidate == Joined ? Piece : Candidate;
				}
			}
		}

		// Visto do meio da peça, cada triângulo virado para fora soma volume, e cada um do avesso tira.
		constexpr double FlatVolume = 1.0; // Em cm³. Uma peça achatada não tem lado de dentro.
		int32 InsideOut = 0;
		for (const int32 Piece : TSet<int32>(Pieces))
		{
			FVector Middle = FVector::ZeroVector;
			int32 Found = 0;
			for (int32 Index = 0; Index < Corners.Num(); ++Index)
			{
				if (Pieces[Where[Index]] == Piece)
				{
					Middle += Points[Corners[Index]];
					++Found;
				}
			}
			Middle /= Found;

			double Volume = 0.0;
			for (int32 Index = 0; Index + 2 < Corners.Num(); Index += 3)
			{
				if (Pieces[Where[Index]] == Piece)
				{
					const FVector& A = Points[Corners[Index]];
					const FVector& B = Points[Corners[Index + 1]];
					const FVector& C = Points[Corners[Index + 2]];
					Volume += FVector::DotProduct(A - Middle, FVector::CrossProduct(B - C, A - C)) / 6.0;
				}
			}
			InsideOut += Volume < -FlatVolume ? 1 : 0;
		}

		TArray<FString> Problems;
		if (InsideOut > 0)
		{
			Problems.Add(FString::Printf(TEXT("tem peças do avesso (%d): no Blender, Mesh > Normals > Recalculate Outside"), InsideOut));
		}
		return Problems;
	}

	TArray<FString> CheckFaces(const USkeletalMesh& Mesh)
	{
		const FSkeletalMeshLODRenderData& Drawn = Mesh.GetResourceForRendering()->LODRenderData[0];
		const FPositionVertexBuffer& Vertices = Drawn.StaticVertexBuffers.PositionVertexBuffer;
		TArray<FVector> Points;
		for (uint32 Index = 0; Index < Vertices.GetNumVertices(); ++Index)
		{
			Points.Add(FVector(Vertices.VertexPosition(Index)));
		}
		TArray<uint32> Corners;
		Drawn.MultiSizeIndexContainer.GetIndexBuffer(Corners);
		return CheckFaces(Points, Corners);
	}

	/** Onde um osso está em um ponto da animação, de 0 a 1, a partir do chão entre os pés. */
	using FFindBone = TFunctionRef<FVector(FName Bone, double At)>;

	/**
	 * O jogo é que move o corpo e que diz em que ponto do passo ele está (FTDGStepCycle). A
	 * animação precisa andar sem sair do lugar e contar o passo do mesmo jeito, ou o pé
	 * desliza e o ruído sai com ele no ar.
	 */
	TArray<FString> CheckGait(FFindBone FindBone)
	{
		TArray<FString> Problems;
		for (const FName Bone : { FName("pelvis"), FName("foot_l"), FName("foot_r") })
		{
			if (FVector::Dist(FindBone(Bone, 0.0), FindBone(Bone, 1.0)) > 1.0)
			{
				Problems.Add(TEXT("não termina onde começou: precisa andar sem sair do lugar"));
				break;
			}
		}

		// Um pé encosta à frente do outro, depois de descer.
		const auto Lands = [&FindBone](FName Foot, FName Other, double At)
		{
			const auto GetLead = [&](double Moment) { return (FindBone(Foot, Moment) - FindBone(Other, Moment)).Y; };
			double Longest = 10.0;
			for (int32 Sample = 0; Sample < 20; ++Sample)
			{
				Longest = FMath::Max(Longest, GetLead(Sample / 20.0));
			}
			const double Before = FMath::Frac(At + 0.9);
			return GetLead(At) > Longest * 0.85 && FindBone(Foot, Before).Z > FindBone(Foot, At).Z + 2.0;
		};
		if (!Lands(TEXT("foot_l"), TEXT("foot_r"), 0.0) || !Lands(TEXT("foot_r"), TEXT("foot_l"), 0.5))
		{
			Problems.Add(TEXT("precisa começar com o pé esquerdo encostando no chão e ter o direito na metade"));
		}
		return Problems;
	}

	FVector FindBoneIn(const UAnimSequence& Animation, FName Bone, double At)
	{
		const IAnimationDataModel& Tracks = *Animation.GetDataModel();
		const FReferenceSkeleton& Skeleton = Animation.GetSkeleton()->GetReferenceSkeleton();
		const FFrameTime Time = FFrameTime::FromDecimal(At * Tracks.GetNumberOfFrames());
		FTransform Place;
		for (int32 Index = Skeleton.FindBoneIndex(Bone); Index != INDEX_NONE; Index = Skeleton.GetParentIndex(Index))
		{
			const FName Name = Skeleton.GetBoneName(Index);
			Place *= Tracks.IsValidBoneTrackName(Name) ? Tracks.EvaluateBoneTrackTransform(Name, Time, EAnimInterpolationType::Linear) : Skeleton.GetRefBonePose()[Index];
		}
		return Place.GetLocation();
	}

	/** As animações de andar, reconhecidas pelo nome. Ver a tabela de nomes em ART_PIPELINE. */
	bool IsGait(const FString& Name)
	{
		return Name.EndsWith(TEXT("_Walk")) || Name.EndsWith(TEXT("_Run")) || Name.EndsWith(TEXT("_SoftStep"));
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

	TDGArtRules::FKnownDefinitions Known;
	const auto CheckDefinition = [&Known](const TCHAR* File, const TCHAR* Id, bool bOldRecord = false)
	{
		UTDGItemDefinition* Definition = NewObject<UTDGItemDefinition>(NewObject<UTDGItemDefinition>(), File); // Cada uma em um lugar, como em pastas.
		Definition->Id = Id;
		return TDGArtRules::CheckDefinition(*Definition, bOldRecord ? FPrimaryAssetId(TEXT("TDGItemDefinition"), Id) : Definition->GetPrimaryAssetId(), Known).Num();
	};
	TestEqual(TEXT("Ficha certa"), CheckDefinition(TEXT("DA_Item_A"), TEXT("A")), 0);
	TestEqual(TEXT("Ficha com o nome de arquivo de outra"), CheckDefinition(TEXT("DA_Item_A"), TEXT("B")), 1);
	TestEqual(TEXT("Ficha com o Id de outra"), CheckDefinition(TEXT("DA_Item_C"), TEXT("A")), 1);
	TestEqual(TEXT("Ficha sem Id"), CheckDefinition(TEXT("DA_Item_D"), TEXT("")), 1);
	TestEqual(TEXT("Ficha com um registro antigo"), CheckDefinition(TEXT("DA_Item_E"), TEXT("E"), true), 1);

	// Um esqueleto mínimo, como chega o de um personagem importado certo ou errado.
	const auto CheckSkeleton = [](double RootScale, const FVector& LeftThigh)
	{
		FReferenceSkeleton Skeleton;
		{
			FReferenceSkeletonModifier Bones(Skeleton, nullptr);
			Bones.Add(FMeshBoneInfo(TEXT("root"), TEXT("root"), INDEX_NONE), FTransform(FQuat::Identity, FVector::ZeroVector, FVector(RootScale)));
			Bones.Add(FMeshBoneInfo(TEXT("thigh_l"), TEXT("thigh_l"), 0), FTransform(LeftThigh / RootScale));
		}
		return TDGArtRules::CheckSkeleton(Skeleton).Num();
	};
	TestEqual(TEXT("Personagem certo"), CheckSkeleton(1.0, FVector(9, 0, 93)), 0);
	TestEqual(TEXT("Personagem modelado em metros"), CheckSkeleton(100.0, FVector(9, 0, 93)), 1);
	TestEqual(TEXT("Personagem de frente para +X, como um objeto"), CheckSkeleton(1.0, FVector(0, -9, 93)), 1);

	TestEqual(TEXT("Personagem com o material padrão da Unreal"), TDGArtRules::CheckSkin({ FSkeletalMaterial(UMaterial::GetDefaultMaterial(MD_Surface)) }).Num(), 1);
	TestEqual(TEXT("Personagem sem material"), TDGArtRules::CheckSkin({ FSkeletalMaterial() }).Num(), 1);

	// Duas pirâmides separadas. A ordem dos cantos diz qual é o lado de fora de cada face.
	const auto CheckFaces = [](bool bSecondInsideOut)
	{
		TArray<FVector> Points;
		TArray<uint32> Corners;
		for (const bool bInsideOut : { false, bSecondInsideOut })
		{
			const uint32 First = Points.Num();
			const FVector Base(First * 10.0, 0.0, 0.0);
			Points.Append({ Base, Base + FVector(10, 0, 0), Base + FVector(0, 10, 0), Base + FVector(0, 0, 10) });
			for (const FUintVector& Face : { FUintVector(0, 1, 2), FUintVector(0, 3, 1), FUintVector(0, 2, 3), FUintVector(1, 3, 2) })
			{
				Corners.Append({ First + Face.X, First + (bInsideOut ? Face.Z : Face.Y), First + (bInsideOut ? Face.Y : Face.Z) });
			}
		}
		return TDGArtRules::CheckFaces(Points, Corners).Num();
	};
	TestEqual(TEXT("Personagem com as faces para fora"), CheckFaces(false), 0);
	TestEqual(TEXT("Personagem com uma peça do avesso"), CheckFaces(true), 1);

	// Uma caminhada de brinquedo: cada pé vai e volta 35 cm e sobe 10 cm na volta.
	const auto CheckGait = [](double Shift, double Travel)
	{
		return TDGArtRules::CheckGait([Shift, Travel](FName Bone, double At)
		{
			const FVector Body(0.0, Travel * At, 0.0);
			if (Bone == TEXT("pelvis"))
			{
				return Body + FVector(0, 0, 90);
			}
			const double Angle = UE_DOUBLE_TWO_PI * (At + Shift + (Bone == TEXT("foot_r") ? 0.5 : 0.0));
			return Body + FVector(0.0, 35.0 * FMath::Cos(Angle), 8.0 + 10.0 * FMath::Max(0.0, -FMath::Sin(Angle)));
		}).Num();
	};
	TestEqual(TEXT("Caminhada certa"), CheckGait(0.0, 0.0), 0);
	TestEqual(TEXT("Caminhada que sai do lugar"), CheckGait(0.0, 150.0), 1);
	TestEqual(TEXT("Caminhada que começa com o pé direito"), CheckGait(0.5, 0.0), 1);
	TestEqual(TEXT("Caminhada que começa com o pé já apoiado"), CheckGait(0.12, 0.0), 1);
	TestEqual(TEXT("Caminhada que começa com o pé no ar"), CheckGait(-0.12, 0.0), 1);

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
	int32 Characters = 0;
	int32 Gaits = 0;
	int32 Definitions = 0;
	TDGArtRules::FKnownDefinitions Known;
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
		else if (Asset.IsInstanceOf<USkeletalMesh>())
		{
			++Characters;
			const USkeletalMesh& Mesh = *CastChecked<USkeletalMesh>(Asset.GetAsset());
			Problems.Append(TDGArtRules::CheckSkeleton(Mesh.GetRefSkeleton()));
			Problems.Append(TDGArtRules::CheckSkin(Mesh.GetMaterials()));
			Problems.Append(TDGArtRules::CheckFaces(Mesh));
		}
		else if (Asset.IsInstanceOf<UAnimSequence>() && TDGArtRules::IsGait(Asset.AssetName.ToString()))
		{
			++Gaits;
			const UAnimSequence& Animation = *CastChecked<UAnimSequence>(Asset.GetAsset());
			Problems.Append(TDGArtRules::CheckGait([&Animation](FName Bone, double At) { return TDGArtRules::FindBoneIn(Animation, Bone, At); }));
		}
		else if (Asset.IsInstanceOf<UTDGDefinition>())
		{
			++Definitions;
			const UTDGDefinition& Definition = *CastChecked<UTDGDefinition>(Asset.GetAsset());
			Problems.Append(TDGArtRules::CheckDefinition(Definition, Asset.GetPrimaryAssetId(), Known));
			// Um objeto do cenário, como o rádio, é citado pelo próprio mapa. As outras fichas o jogo procura.
			if (Definition.GetClass() != UTDGObjectDefinition::StaticClass() && TDGCatalog::Find(*Definition.GetClass(), Definition.Id) != &Definition)
			{
				Problems.Add(TEXT("não é encontrada pelo Id. O tipo dela está em DefaultGame.ini?"));
			}
		}
		for (const FString& Problem : Problems)
		{
			AddError(FString::Printf(TEXT("%s: %s."), *Asset.PackageName.ToString(), *Problem));
		}
	}
	AddInfo(FString::Printf(TEXT("%d assets conferidos, com %d texturas, %d malhas, %d personagens, %d animações de andar e %d fichas."), Assets.Num(), Textures, Meshes, Characters, Gaits, Definitions));
	TestTrue(TEXT("A busca encontrou cada tipo de asset"), Textures > 0 && Meshes > 0 && Characters > 0 && Gaits > 0 && Definitions > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGMapsTest, "TerraDaGaroa.Art.MapsFollowRules", TDGTestFlags)

bool FTDGMapsTest::RunTest(const FString& Parameters)
{
	FTDGTestWorld Scratch;
	const int32 Room = Scratch.SpawnPlayer()->GetInventory()->GetSlots().Num();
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
		int32 Checkpoints = 0;
		TArray<const UTDGPersistentComponent*> Remembered;
		TSet<FName> Puzzles;
		TMap<const UTDGItemDefinition*, TArray<const UTDGLockComponent*>> Locks;
		TMap<const UTDGItemDefinition*, int32> Essentials;
		FString LockedDoor;
		const ANavigationData* Routes = nullptr;
		for (const AActor* Actor : World->PersistentLevel->Actors)
		{
			if (!Actor)
			{
				continue;
			}
			Styles += Actor->IsA<ATDGVisualStyleActor>() ? 1 : 0;
			Checkpoints += Actor->IsA<ATDGCheckpoint>() ? 1 : 0;
			if (const UTDGPersistentComponent* Persistent = Actor->FindComponentByClass<UTDGPersistentComponent>())
			{
				Remembered.Add(Persistent);
			}
			if (const UTDGPuzzleComponent* Puzzle = Actor->FindComponentByClass<UTDGPuzzleComponent>())
			{
				bool bRepeated = false;
				Puzzles.Add(Puzzle->GetPuzzleId(), &bRepeated);
				const FString Where = FString::Printf(TEXT("%s: o puzzle de %s"), *Map, *Actor->GetActorNameOrLabel());
				TestFalse(Where + TEXT(" tem um ID só dele"), bRepeated || Puzzle->GetPuzzleId().IsNone());
				TestTrue(Where + TEXT(" tem resposta"), Puzzle->GetLength() > 0);
				TestNotNull(Where + TEXT(" volta com o save"), Actor->FindComponentByClass<UTDGPersistentComponent>());
			}
			if (const UTDGLockComponent* Lock = Actor->FindComponentByClass<UTDGLockComponent>(); Lock && Lock->GetKey())
			{
				Locks.FindOrAdd(Lock->GetKey()).Add(Lock);
			}
			if (const ATDGWorldItem* Placed = Cast<ATDGWorldItem>(Actor); Placed && Placed->GetItem() && Placed->GetItem()->bEssential)
			{
				Essentials.FindOrAdd(Placed->GetItem()) += Placed->GetQuantity();
			}
			if (const ATDGOpening* Opening = Cast<ATDGOpening>(Actor); Opening && !Opening->GetLock()->IsFree())
			{
				LockedDoor = Actor->GetActorNameOrLabel();
			}
			Routes = Actor->IsA<ANavigationData>() ? CastChecked<ANavigationData>(Actor) : Routes;
			const APostProcessVolume* Volume = Cast<APostProcessVolume>(Actor);
			GlobalVolumes += Volume && Volume->bUnbound ? 1 : 0;
			if (const ATDGCameraZone* Zone = Cast<ATDGCameraZone>(Actor))
			{
				++Zones;
				TestNotNull(FString::Printf(TEXT("%s: %s tem câmera"), *Map, *Zone->GetActorNameOrLabel()), Zone->GetCamera());
			}
			Actor->ForEachComponent<UPrimitiveComponent>(false, [this, &Map](UPrimitiveComponent* Part)
			{
				// Uma área salva antes de o canal existir não o conhece, e pararia o traçado como uma parede.
				if (Part->GetCollisionResponseToChannel(TDGInteractionChannel) == ECR_Block && Part->GetCollisionResponseToChannel(ECC_Visibility) != ECR_Block)
				{
					AddError(FString::Printf(TEXT("%s: %s esconderia os objetos da interação sem esconder da vista"), *Map, *Part->GetReadableName()));
				}
			});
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

		// Com rotas fixas, a criatura tentaria passar por dentro da porta trancada até desistir.
		if (Routes && !LockedDoor.IsEmpty())
		{
			TestTrue(FString::Printf(TEXT("%s: %s está trancada, então o RecastNavMesh usa Dynamic Modifiers Only"), *Map, *LockedDoor), Routes->SupportsRuntimeGeneration());
		}

		// Uma chave que some na primeira porta deixaria a segunda trancada para sempre.
		for (const TPair<const UTDGItemDefinition*, TArray<const UTDGLockComponent*>>& Pair : Locks)
		{
			const bool bVanishes = Pair.Value.ContainsByPredicate([](const UTDGLockComponent* Lock) { return Lock->ConsumesKey(); });
			TestFalse(FString::Printf(TEXT("%s: %s abre %d fechaduras e some na primeira"), *Map, *Pair.Key->GetName(), Pair.Value.Num()), bVanishes && Pair.Value.Num() > 1);
		}

		// O essencial não pode ser descartado. Se todos couberem juntos, um inventário cheio sempre tem algo que pode sair.
		int32 Taken = 0;
		for (const TPair<const UTDGItemDefinition*, int32>& Pair : Essentials)
		{
			Taken += FMath::DivideAndRoundUp(Pair.Value, Pair.Key->MaxStack);
		}
		TestTrue(FString::Printf(TEXT("%s: os itens essenciais cabem juntos no inventário (%d de %d espaços)"), *Map, Taken, Room), Taken <= Room);

		// Com dois IDs iguais, o save devolve o estado de um objeto ao outro. Sem ID, o objeto é esquecido.
		TSet<FGuid> Ids;
		for (const UTDGPersistentComponent* Persistent : Remembered)
		{
			const FGuid& Id = Persistent->GetId();
			bool bRepeated = false;
			Ids.Add(Id, &bRepeated);
			if (Id.IsValid() ? bRepeated : Checkpoints > 0)
			{
				AddError(FString::Printf(TEXT("%s: %s %s"), *Map, *Persistent->GetOwner()->GetActorNameOrLabel(), Id.IsValid() ? TEXT("tem o mesmo ID de outro objeto") : TEXT("não tem ID, e o save o esqueceria")));
			}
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
