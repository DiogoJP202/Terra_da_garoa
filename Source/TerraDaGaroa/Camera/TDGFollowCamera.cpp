// Terra da Garoa

#include "Camera/TDGFollowCamera.h"

#include "Camera/CameraComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"

ATDGFollowCamera::ATDGFollowCamera()
{
	// Depois da física, para usar a posição do corpo já resolvida neste quadro.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	PrimaryActorTick.TickGroup = TG_PostPhysics;

	Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Arm"));
	SetRootComponent(Arm);
	Arm->TargetArmLength = 240.f;
	Arm->SocketOffset = FVector(0.0, 45.0, 10.0);

	// Presa ao corpo só na posição. Se herdasse a rotação, a câmera giraria junto
	// quando o personagem virasse.
	Arm->SetUsingAbsoluteRotation(true);

	// O braço calcula a colisão da câmera, então precisa rodar depois deste ator.
	Arm->AddTickPrerequisiteActor(this);

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Arm, USpringArmComponent::SocketName);
	Camera->SetFieldOfView(80.f);
}

void ATDGFollowCamera::Follow(APawn* Target)
{
	SetActorTickEnabled(Target != nullptr);
	if (Target)
	{
		AttachToActor(Target, FAttachmentTransformRules::KeepRelativeTransform);
		SetActorRelativeLocation(FVector(0.0, 0.0, TargetHeight));
		Tick(0.f);
	}
	else
	{
		DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	}
}

void ATDGFollowCamera::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// O USpringArmComponent só faria isto sozinho se o dono dele fosse um Pawn.
	if (const APlayerController* Player = GetOwner<APlayerController>())
	{
		SetActorRotation(Player->GetControlRotation());
	}
}
