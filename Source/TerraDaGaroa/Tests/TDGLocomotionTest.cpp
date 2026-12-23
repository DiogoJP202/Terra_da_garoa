// Terra da Garoa

#include "Character/TDGLocomotionComponent.h"
#include "Character/TDGMovementRules.h"
#include "Misc/AutomationTest.h"
#include "Tests/TDGTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TDGLocomotionTest
{
	const FVector2D KeyW(0, 1);
	const FVector2D KeyD(1, 0);
	const FVector2D KeysWD(1, 1);
	const FVector2D NoKey(0, 0);
}
using namespace TDGLocomotionTest;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGWorldDirectionTest, "TerraDaGaroa.Locomotion.InputToWorldDirection", TDGTestFlags)

bool FTDGWorldDirectionTest::RunTest(const FString& Parameters)
{
	using TDGMovementRules::ToWorldDirection;

	TestEqual(TEXT("Câmera a 0°, W anda para +X"), ToWorldDirection(KeyW, 0.f), FVector(1, 0, 0), 0.001f);
	TestEqual(TEXT("Câmera a 0°, D anda para +Y"), ToWorldDirection(KeyD, 0.f), FVector(0, 1, 0), 0.001f);
	TestEqual(TEXT("Câmera a 90°, W anda para +Y"), ToWorldDirection(KeyW, 90.f), FVector(0, 1, 0), 0.001f);
	TestEqual(TEXT("Câmera a 180°, W anda para -X"), ToWorldDirection(KeyW, 180.f), FVector(-1, 0, 0), 0.001f);
	TestEqual(TEXT("A diagonal não é mais rápida"), ToWorldDirection(KeysWD, 0.f).Size(), 1.0, 0.001);
	TestEqual(TEXT("Sem tecla não há direção"), ToWorldDirection(NoKey, 37.f), FVector::ZeroVector);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGCutLatchTest, "TerraDaGaroa.Locomotion.CutLatch", TDGTestFlags)

bool FTDGCutLatchTest::RunTest(const FString& Parameters)
{
	constexpr float Old = 0.f;
	constexpr float New = 180.f;
	constexpr float Release = 60.f;

	{
		FTDGCutLatch Latch;
		Latch.Engage(Old, KeyW);
		TestEqual(TEXT("Segurando W, vale a câmera antiga"), Latch.Resolve(KeyW, New, Release), Old);
		TestEqual(TEXT("W para W+D muda 45° e mantém a trava"), Latch.Resolve(KeysWD, New, Release), Old);
		TestEqual(TEXT("W para D muda 90° e solta a trava"), Latch.Resolve(KeyD, New, Release), New);
		TestEqual(TEXT("Depois de solta, voltar ao W usa a câmera nova"), Latch.Resolve(KeyW, New, Release), New);
	}
	{
		FTDGCutLatch Latch;
		Latch.Engage(Old, KeyW);
		TestEqual(TEXT("Soltar as teclas solta a trava"), Latch.Resolve(NoKey, New, Release), New);
	}
	{
		FTDGCutLatch Latch;
		Latch.Engage(Old, NoKey);
		TestFalse(TEXT("Um corte com o jogador parado não trava"), Latch.IsEngaged());
	}
	{
		FTDGCutLatch Latch;
		Latch.Engage(Old, KeyW);
		Latch.Engage(New, KeyW);
		TestEqual(TEXT("Dois cortes seguidos preservam a primeira referência"), Latch.Resolve(KeyW, 90.f, Release), Old);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGCutKeepsDirectionTest, "TerraDaGaroa.Locomotion.CutKeepsWalkingDirection", TDGTestFlags)

bool FTDGCutKeepsDirectionTest::RunTest(const FString& Parameters)
{
	FTDGTestWorld World;
	const ATDGCharacter* Character = World.SpawnPlayer();
	UTDGLocomotionComponent* Locomotion = Character->GetLocomotion();

	Locomotion->SetMoveInput(KeyW, 0.f);
	World.Advance(0.5f);
	const float YawBefore = Character->GetVelocity().Rotation().Yaw;
	TestTrue(TEXT("O personagem está andando antes do corte"), Character->GetVelocity().Size2D() > 100.f);

	// Corte para uma câmera oposta, com W ainda pressionado.
	Locomotion->HandleCameraCut(0.f);
	float LargestDeviation = 0.f;
	for (int32 Frame = 0; Frame < 60; ++Frame)
	{
		Locomotion->SetMoveInput(KeyW, 180.f);
		World.Advance(FTDGTestWorld::FrameTime);
		LargestDeviation = FMath::Max(LargestDeviation, TDGAngleBetween(YawBefore, Character->GetVelocity().Rotation().Yaw));
	}
	TestTrue(FString::Printf(TEXT("A direção variou menos de 5° no corte (variou %.2f°)"), LargestDeviation), LargestDeviation < 5.f);

	// Soltar e apertar de novo adota o enquadramento novo.
	Locomotion->SetMoveInput(NoKey, 180.f);
	World.Advance(0.5f);
	Locomotion->SetMoveInput(KeyW, 180.f);
	World.Advance(0.5f);
	const float Deviation = TDGAngleBetween(YawBefore, Character->GetVelocity().Rotation().Yaw);
	TestTrue(FString::Printf(TEXT("Depois de soltar, W segue a câmera nova (virou %.2f°)"), Deviation), Deviation > 175.f);

	World.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGTankSchemeTest, "TerraDaGaroa.Locomotion.TankIgnoresCamera", TDGTestFlags)

bool FTDGTankSchemeTest::RunTest(const FString& Parameters)
{
	FTDGTestWorld World;
	const ATDGCharacter* Character = World.SpawnPlayer(FVector(0, 0, 90), 90.f);
	UTDGLocomotionComponent* Locomotion = Character->GetLocomotion();
	Locomotion->SetScheme(ETDGMovementScheme::Tank);

	Locomotion->SetMoveInput(KeyW, 0.f);
	World.Advance(0.5f);
	TestTrue(TEXT("W segue a frente do corpo, não a câmera"), TDGAngleBetween(90.f, Character->GetVelocity().Rotation().Yaw) < 1.f);
	const float ForwardSpeed = Character->GetVelocity().Size2D();

	Locomotion->SetMoveInput(-KeyW, 0.f);
	World.Advance(1.f);
	TestTrue(TEXT("S anda de costas sem virar o corpo"), TDGAngleBetween(90.f, Character->GetActorRotation().Yaw) < 1.f);
	TestTrue(TEXT("S é mais lento que W"), Character->GetVelocity().Size2D() < ForwardSpeed * 0.8f);

	Locomotion->SetMoveInput(KeyD, 0.f);
	World.Advance(0.5f);
	TestTrue(TEXT("D gira o corpo para a direita"), Character->GetActorRotation().Yaw > 120.f);

	World.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGRunSpeedTest, "TerraDaGaroa.Locomotion.RunIsFasterThanWalk", TDGTestFlags)

bool FTDGRunSpeedTest::RunTest(const FString& Parameters)
{
	FTDGTestWorld World;
	const ATDGCharacter* Character = World.SpawnPlayer();
	UTDGLocomotionComponent* Locomotion = Character->GetLocomotion();

	Locomotion->SetMoveInput(KeyW, 0.f);
	World.Advance(1.f);
	const float WalkSpeed = Character->GetVelocity().Size2D();

	Locomotion->SetRunning(true);
	World.Advance(1.f);
	TestTrue(TEXT("Correr é pelo menos 50% mais rápido"), Character->GetVelocity().Size2D() > WalkSpeed * 1.5f);

	World.ForwardErrorMessages(this);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
