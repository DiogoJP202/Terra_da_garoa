// Terra da Garoa

#include "Camera/CameraActor.h"
#include "Camera/TDGCameraDirectorComponent.h"
#include "Camera/TDGCameraZone.h"
#include "Camera/TDGZoneSelector.h"
#include "Character/TDGLocomotionComponent.h"
#include "Misc/AutomationTest.h"
#include "Player/TDGPlayerController.h"
#include "Tests/TDGTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGZoneSelectorTest, "TerraDaGaroa.Camera.ZoneSelection", TDGTestFlags)

bool FTDGZoneSelectorTest::RunTest(const FString& Parameters)
{
	constexpr int32 Room = 1;
	constexpr int32 Corridor = 2;
	constexpr int32 Detail = 3;

	{
		FTDGZoneSelector Selector;
		TestEqual(TEXT("Sem zonas não há escolha"), Selector.GetCurrent(), static_cast<int32>(INDEX_NONE));

		Selector.Enter(Room, 0);
		Selector.Enter(Corridor, 0);
		TestEqual(TEXT("Entrar na vizinha não troca enquanto a atual vale"), Selector.GetCurrent(), Room);

		// Oscilar na passagem: a vizinha entra e sai, a atual não muda.
		for (int32 Repeat = 0; Repeat < 20; ++Repeat)
		{
			Selector.Exit(Corridor);
			Selector.Enter(Corridor, 0);
		}
		TestEqual(TEXT("Entrar e sair da vizinha repetidamente não troca"), Selector.GetCurrent(), Room);

		Selector.Exit(Room);
		TestEqual(TEXT("Ao sair da atual, assume a que restou"), Selector.GetCurrent(), Corridor);
		Selector.Enter(Room, 0);
		TestEqual(TEXT("Voltar para a passagem não devolve a câmera anterior"), Selector.GetCurrent(), Corridor);
	}
	{
		FTDGZoneSelector Selector;
		Selector.Enter(Room, 0);
		Selector.Enter(Detail, 5);
		TestEqual(TEXT("Prioridade maior assume na entrada"), Selector.GetCurrent(), Detail);
		Selector.Enter(Corridor, 1);
		TestEqual(TEXT("Prioridade menor não assume"), Selector.GetCurrent(), Detail);
		Selector.Exit(Detail);
		TestEqual(TEXT("Ao sair, vale a maior prioridade restante"), Selector.GetCurrent(), Corridor);
	}
	{
		FTDGZoneSelector Selector;
		Selector.Enter(Detail, 5);
		Selector.Enter(Room, 0);
		Selector.Enter(Corridor, 0);
		Selector.Exit(Detail);
		TestEqual(TEXT("No empate, vale a zona mais recente"), Selector.GetCurrent(), Corridor);
	}
	return true;
}

namespace TDGCameraZoneTest
{
	ATDGCameraZone* SpawnZone(FTDGTestWorld& World, double CenterX, float CameraYaw, double HalfSize = 200.0, int32 Priority = 0)
	{
		UWorld* TestWorld = World.GetTestWorld();
		ACameraActor* Camera = TestWorld->SpawnActor<ACameraActor>(FVector(CenterX, 0, 280), FRotator(-30, CameraYaw, 0));
		ATDGCameraZone* Zone = TestWorld->SpawnActorDeferred<ATDGCameraZone>(ATDGCameraZone::StaticClass(), FTransform(FVector(CenterX, 0, 150)));
		Zone->Setup(Camera, FVector(HalfSize, HalfSize, 150), Priority);
		Zone->FinishSpawning(FTransform(FVector(CenterX, 0, 150)));
		return Zone;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGWalkThroughCutTest, "TerraDaGaroa.Camera.WalkThroughOppositeCut", TDGTestFlags)

bool FTDGWalkThroughCutTest::RunTest(const FString& Parameters)
{
	TDGExpectMissingInputAssets(*this);
	FTDGTestWorld World;

	// Duas zonas vizinhas com câmeras opostas, o pior caso de desorientação.
	const ATDGCameraZone* First = TDGCameraZoneTest::SpawnZone(World, 0, 0.f);
	const ATDGCameraZone* Second = TDGCameraZoneTest::SpawnZone(World, 400, 180.f);

	const ATDGCharacter* Character = World.SpawnPlayer<ATDGPlayerController>();
	ATDGPlayerController* Player = CastChecked<ATDGPlayerController>(Character->GetController());
	World.Advance(0.1f);
	TestTrue(TEXT("Quem nasce dentro de uma zona já começa com a câmera dela"), Player->GetViewTarget() == First->GetCamera());

	int32 Cuts = 0;
	Player->GetCameraDirector()->OnCameraCut.AddLambda([&Cuts](float, float) { ++Cuts; });

	// O jogador segura W do começo ao fim. O input é o mesmo que o controller envia.
	double LargestSidestep = 0.0;
	double PreviousX = Character->GetActorLocation().X;
	bool bEverWentBack = false;
	for (int32 Frame = 0; Frame < 200; ++Frame)
	{
		Character->GetLocomotion()->SetMoveInput(FVector2D(0, 1), Player->GetCameraDirector()->GetViewYaw());
		World.Advance(FTDGTestWorld::FrameTime);
		bEverWentBack |= Character->GetActorLocation().X < PreviousX - 0.01;
		LargestSidestep = FMath::Max(LargestSidestep, FMath::Abs(Character->GetActorLocation().Y));
		PreviousX = Character->GetActorLocation().X;
	}

	TestTrue(TEXT("A câmera passou para a segunda zona"), Player->GetViewTarget() == Second->GetCamera());
	TestEqual(TEXT("Houve exatamente um corte"), Cuts, 1);
	TestFalse(TEXT("O personagem não voltou para trás em nenhum quadro"), bEverWentBack);
	TestTrue(TEXT("O personagem não desviou para o lado"), LargestSidestep < 1.0);

	World.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGBorderDoesNotFlickerTest, "TerraDaGaroa.Camera.BorderDoesNotFlicker", TDGTestFlags)

bool FTDGBorderDoesNotFlickerTest::RunTest(const FString& Parameters)
{
	TDGExpectMissingInputAssets(*this);
	FTDGTestWorld World;
	TDGCameraZoneTest::SpawnZone(World, 0, 0.f);
	TDGCameraZoneTest::SpawnZone(World, 400, 180.f);

	ATDGCharacter* Character = World.SpawnPlayer<ATDGPlayerController>();
	const ATDGPlayerController* Player = CastChecked<ATDGPlayerController>(Character->GetController());
	World.Advance(0.1f);

	int32 Cuts = 0;
	Player->GetCameraDirector()->OnCameraCut.AddLambda([&Cuts](float, float) { ++Cuts; });

	// Vai e volta 10 cm em cima de cada linha possível entre as duas zonas.
	for (double Line = 120.0; Line <= 300.0; Line += 5.0)
	{
		Cuts = 0;
		for (int32 Repeat = 0; Repeat < 6; ++Repeat)
		{
			Character->SetActorLocation(FVector(Line + (Repeat % 2 ? 5.0 : -5.0), 0, 90));
			World.Advance(FTDGTestWorld::FrameTime);
		}
		TestTrue(FString::Printf(TEXT("Oscilar em X=%.0f corta no máximo uma vez (cortou %d)"), Line, Cuts), Cuts <= 1);
	}

	World.ForwardErrorMessages(this);
	return true;
}

/**
 * Zona de detalhe dentro de uma maior, como a do interruptor. Aqui a regra "a zona
 * atual permanece" não ajuda, porque a de dentro tem prioridade e reassume a câmera
 * a cada entrada. O que evita a oscilação é a caixa de saída ser maior que a de entrada.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGNestedZoneDoesNotFlickerTest, "TerraDaGaroa.Camera.NestedZoneDoesNotFlicker", TDGTestFlags)

bool FTDGNestedZoneDoesNotFlickerTest::RunTest(const FString& Parameters)
{
	TDGExpectMissingInputAssets(*this);
	FTDGTestWorld World;
	TDGCameraZoneTest::SpawnZone(World, 0, 0.f);
	TDGCameraZoneTest::SpawnZone(World, 0, 90.f, 60.0, 1);

	ATDGCharacter* Character = World.SpawnPlayer<ATDGPlayerController>(FVector(180, 0, 90));
	const ATDGPlayerController* Player = CastChecked<ATDGPlayerController>(Character->GetController());
	World.Advance(0.1f);

	int32 Cuts = 0;
	int32 TotalCuts = 0;
	Player->GetCameraDirector()->OnCameraCut.AddLambda([&Cuts, &TotalCuts](float, float) { ++Cuts; ++TotalCuts; });

	for (double Line = 180.0; Line >= 0.0; Line -= 5.0)
	{
		Cuts = 0;
		for (int32 Repeat = 0; Repeat < 6; ++Repeat)
		{
			Character->SetActorLocation(FVector(Line + (Repeat % 2 ? 5.0 : -5.0), 0, 90));
			World.Advance(FTDGTestWorld::FrameTime);
		}
		TestTrue(FString::Printf(TEXT("Oscilar em X=%.0f corta no máximo uma vez (cortou %d)"), Line, Cuts), Cuts <= 1);
	}
	TestEqual(TEXT("A aproximação inteira corta uma única vez, para a zona de dentro"), TotalCuts, 1);

	World.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGCloseUpTest, "TerraDaGaroa.Camera.CloseUpHoldsTheView", TDGTestFlags)

bool FTDGCloseUpTest::RunTest(const FString& Parameters)
{
	TDGExpectMissingInputAssets(*this);
	FTDGTestWorld World;
	const ATDGCameraZone* First = TDGCameraZoneTest::SpawnZone(World, 0, 0.f);
	const ATDGCameraZone* Second = TDGCameraZoneTest::SpawnZone(World, 400, 180.f);
	ATDGCharacter* Character = World.SpawnPlayer<ATDGPlayerController>();
	const ATDGPlayerController* Player = CastChecked<ATDGPlayerController>(Character->GetController());
	UTDGCameraDirectorComponent* Director = Player->GetCameraDirector();
	World.Advance(0.1f);

	AActor* Phone = World.SpawnBlock(FVector(100, 100, 0), FVector(10));
	Director->EnterCloseUp(*Phone);
	TestTrue(TEXT("O close mostra o objeto"), Player->GetViewTarget() == Phone);
	TestEqual(TEXT("As teclas de andar continuam medidas pela câmera da zona"), static_cast<double>(Director->GetViewYaw()), First->GetCamera()->GetActorRotation().Yaw, 0.01);
	Director->LeaveCloseUp();
	TestTrue(TEXT("Ao sair, volta a câmera de antes"), Player->GetViewTarget() == First->GetCamera());

	Director->EnterCloseUp(*Phone);
	Character->SetActorLocation(FVector(400, 0, 90));
	World.Advance(0.1f);
	TestTrue(TEXT("Mudar de zona não interrompe o close"), Player->GetViewTarget() == Phone);
	Director->LeaveCloseUp();
	TestTrue(TEXT("Ao sair, vale a zona em que o corpo está"), Player->GetViewTarget() == Second->GetCamera());

	World.ForwardErrorMessages(this);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
