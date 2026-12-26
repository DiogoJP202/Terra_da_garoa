// Terra da Garoa

#include "Data/TDGCatalog.h"
#include "Documents/TDGDocumentDefinition.h"
#include "Documents/TDGDocumentsComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Inspection/TDGInspectionStage.h"
#include "Inspection/TDGInspectionView.h"
#include "Inventory/TDGInventoryComponent.h"
#include "Inventory/TDGItemDefinition.h"
#include "Misc/AutomationTest.h"
#include "StaticMeshResources.h"
#include "Tests/TDGScreenSteps.h"
#include "UI/TDGInspectionScreen.h"
#include "UI/TDGInventoryScreen.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TDGInspectionTest
{
	const FVector Front(1.0, 0.0, 0.0);

	FVector FrontAfter(const FTDGInspectionView& View)
	{
		return View.GetRotation().RotateVector(Front);
	}

	/** A pista do verso da foto, pelo mesmo caminho de um jogador, e o que sobra depois de abrir muitas vezes. */
	struct FPhotoScene : FTDGScreenSteps
	{
		const UTDGItemDefinition& Photo() const { return *TDGCatalog::Find<UTDGItemDefinition>(TEXT("Photo")); }
		const UTDGItemDefinition& Key() const { return *TDGCatalog::Find<UTDGItemDefinition>(TEXT("KeyArchive")); }
		UTDGDocumentsComponent& Known() const { return *Body().GetDocuments(); }

		void Expect(const TCHAR* What, TFunction<bool(const UTDGInspectionScreen&)> Check)
		{
			Then([this, What, Check](FAutomationTestBase& Test)
			{
				const UTDGInspectionScreen* Inspection = Screen<UTDGInspectionScreen>();
				Test.TestTrue(What, Inspection && Check(*Inspection));
			});
		}

		virtual void Start(FAutomationTestBase&) override
		{
			Then([this](FAutomationTestBase&)
			{
				Body().GetInventory()->Add(Key());
				Body().GetInventory()->Add(Photo());
				Interface().OpenItems();
			}, 0.3f);
			Keys({ EKeys::D, EKeys::Enter, EKeys::Enter });
			Expect(TEXT("Examinar mostra a foto de perto, e de frente não há o que achar"), [this](const UTDGInspectionScreen& Seen) { return Seen.GetObject() == &Photo() && !Seen.FindSeen() && Seen.GetFinding().IsEmpty(); });
			Keys({ EKeys::Enter });
			Expect(TEXT("Confirmar sem ter visto não anota nada"), [this](const UTDGInspectionScreen&) { return Known().GetDocuments().IsEmpty(); });

			Hold(EKeys::D, 1.38f); // Meia-volta.
			Expect(TEXT("De costas, dá para notar algo, mas não para ler"), [](const UTDGInspectionScreen& Seen) { return Seen.FindSeen() && Seen.GetView().Look(*Seen.FindSeen()) == ETDGFaceView::TooFar && !Seen.GetFinding().IsEmpty(); });
			Keys({ EKeys::Enter });
			Expect(TEXT("De longe também não anota"), [this](const UTDGInspectionScreen&) { return Known().GetDocuments().IsEmpty(); });

			Keys({ EKeys::E, EKeys::E, EKeys::E });
			Expect(TEXT("De perto, dá para ler"), [](const UTDGInspectionScreen& Seen) { return Seen.FindSeen() && Seen.GetView().Look(*Seen.FindSeen()) == ETDGFaceView::Readable; });
			Then([this](FAutomationTestBase& Test) { Test.TestTrue(TEXT("Ler não anota sozinho"), Known().GetDocuments().IsEmpty()); }, 0.3f);
			Keys({ EKeys::Enter, EKeys::Enter });
			Expect(TEXT("Confirmar anota, uma vez só"), [this](const UTDGInspectionScreen&) { return Known().GetDocuments().Num() == 1 && Known().GetDocuments()[0].Document->Kind == ETDGDocumentKind::Note && Known().CountUnread() == 1; });

			Then([this](FAutomationTestBase& Test) { Shots = Interface().GetStage() ? Interface().GetStage()->CountShots() : 0; Test.TestTrue(TEXT("Houve fotos"), Shots > 3); }, 0.2f);
			Then([this](FAutomationTestBase& Test) { Test.TestEqual(TEXT("Parado, o estúdio não fotografa de novo"), Interface().GetStage()->CountShots(), Shots); }, 0.5f);

			Keys({ EKeys::R });
			Expect(TEXT("R volta ao começo"), [](const UTDGInspectionScreen& Seen) { return Seen.GetView().GetZoom() == 1.f && !Seen.FindSeen(); });
			Keys({ EKeys::Escape });
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestTrue(TEXT("Esc volta ao inventário, com a foto ainda escolhida"), Screen<UTDGInventoryScreen>() && Screen<UTDGInventoryScreen>()->GetSelectedSlot() == 1);
				Interface().Close();
				Test.TestFalse(TEXT("Fechado, o estúdio fica apagado"), Interface().GetStage()->IsInUse());

				for (int32 Time = 0; Time < 50; ++Time)
				{
					Interface().OpenItems();
					Interface().OpenInspection(Time % 2 ? Photo() : Key());
					Interface().Close();
				}
				int32 Stages = 0;
				for (TActorIterator<ATDGInspectionStage> It(Stage.World); It; ++It)
				{
					++Stages;
				}
				Test.TestEqual(TEXT("Depois de 50 vezes, continua havendo um estúdio só"), Stages, 1);
				Test.TestFalse(TEXT("E ele continua apagado"), Interface().GetStage()->IsInUse());
				Test.TestTrue(TEXT("O inventário não mudou"), Body().GetInventory()->Has(Photo()) && Body().GetInventory()->Has(Key()));

				Interface().OpenInspection(Key());
			});
			Expect(TEXT("Aberto do jogo, sem passar pelo inventário"), [this](const UTDGInspectionScreen& Seen) { return Seen.GetObject() == &Key(); });
			Keys({ EKeys::Escape });
			Then([this](FAutomationTestBase& Test) { Test.TestFalse(TEXT("Esc volta direto ao jogo"), Interface().IsOpen() || Stage.World->IsPaused()); });
		}

		int32 Shots = 0;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGInspectionViewTest, "TerraDaGaroa.Inspection.TurnAndZoom", TDGTestFlags)

bool FTDGInspectionViewTest::RunTest(const FString& Parameters)
{
	using namespace TDGInspectionTest;

	// Quem olha está em +X: a direita dele é -Y.
	FTDGInspectionView View;
	View.Turn(90.0, 0.0);
	TestTrue(TEXT("Para a direita, a frente vai para a direita"), FrontAfter(View).Equals(FVector(0.0, -1.0, 0.0), 0.001));
	View.Reset(FRotator::ZeroRotator);
	View.Turn(0.0, 90.0);
	TestTrue(TEXT("Para cima, a frente vai para cima"), FrontAfter(View).Equals(FVector(0.0, 0.0, 1.0), 0.001));

	FRandomStream Random(7);
	for (int32 Time = 0; Time < 50; ++Time)
	{
		View.Reset(FRotator(Random.FRandRange(-90.f, 90.f), Random.FRandRange(-180.f, 180.f), Random.FRandRange(-180.f, 180.f)));
		const FVector Facing = View.GetRotation().UnrotateVector(Front); // A face que está virada para quem olha.
		View.Turn(30.0, 0.0);
		TestTrue(TEXT("Em qualquer posição, a face que se vê vai para a direita"), View.GetRotation().RotateVector(Facing).Y < -0.49);
	}
	for (int32 Time = 0; Time < 5000; ++Time)
	{
		View.Turn(Random.FRandRange(-3.f, 3.f), Random.FRandRange(-3.f, 3.f));
	}
	TestTrue(TEXT("Milhares de giros não deformam o objeto"), View.GetRotation().IsNormalized());

	View.Reset(FRotator::ZeroRotator);
	View.ZoomBy(-3.f);
	TestEqual(TEXT("Não dá para afastar mais que o começo"), View.GetZoom(), 1.f);
	const float Wide = View.FindFov(1.5f);
	View.ZoomBy(100.f);
	TestEqual(TEXT("Há um limite de aproximação"), View.GetZoom(), FTDGInspectionView::MaxZoom);
	TestTrue(TEXT("Aproximar fecha a lente"), View.FindFov(1.5f) < Wide * 0.5f);

	FTDGInspectionPoint Back;
	Back.MaxAngle = 40.f;
	Back.MinZoom = 1.4f;
	View.Reset(FRotator::ZeroRotator);
	View.ZoomBy(5.f);
	TestTrue(TEXT("O verso não se vê de frente, por mais perto que seja"), View.Look(Back) == ETDGFaceView::Hidden);
	View.Turn(139.0, 0.0);
	TestTrue(TEXT("Quase virado ainda não é virado"), View.Look(Back) == ETDGFaceView::Hidden);
	View.Turn(2.0, 0.0);
	TestTrue(TEXT("Com folga de 40 graus, já dá para ler"), View.Look(Back) == ETDGFaceView::Readable);
	View.Reset(FRotator(180.0, 0.0, 0.0));
	TestTrue(TEXT("Virar por cima também mostra o verso, mas de longe não se lê"), View.Look(Back) == ETDGFaceView::TooFar);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGInspectionFitTest, "TerraDaGaroa.Inspection.NothingLeavesTheFrame", TDGTestFlags)

bool FTDGInspectionFitTest::RunTest(const FString& Parameters)
{
	FRandomStream Random(11);
	int32 Objects = 0;
	double Smallest = TNumericLimits<double>::Max();
	double Largest = 0.0;
	for (const UTDGItemDefinition* Item : TDGCatalog::GetAll<UTDGItemDefinition>())
	{
		if (!Item->Mesh)
		{
			continue;
		}
		++Objects;
		const FBoxSphereBounds Bounds = Item->Mesh->GetBounds();
		Smallest = FMath::Min(Smallest, Bounds.SphereRadius);
		Largest = FMath::Max(Largest, Bounds.SphereRadius);

		const FPositionVertexBuffer& Vertices = Item->Mesh->GetLODForExport(0).VertexBuffers.PositionVertexBuffer;
		for (const float Aspect : { 3.f, 1.5f, 0.6f })
		{
			const double Distance = FTDGInspectionView::FindDistance(Bounds.SphereRadius, Aspect);
			for (int32 Time = 0; Time < 40; ++Time)
			{
				FTDGInspectionView View;
				View.Reset(FRotator(Random.FRandRange(-90.f, 90.f), Random.FRandRange(-180.f, 180.f), Random.FRandRange(-180.f, 180.f)));
				const double HalfWidth = FMath::Tan(FMath::DegreesToRadians(View.FindFov(Aspect) * 0.5));
				for (uint32 Index = 0; Index < Vertices.GetNumVertices(); ++Index)
				{
					const FVector Place = View.GetRotation().RotateVector(FVector(Vertices.VertexPosition(Index)) - Bounds.Origin);
					const double Depth = Distance - Place.X;
					if (Depth <= 0.0 || FMath::Abs(Place.Y) > Depth * HalfWidth * 1.001 || FMath::Abs(Place.Z) > Depth * HalfWidth / Aspect * 1.001)
					{
						AddError(FString::Printf(TEXT("%s sai da imagem com proporção %.1f"), *Item->Id.ToString(), Aspect));
						return false;
					}
				}
			}
		}
	}
	TestTrue(TEXT("Há pelo menos três objetos para examinar"), Objects >= 3);
	TestTrue(TEXT("De tamanhos bem diferentes"), Largest > Smallest * 1.5);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGInspectionPhotoTest, "TerraDaGaroa.Inspection.ClueOnTheBack", TDGTestFlags)

bool FTDGInspectionPhotoTest::RunTest(const FString& Parameters)
{
	TDGPlayScene<TDGInspectionTest::FPhotoScene>(*this);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
