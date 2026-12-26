// Terra da Garoa

#include "Prototype/TDGPrototypePayphone.h"

#include "Camera/CameraComponent.h"
#include "Camera/TDGCameraDirectorComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/Pawn.h"
#include "Player/TDGPlayerController.h"
#include "Prototype/TDGPhoneCallComponent.h"
#include "Puzzles/TDGPuzzleComponent.h"
#include "Sound/TDGEarComponent.h"
#include "Sound/TDGNoise.h"
#include "Sound/TDGPortalComponent.h"
#include "UI/TDGInterfaceComponent.h"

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

	Call = CreateDefaultSubobject<UTDGPhoneCallComponent>(TEXT("Call"));
}

void ATDGPrototypePayphone::BeginPlay()
{
	Super::BeginPlay();
	HandPose = Hand->GetRelativeRotation().Quaternion();
	BindInput();
}

void ATDGPrototypePayphone::BindInput()
{
	EnableInput(GetWorld()->GetFirstPlayerController());
	if (UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(InputComponent); Input && LeaveAction)
	{
		Input->BindAction(LeaveAction, ETriggerEvent::Started, this, &ATDGPrototypePayphone::Leave);
		for (int32 Digit = 0; Digit < DigitActions.Num(); ++Digit)
		{
			Input->BindAction(DigitActions[Digit], ETriggerEvent::Started, this, &ATDGPrototypePayphone::Press, Digit);
		}
	}
}

FText ATDGPrototypePayphone::GetInteractionText() const
{
	if (IsInUse())
	{
		return LOCTEXT("LeavePayphone", "Largar o fone");
	}
	return Call->GetState() == ETDGCallState::HungUp ? InteractionText : LOCTEXT("BackToPayphone", "Voltar ao fone");
}

FTDGInteractionResult ATDGPrototypePayphone::HandleInteraction(AActor* Interactor)
{
	APawn* Body = Cast<APawn>(Interactor);
	if (!Body || IsInUse())
	{
		return FTDGInteractionResult::Refused(FText::GetEmpty());
	}
	User = Body;
	SetInUse(*Body, true);
	MoveHandset(ETDGHandsetPlace::InHand);
	MakeNoise(ETDGNoiseKind::PhoneHook, Body);
	Call->PickUp();
	return FTDGInteractionResult::Done(LOCTEXT("HowToDial", "Os números do teclado discam o ramal."));
}

void ATDGPrototypePayphone::Leave()
{
	APawn* Body = User.Get();
	if (!Body)
	{
		return;
	}
	Call->PutDown();
	const bool bHungUp = Call->GetState() == ETDGCallState::HungUp;
	if (bHungUp)
	{
		Typed.Reset();
	}
	MakeNoise(ETDGNoiseKind::PhoneHook, Body);
	MoveHandset(bHungUp ? ETDGHandsetPlace::OnHook : ETDGHandsetPlace::Hanging);
	Motion.Reset();
	DialOriginId = 0;
	User.Reset();
	SetInUse(*Body, false);
}

void ATDGPrototypePayphone::SetInUse(APawn& Body, bool bInUse)
{
	ShowDial();
	Hand->SetVisibility(bInUse);
	SetActorTickEnabled(bInUse);
	Body.SetActorHiddenInGame(bInUse);
	if (UTDGEarComponent* Ear = Body.FindComponentByClass<UTDGEarComponent>())
	{
		Ear->SetHandset(bInUse ? Handset.Get() : nullptr);
	}
	SetKeys(bInUse);
	if (const ATDGPlayerController* Player = Body.GetController<ATDGPlayerController>())
	{
		if (bInUse)
		{
			Player->GetCameraDirector()->EnterCloseUp(*this);
		}
		else
		{
			Player->GetCameraDirector()->LeaveCloseUp();
		}
	}
}

void ATDGPrototypePayphone::SetKeys(bool bEnabled) const
{
	const UGameInstance* Game = GetGameInstance();
	UEnhancedInputLocalPlayerSubsystem* Keys = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Game ? Game->GetFirstGamePlayer() : nullptr);
	if (!Keys || !PhoneMapping)
	{
		return; // Como nos testes sem mapa, que não têm um jogador local.
	}
	if (bEnabled)
	{
		Keys->AddMappingContext(PhoneMapping, 1); // As do jogo estão no zero.
	}
	else
	{
		Keys->RemoveMappingContext(PhoneMapping);
	}
}

void ATDGPrototypePayphone::Press(int32 Digit)
{
	if (!IsInUse())
	{
		return;
	}
	if (Call->GetState() != ETDGCallState::Dialing)
	{
		if (Call->GetState() != ETDGCallState::Ready)
		{
			MakeNoise(ETDGNoiseKind::PhoneHook, User.Get()); // Um toque no gancho, para a linha voltar.
		}
		Call->StartNumber();
		Typed.Reset();
		Dialled.Reset();
	}
	if (Typed.Len() < ExtensionDigits)
	{
		Typed.AppendInt(Digit);
		Motion.Press(Digit);
		if (const ATDGPlayerController* Player = User->GetController<ATDGPlayerController>())
		{
			Player->GetInterface()->ShowMessage(FText::Format(LOCTEXT("Dialled", "Ramal {0}"), FText::FromString(Typed)));
		}
	}
}

void ATDGPrototypePayphone::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const FTDGDialEvents Events = Motion.Advance(DeltaSeconds, Pace);
	ShowDial();
	for (int32 Notch = 0; Notch < Events.Notches; ++Notch)
	{
		DialOriginId = MakeNoise(ETDGNoiseKind::DialTurn, User.Get(), DialOriginId);
	}
	for (int32 Pulse = 0; Pulse < Events.Pulses; ++Pulse)
	{
		DialOriginId = MakeNoise(ETDGNoiseKind::DialClick, User.Get(), DialOriginId);
	}

	for (const int32 Digit : Events.Digits)
	{
		Dialled.AppendInt(Digit);
		if (Dialled.Len() == ExtensionDigits)
		{
			Call->Call(Dialled);
			TryAsAnswer();
		}
	}
}

void ATDGPrototypePayphone::TryAsAnswer()
{
	if (UTDGPuzzleComponent* Puzzle = FindComponentByClass<UTDGPuzzleComponent>())
	{
		Puzzle->Submit(Dialled, User.Get());
	}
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
