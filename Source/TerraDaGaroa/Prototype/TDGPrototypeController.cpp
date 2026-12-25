// Terra da Garoa

#include "Prototype/TDGPrototypeController.h"

#include "Character/TDGCharacter.h"
#include "Character/TDGLocomotionComponent.h"
#include "Combat/TDGCombatComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/PawnMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Prototype/TDGPlaytestRecorder.h"
#include "Prototype/TDGPrototypeCharacter.h"
#include "Prototype/TDGPrototypeTarget.h"
#include "Visual/TDGVisualStyle.h"
#include "Visual/TDGVisualStyleActor.h"

ATDGPrototypeController::ATDGPrototypeController()
{
	Recorder = CreateDefaultSubobject<UTDGPlaytestRecorder>(TEXT("Recorder"));
}

void ATDGPrototypeController::BeginPlay()
{
	Super::BeginPlay();
	if (TActorIterator<ATDGVisualStyleActor> It(GetWorld()); It)
	{
		StyleActor = *It;
	}
}

void ATDGPrototypeController::SetupInputComponent()
{
	Super::SetupInputComponent();

	UEnhancedInputComponent* Input = CastChecked<UEnhancedInputComponent>(InputComponent);
	Input->BindAction(SetupAAction, ETriggerEvent::Started, this, &ATDGPrototypeController::SetSetup, ETDGPrototypeSetup::A);
	Input->BindAction(SetupBAction, ETriggerEvent::Started, this, &ATDGPrototypeController::SetSetup, ETDGPrototypeSetup::B);
	Input->BindAction(ToggleLockAction, ETriggerEvent::Started, this, &ATDGPrototypeController::ToggleLockOn);
	Input->BindAction(RestartAction, ETriggerEvent::Started, this, &ATDGPrototypeController::RestartRun);
	Input->BindAction(NextStyleAction, ETriggerEvent::Started, this, &ATDGPrototypeController::NextVisualStyle);
	Input->BindAction(NextBodyAction, ETriggerEvent::Started, this, &ATDGPrototypeController::NextBody);
	Input->BindAction(NextMapAction, ETriggerEvent::Started, this, &ATDGPrototypeController::NextMap);
}

void ATDGPrototypeController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	StartTransform = InPawn->GetActorTransform();
	ApplySetup();
}

void ATDGPrototypeController::SetSetup(ETDGPrototypeSetup InSetup)
{
	Setup = InSetup;
	ChangeSetup();
}

void ATDGPrototypeController::SetLockOn(bool bInLockOn)
{
	bLockOn = bInLockOn;
	ChangeSetup();
}

void ATDGPrototypeController::ChangeSetup()
{
	ApplySetup();

	// Antes do primeiro passo basta trocar a opção que será medida. Depois dele, o
	// percurso misturaria duas opções e não serve para comparar.
	if (Recorder->GetState() == ETDGRunState::Ready)
	{
		Recorder->Prepare(Setup, bLockOn);
	}
	else
	{
		Recorder->Interrupt();
	}
}

void ATDGPrototypeController::RestartRun()
{
	APawn* Body = GetPawn();
	if (!Body)
	{
		return;
	}

	Recorder->Interrupt();
	SetAiming(false);
	Body->GetMovementComponent()->StopMovementImmediately();
	Body->SetActorTransform(StartTransform, false, nullptr, ETeleportType::TeleportPhysics);
	for (TActorIterator<ATDGPrototypeTarget> It(GetWorld()); It; ++It)
	{
		It->Reset();
	}
	Recorder->Prepare(Setup, bLockOn);
}

void ATDGPrototypeController::NextVisualStyle()
{
	if (StyleActor.IsValid() && VisualStyles.Num() > 0)
	{
		const int32 Current = VisualStyles.IndexOfByKey(StyleActor->GetStyle());
		StyleActor->SetStyle(VisualStyles[(Current + 1) % VisualStyles.Num()]);
	}
}

void ATDGPrototypeController::NextBody()
{
	if (ATDGPrototypeCharacter* Body = GetPawn<ATDGPrototypeCharacter>())
	{
		Body->NextBody();
	}
}

void ATDGPrototypeController::NextMap()
{
	if (Maps.Num() > 0)
	{
		// Ao jogar dentro do editor, a Unreal põe um prefixo no nome do mapa.
		const FString Current = UWorld::RemovePIEPrefix(GetWorld()->GetOutermost()->GetName());
		const int32 Index = Maps.IndexOfByPredicate([&Current](const TSoftObjectPtr<UWorld>& Map) { return Map.GetLongPackageName() == Current; });
		UGameplayStatics::OpenLevelBySoftObjectPtr(this, Maps[(Index + 1) % Maps.Num()]);
	}
}

const UTDGVisualStyle* ATDGPrototypeController::GetVisualStyle() const
{
	return StyleActor.IsValid() ? StyleActor->GetStyle() : nullptr;
}

void ATDGPrototypeController::ApplySetup()
{
	SetAiming(false); // Com a arma erguida, A e D mudariam de sentido no meio da mira.

	// Toda a diferença entre as opções está aqui. Nenhuma tem código próprio.
	if (const ATDGCharacter* Body = GetPawn<ATDGCharacter>())
	{
		Body->GetCombat()->SetAimMode(bLockOn ? ETDGAimMode::LockOn : ETDGAimMode::Body);
		Body->GetLocomotion()->SetScheme(Setup == ETDGPrototypeSetup::A ? ETDGMovementScheme::Tank : ETDGMovementScheme::CameraRelative);
	}
}
