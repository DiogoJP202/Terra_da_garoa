// Terra da Garoa

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Camera/TDGCameraDirectorComponent.h"
#include "Camera/TDGCameraZone.h"
#include "Camera/TDGFollowCamera.h"
#include "Misc/AutomationTest.h"
#include "Player/TDGPlayerController.h"
#include "Tests/TDGTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGCameraModeSwitchTest, "TerraDaGaroa.Camera.SwitchModeWithoutRestart", TDGTestFlags)

bool FTDGCameraModeSwitchTest::RunTest(const FString& Parameters)
{
	TDGExpectMissingInputAssets(*this);
	FTDGTestWorld World;
	UWorld* TestWorld = World.GetTestWorld();

	ACameraActor* FixedCamera = TestWorld->SpawnActor<ACameraActor>(FVector(-300, 0, 280), FRotator(-30, 0, 0));
	const FTransform ZoneTransform(FVector(0, 0, 150));
	ATDGCameraZone* Zone = TestWorld->SpawnActorDeferred<ATDGCameraZone>(ATDGCameraZone::StaticClass(), ZoneTransform);
	Zone->Setup(FixedCamera, FVector(400, 400, 150), 0);
	Zone->FinishSpawning(ZoneTransform);

	const ATDGCharacter* Character = World.SpawnPlayer<ATDGPlayerController>(FVector(0, 0, 90), 90.f);
	ATDGPlayerController* Player = CastChecked<ATDGPlayerController>(Character->GetController());
	UTDGCameraDirectorComponent* Director = Player->GetCameraDirector();
	World.Advance(0.2f);

	Director->SetMode(ETDGCameraMode::ThirdPerson);
	World.Advance(0.5f);
	TestTrue(TEXT("A visão passa para a câmera que segue"), Player->GetViewTarget()->IsA<ATDGFollowCamera>());
	TestTrue(TEXT("A câmera começa atrás do personagem"), TDGAngleBetween(Director->GetViewYaw(), 90.f) < 1.f);

	// Direto no componente: sem jogador local, GetPlayerViewPoint devolve a posição do ator.
	const UCameraComponent* ViewCamera = Player->GetViewTarget()->FindComponentByClass<UCameraComponent>();
	const FVector ToCamera = ViewCamera->GetComponentLocation() - Character->GetActorLocation();
	TestTrue(FString::Printf(TEXT("A câmera fica a uma distância normal, sem colidir com o corpo (%.0f cm)"), ToCamera.Size2D()), ToCamera.Size2D() > 150.0);
	TestTrue(TEXT("A câmera está nas costas do personagem"), FVector::DotProduct(ToCamera, Character->GetActorForwardVector()) < 0.0);

	Director->SetMode(ETDGCameraMode::FixedZones);
	World.Advance(0.1f);
	TestTrue(TEXT("Voltar às zonas recupera a câmera do lugar"), Player->GetViewTarget() == FixedCamera);
	TestTrue(TEXT("A referência volta a ser a câmera fixa"), TDGAngleBetween(Director->GetViewYaw(), 0.f) < 0.1f);

	World.ForwardErrorMessages(this);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
