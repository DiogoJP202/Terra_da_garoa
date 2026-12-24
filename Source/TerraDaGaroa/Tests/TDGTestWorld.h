// Terra da Garoa

#pragma once

#include "Tests/AutomationCommon.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "Camera/TDGFrame.h"
#include "Character/TDGCharacter.h"
#include "Combat/TDGCombatComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Player/TDGPlayerController.h"
#include "UnrealClient.h"

inline constexpr EAutomationTestFlags TDGTestFlags =
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter;

/**
 * Mundo temporário com chão, para testar comportamento sem abrir um mapa. Os
 * quadros avançam manualmente, então o resultado não depende da velocidade do PC.
 */
struct FTDGTestWorld : public FTestWorldWrapper
{
	static constexpr float FrameTime = 1.f / 60.f;

	FTDGTestWorld()
	{
		CreateTestWorld(EWorldType::Game);
		BeginPlayInTestWorld();
		SpawnBlock(FVector(0, 0, -50), FVector(5000, 5000, 50));
	}

	/** Bloco sólido invisível. Extent é metade do tamanho. */
	AActor* SpawnBlock(const FVector& Center, const FVector& Extent)
	{
		AActor* Actor = GetTestWorld()->SpawnActor<AActor>();
		UBoxComponent* Box = NewObject<UBoxComponent>(Actor);
		Box->SetBoxExtent(Extent);
		Box->SetCollisionProfileName(TEXT("BlockAll"));
		Actor->SetRootComponent(Box);
		Box->RegisterComponent();
		Actor->SetActorLocation(Center);
		return Actor;
	}

	/** Cria personagem e controller já ligados um ao outro. */
	template <typename TController = APlayerController, typename TCharacter = ATDGCharacter>
	TCharacter* SpawnPlayer(const FVector& Location = FVector(0, 0, 90), float Yaw = 0.f)
	{
		TCharacter* Character = GetTestWorld()->SpawnActor<TCharacter>(Location, FRotator(0, Yaw, 0));
		TController* Controller = GetTestWorld()->SpawnActor<TController>();

		// Não há jogador local no mundo de teste. Sem isto, o CharacterMovement
		// trataria o controller como remoto e não se moveria.
		Controller->SetAsLocalPlayerController();
		Controller->Possess(Character);
		return Character;
	}

	/** Câmera fixa olhando para um ponto, como as das zonas. */
	void LookFrom(ATDGPlayerController& Player, const FVector& Location, const FVector& Focus)
	{
		// Sem um jogador local, a Unreal espera a câmera vir da rede e não a atualiza.
		Player.PlayerCameraManager->bUseClientSideCameraUpdates = false;
		Player.SetViewTarget(GetTestWorld()->SpawnActor<ACameraActor>(Location, (Focus - Location).Rotation()));
		Advance(0.05f);
	}

	/** Leva o cursor da mira até onde um ponto do mundo aparece na tela. */
	void PointAt(ATDGPlayerController& Player, const UTDGCombatComponent& Combat, const FVector& Point)
	{
		const FTDGFrameView View = Player.GetFrameView();
		Player.MoveAimCursor(View.Project(Point).Position - View.Project(Combat.GetAimPoint()).Position);
		Advance(0.05f);
	}

	void Advance(float Seconds)
	{
		for (int32 Frame = FMath::RoundToInt(Seconds / FrameTime); Frame > 0; --Frame)
		{
			TickTestWorld(FrameTime);
		}
	}
};

/**
 * Os testes usam a classe C++ do controller, sem as teclas definidas no Blueprint.
 * O erro que ele registra é correto no jogo e esperado aqui.
 */
inline void TDGExpectMissingInputAssets(FAutomationTestBase& Test)
{
	Test.AddExpectedError(TEXT("sem assets de input"), EAutomationExpectedErrorFlags::Contains, 0);
}

/** Tecla ou botão simulado. A Unreal 5.7 ignora um toque que começa e termina no mesmo quadro. */
inline void TDGSendKey(APlayerController& Player, const FKey& Key, EInputEvent Event)
{
	Player.InputKey(FInputKeyEventArgs::CreateSimulated(Key, Event, Event == IE_Released ? 0.f : 1.f));
}

/** Diferença entre dois ângulos, sempre positiva e no menor sentido. */
inline float TDGAngleBetween(float A, float B)
{
	return FMath::Abs(FMath::FindDeltaAngleDegrees(A, B));
}

#endif // WITH_DEV_AUTOMATION_TESTS
