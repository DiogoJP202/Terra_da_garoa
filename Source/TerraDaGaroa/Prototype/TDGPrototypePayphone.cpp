// Terra da Garoa

#include "Prototype/TDGPrototypePayphone.h"

#include "Camera/CameraComponent.h"
#include "Camera/TDGCameraDirectorComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "Player/TDGPlayerController.h"
#include "Sound/TDGNoise.h"
#include "Sound/TDGPortalComponent.h"

#define LOCTEXT_NAMESPACE "TDGPrototype"

ATDGPrototypePayphone::ATDGPrototypePayphone()
{
	InteractionText = LOCTEXT("UsePayphone", "Usar o orelhão");

	// O disco só precisa de quadros enquanto alguém o vê de perto.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	// O pivô é o pé do poste. A altura é a do disco.
	const FVector DialPlace(15.0, 0.0, 133.0);
	Handset->SetRelativeLocation(DialPlace + FVector(20.0, 0.0, 0.0));

	Shell = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shell"));
	Shell->SetupAttachment(GetRootComponent());

	Dial = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Dial"));
	Dial->SetRelativeLocation(DialPlace);

	Hand = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Hand"));
	Hand->SetRelativeRotation(FRotator(-41.4, -34.1, -18.0));
	Hand->SetVisibility(false);
	for (UStaticMeshComponent* Part : { Dial.Get(), Hand.Get() })
	{
		Part->SetupAttachment(GetRootComponent());
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	CloseUp = CreateDefaultSubobject<UCameraComponent>(TEXT("CloseUp"));
	CloseUp->SetupAttachment(GetRootComponent());
	CloseUp->SetRelativeLocationAndRotation(DialPlace + FVector(49.0, -2.0, 10.0), FRotator(-13.0, 180.0, 0.0));
	CloseUp->SetFieldOfView(50.f);

	Lamp = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lamp"));
	Lamp->SetupAttachment(GetRootComponent());
	Lamp->SetRelativeLocation(DialPlace + FVector(27.0, -8.0, 50.0));
	Lamp->SetCastShadows(false);
}

void ATDGPrototypePayphone::BeginPlay()
{
	Super::BeginPlay();
	HandPose = Hand->GetRelativeRotation().Quaternion();
}

void ATDGPrototypePayphone::Interact(AActor* Interactor)
{
	APawn* Body = Cast<APawn>(Interactor);
	const ATDGPlayerController* Player = Body ? Body->GetController<ATDGPlayerController>() : nullptr;
	if (!Player || IsInUse())
	{
		return;
	}
	User = Body;
	MakeNoise(ETDGNoiseKind::PhoneHook, Body);
	MoveHandset(ETDGHandsetPlace::InHand);
	Body->SetActorHiddenInGame(true);
	Hand->SetVisibility(true);
	ShowDial();
	SetActorTickEnabled(true);
	Player->GetCameraDirector()->EnterCloseUp(*this);
}

void ATDGPrototypePayphone::Leave()
{
	APawn* Body = User.Get();
	if (!Body)
	{
		return;
	}
	MakeNoise(ETDGNoiseKind::PhoneHook, Body);
	MoveHandset(ETDGHandsetPlace::OnHook);
	User.Reset();
	Motion.Reset();
	ShowDial();
	SetActorTickEnabled(false);
	Hand->SetVisibility(false);
	Body->SetActorHiddenInGame(false);
	if (const ATDGPlayerController* Player = Body->GetController<ATDGPlayerController>())
	{
		Player->GetCameraDirector()->LeaveCloseUp();
	}
}

void ATDGPrototypePayphone::Press(int32 Digit)
{
	if (IsInUse())
	{
		Motion.Press(Digit);
	}
}

void ATDGPrototypePayphone::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const FTDGDialEvents Events = Motion.Advance(DeltaSeconds, Pace);
	for (int32 Notch = 0; Notch < Events.Notches; ++Notch)
	{
		MakeNoise(ETDGNoiseKind::DialTurn, User.Get());
	}
	for (int32 Pulse = 0; Pulse < Events.Pulses; ++Pulse)
	{
		MakeNoise(ETDGNoiseKind::DialClick, User.Get());
	}
	ShowDial();
}

void ATDGPrototypePayphone::ShowDial()
{
	// De frente, a direita da tela é -Y, e um giro positivo da Unreal em torno de X é anti-horário.
	Dial->SetRelativeRotation(FRotator(0.0, 0.0, -Motion.GetAngle()));

	const FVector& Finger = Motion.GetFinger();
	Hand->SetRelativeLocationAndRotation(
		Dial->GetRelativeLocation() + FVector(Finger.X * HandLift - FingerDepth, -Finger.Y * HoleRadius, Finger.Z * HoleRadius),
		FQuat(FRotator(0.0, 0.0, -Finger.Y * HandLean)) * HandPose);
}

#undef LOCTEXT_NAMESPACE
