// Terra da Garoa

#include "Camera/TDGCameraDirectorComponent.h"

#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "Camera/TDGCameraZone.h"
#include "Camera/TDGFollowCamera.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

UTDGCameraDirectorComponent::UTDGCameraDirectorComponent()
{
	FollowCameraClass = ATDGFollowCamera::StaticClass();
}

void UTDGCameraDirectorComponent::BeginPlay()
{
	Super::BeginPlay();

	APlayerController* Player = GetPlayer();
	Player->OnPossessedPawnChanged.AddDynamic(this, &UTDGCameraDirectorComponent::HandlePawnChanged);

	// O corpo pode ter sido assumido antes do BeginPlay.
	if (Player->GetPawn())
	{
		HandlePawnChanged(nullptr, Player->GetPawn());
	}
}

void UTDGCameraDirectorComponent::HandlePawnChanged(APawn*, APawn* NewPawn)
{
	Selector.Reset();
	KnownZones.Reset();
	if (!NewPawn)
	{
		return;
	}

	// O corpo nasce antes de ter um controller, então a zona em que ele nasceu não
	// encontrou a quem avisar. Aqui essa informação é recuperada.
	TArray<AActor*> Zones;
	NewPawn->GetOverlappingActors(Zones, ATDGCameraZone::StaticClass());
	for (AActor* Actor : Zones)
	{
		ATDGCameraZone* Zone = CastChecked<ATDGCameraZone>(Actor);
		if (Zone->IsInsideEntry(*NewPawn))
		{
			EnterZone(Zone);
		}
	}

	if (Mode == ETDGCameraMode::ThirdPerson)
	{
		StartFollowing();
	}
}

void UTDGCameraDirectorComponent::SetMode(ETDGCameraMode InMode)
{
	if (Mode == InMode)
	{
		return;
	}
	Mode = InMode;

	if (Mode == ETDGCameraMode::ThirdPerson)
	{
		StartFollowing();
		return;
	}

	if (FollowCamera)
	{
		FollowCamera->Follow(nullptr);
	}
	if (ActiveZone.IsValid())
	{
		CutTo(ActiveZone->GetCamera());
	}
}

void UTDGCameraDirectorComponent::StartFollowing()
{
	APlayerController* Player = GetPlayer();
	APawn* Pawn = Player->GetPawn();
	if (!Pawn)
	{
		return; // Um corpo novo passa por HandlePawnChanged, que tenta de novo.
	}

	if (!FollowCamera)
	{
		FActorSpawnParameters SpawnParameters;
		SpawnParameters.Owner = Player;
		FollowCamera = GetWorld()->SpawnActor<ATDGFollowCamera>(FollowCameraClass, SpawnParameters);
	}

	// Começa atrás do personagem. Sem isto, a câmera nasceria no ângulo em que o
	// mouse parou da última vez.
	Player->SetControlRotation(FRotator(FollowCamera->GetInitialPitch(), Pawn->GetActorRotation().Yaw, 0.0));
	if (Player->PlayerCameraManager)
	{
		Player->PlayerCameraManager->ViewPitchMin = FollowCamera->GetMinPitch();
		Player->PlayerCameraManager->ViewPitchMax = FollowCamera->GetMaxPitch();
	}

	FollowCamera->Follow(Pawn);
	CutTo(FollowCamera);
}

void UTDGCameraDirectorComponent::EnterZone(ATDGCameraZone* Zone)
{
	const int32 Id = Zone->GetUniqueID();
	KnownZones.Add(Id, Zone);
	Selector.Enter(Id, Zone->GetPriority());
	UpdateActiveZone();
}

void UTDGCameraDirectorComponent::ExitZone(ATDGCameraZone* Zone)
{
	const int32 Id = Zone->GetUniqueID();
	KnownZones.Remove(Id);
	Selector.Exit(Id);
	UpdateActiveZone();
}

void UTDGCameraDirectorComponent::UpdateActiveZone()
{
	const TWeakObjectPtr<ATDGCameraZone>* Selected = KnownZones.Find(Selector.GetCurrent());

	// Fora de todas as zonas a última câmera permanece: melhor um enquadramento
	// distante do que nenhum.
	if (!Selected || !Selected->IsValid() || *Selected == ActiveZone)
	{
		return;
	}

	const float PreviousYaw = GetViewYaw();
	const bool bFirstCamera = !ActiveZone.IsValid();
	ActiveZone = *Selected;

	if (Mode != ETDGCameraMode::FixedZones)
	{
		return;
	}

	CutTo(ActiveZone->GetCamera());
	if (!bFirstCamera)
	{
		OnCameraCut.Broadcast(PreviousYaw, GetViewYaw());
	}
}

void UTDGCameraDirectorComponent::CutTo(AActor* ViewTarget)
{
	APlayerController* Player = GetPlayer();
	Player->SetViewTargetWithBlend(ViewTarget, 0.f);
	if (Player->PlayerCameraManager)
	{
		// Descarta o histórico dos efeitos temporais. Sem isto, restos da imagem
		// anterior aparecem por alguns quadros após o corte.
		Player->PlayerCameraManager->SetGameCameraCutThisFrame();
	}
}

float UTDGCameraDirectorComponent::GetViewYaw() const
{
	if (Mode == ETDGCameraMode::FixedZones && ActiveZone.IsValid())
	{
		return ActiveZone->GetCamera()->GetActorRotation().Yaw;
	}
	return GetPlayer()->GetControlRotation().Yaw;
}

APlayerController* UTDGCameraDirectorComponent::GetPlayer() const
{
	return CastChecked<APlayerController>(GetOwner());
}
