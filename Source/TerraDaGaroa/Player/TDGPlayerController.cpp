// Terra da Garoa

#include "Player/TDGPlayerController.h"

#include "Camera/PlayerCameraManager.h"
#include "Camera/TDGCameraDirectorComponent.h"
#include "Camera/TDGFrame.h"
#include "Character/TDGCharacter.h"
#include "Character/TDGLocomotionComponent.h"
#include "Combat/TDGCombatComponent.h"
#include "Combat/TDGCombatTarget.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Health/TDGHealthComponent.h"
#include "InputActionValue.h"
#include "Interaction/TDGInteractionComponent.h"
#include "TerraDaGaroa.h"
#include "UI/TDGInterfaceComponent.h"

ATDGPlayerController::ATDGPlayerController()
{
	CameraDirector = CreateDefaultSubobject<UTDGCameraDirectorComponent>(TEXT("CameraDirector"));
	Interface = CreateDefaultSubobject<UTDGInterfaceComponent>(TEXT("Interface"));

	// Por padrão a Unreal devolve a visão ao personagem sempre que ele é assumido.
	// Aqui quem escolhe a visão é o diretor.
	bAutoManageActiveCameraTarget = false;
}

void ATDGPlayerController::BeginPlay()
{
	Super::BeginPlay();

	CameraDirector->OnCameraCut.AddUObject(this, &ATDGPlayerController::HandleCameraCut);

	UEnhancedInputLocalPlayerSubsystem* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (Input && InputMapping)
	{
		Input->AddMappingContext(InputMapping, 0);
	}
}

void ATDGPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (!InputMapping || !MoveAction || !RunAction || !InteractAction || !AimAction || !AttackAction || !AimCursorAction)
	{
		UE_LOG(LogTDG, Error, TEXT("%s está sem assets de input. Use o Blueprint derivado, não a classe C++."), *GetName());
		return;
	}

	// Triggered repete a cada quadro com a tecla pressionada. Completed avisa uma
	// vez, com valor zero, quando ela é solta. Correr também repete: quem foi solto pela
	// criatura com a tecla apertada já sai correndo, sem precisar apertar de novo.
	UEnhancedInputComponent* Input = CastChecked<UEnhancedInputComponent>(InputComponent);
	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ATDGPlayerController::HandleMove);
	Input->BindAction(MoveAction, ETriggerEvent::Completed, this, &ATDGPlayerController::HandleMove);
	Input->BindAction(RunAction, ETriggerEvent::Triggered, this, &ATDGPlayerController::HandleRun);
	Input->BindAction(RunAction, ETriggerEvent::Completed, this, &ATDGPlayerController::HandleRun);
	if (SoftStepAction)
	{
		Input->BindAction(SoftStepAction, ETriggerEvent::Triggered, this, &ATDGPlayerController::HandleSoftStep);
		Input->BindAction(SoftStepAction, ETriggerEvent::Completed, this, &ATDGPlayerController::HandleSoftStep);
	}
	Input->BindAction(InteractAction, ETriggerEvent::Started, this, &ATDGPlayerController::HandleInteract);
	if (InventoryAction)
	{
		Input->BindAction(InventoryAction, ETriggerEvent::Started, this, &ATDGPlayerController::HandleInventory);
	}
	if (PauseAction)
	{
		Input->BindAction(PauseAction, ETriggerEvent::Started, this, &ATDGPlayerController::HandlePause);
	}
	Input->BindAction(AimAction, ETriggerEvent::Started, this, &ATDGPlayerController::HandleAim);
	Input->BindAction(AimAction, ETriggerEvent::Completed, this, &ATDGPlayerController::HandleAim);
	Input->BindAction(AimCursorAction, ETriggerEvent::Triggered, this, &ATDGPlayerController::HandleAimCursor);
	Input->BindAction(AttackAction, ETriggerEvent::Started, this, &ATDGPlayerController::HandleAttack);
	Input->BindAction(AttackAction, ETriggerEvent::Completed, this, &ATDGPlayerController::HandleAttack);
}

void ATDGPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	Interface->Follow(Cast<ATDGCharacter>(InPawn));
}

void ATDGPlayerController::OnUnPossess()
{
	Interface->Follow(nullptr);
	Super::OnUnPossess();
}

void ATDGPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime); // Lê o input deste quadro.
	UpdateAimCursor();
}

void ATDGPlayerController::GetAudioListenerPosition(FVector& OutLocation, FVector& OutFrontDir, FVector& OutRightDir) const
{
	Super::GetAudioListenerPosition(OutLocation, OutFrontDir, OutRightDir); // A câmera.
	if (const APawn* Body = GetPawn())
	{
		OutLocation = Body->GetActorLocation();
	}
}

FTDGFrameView ATDGPlayerController::GetFrameView() const
{
	FTDGFrameView View;
	if (PlayerCameraManager)
	{
		View.Location = PlayerCameraManager->GetCameraLocation();
		View.Rotation = PlayerCameraManager->GetCameraRotation();
		View.FieldOfView = PlayerCameraManager->GetFOVAngle();
	}

	// Sem tela aberta, como nos testes, vale a proporção padrão.
	int32 Width = 0;
	int32 Height = 0;
	GetViewportSize(Width, Height);
	if (Width > 0 && Height > 0)
	{
		View.AspectRatio = static_cast<float>(Width) / Height;
	}
	return View;
}

void ATDGPlayerController::UpdateAimCursor()
{
	const FVector2D Move = CursorMove;
	CursorMove = FVector2D::ZeroVector;

	const ATDGCharacter* Body = GetPawn<ATDGCharacter>();
	UTDGCombatComponent* Combat = Body ? Body->GetCombat() : nullptr;
	if (!Combat || !Combat->IsAiming() || Combat->GetAimMode() != ETDGAimMode::Body)
	{
		return;
	}

	// O cursor não é desenhado nem guarda posição própria: ele é um ponto do laser visto
	// pela câmera. Por isso acompanha o corpo quando as teclas o viram.
	const FTDGFrameView View = GetFrameView();
	const FVector Weapon = Combat->GetWeaponLocation();
	const FVector Path = Combat->GetAimPoint() - Weapon;
	FTDGFramePoint Cursor = View.Project(Weapon + Path);
	if (!Cursor.bInside)
	{
		if (Move.IsNearlyZero())
		{
			return;
		}
		// O ponto saiu do quadro. Continua a partir de um mais perto, na mesma direção.
		for (double Part = 0.9; Part > 0.05 && !Cursor.bInside; Part -= 0.1)
		{
			Cursor = View.Project(Weapon + Path * Part);
		}
		if (!Cursor.bInside)
		{
			return; // Nem perto do corpo se vê a mira. Restam as teclas.
		}
	}

	// Refeito mesmo com o mouse parado, porque um alvo pode ter entrado sob o cursor.
	const FVector2D Position = FVector2D::Max(FVector2D(-1, -1), FVector2D::Min(FVector2D(1, 1), Cursor.Position + Move));
	Combat->SetAimPoint(FindPointInFrame(View, Position, Weapon.Z));
}

FVector ATDGPlayerController::FindPointInFrame(const FTDGFrameView& View, const FVector2D& Position, double WeaponHeight) const
{
	constexpr double Reach = 5000.0;
	const FVector Direction = View.Deproject(Position);

	const FCollisionQueryParams Query(SCENE_QUERY_STAT(TDGAimCursor), false, GetPawn());
	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByChannel(Hit, View.Location, View.Location + Direction * Reach, ECC_Visibility, Query))
	{
		const ITDGCombatTarget* Target = Cast<ITDGCombatTarget>(Hit.GetActor());
		if (Target && Target->CanBeTargeted())
		{
			return Hit.ImpactPoint;
		}
	}

	// Fora de um alvo o tiro sai reto. Se valesse o chão ou a parede sob o cursor, um
	// movimento para baixo faria a arma apontar para os pés.
	const double Drop = WeaponHeight - View.Location.Z;
	const double Length = Drop * Direction.Z > 0.0 ? FMath::Min(Drop / Direction.Z, Reach) : Reach;
	const FVector Point = View.Location + Direction * Length;
	return FVector(Point.X, Point.Y, WeaponHeight);
}

ATDGCharacter* ATDGPlayerController::GetActingBody() const
{
	ATDGCharacter* Body = GetPawn<ATDGCharacter>();
	return Body && !Body->GetHealth()->IsIncapacitated() ? Body : nullptr;
}

void ATDGPlayerController::SetAiming(bool bAiming)
{
	if (const ATDGCharacter* Body = GetActingBody())
	{
		Body->GetCombat()->SetAiming(bAiming);
	}
}

void ATDGPlayerController::HandleMove(const FInputActionValue& Value)
{
	if (const ATDGCharacter* Body = GetActingBody())
	{
		Body->GetLocomotion()->SetMoveInput(Value.Get<FVector2D>(), CameraDirector->GetViewYaw());
	}
}

void ATDGPlayerController::HandleRun(const FInputActionValue& Value)
{
	if (const ATDGCharacter* Body = GetActingBody())
	{
		Body->GetLocomotion()->SetRunning(Value.Get<bool>());
	}
}

void ATDGPlayerController::HandleSoftStep(const FInputActionValue& Value)
{
	if (const ATDGCharacter* Body = GetActingBody())
	{
		Body->GetLocomotion()->SetSoftStep(Value.Get<bool>());
	}
}

void ATDGPlayerController::HandleInteract()
{
	if (const ATDGCharacter* Body = GetActingBody())
	{
		Body->GetInteraction()->TryInteract();
	}
}

void ATDGPlayerController::HandleInventory()
{
	Interface->OpenItems();
}

void ATDGPlayerController::HandlePause()
{
	Interface->OpenPause();
}

void ATDGPlayerController::HandleAim(const FInputActionValue& Value)
{
	SetAiming(Value.Get<bool>());
}

void ATDGPlayerController::HandleAimCursor(const FInputActionValue& Value)
{
	// O mouse mede o mesmo nos dois eixos, mas o quadro é mais largo que alto.
	const FVector2D Mouse = Value.Get<FVector2D>() * AimCursorSpeed;
	MoveAimCursor(FVector2D(Mouse.X, -Mouse.Y * GetFrameView().AspectRatio));
}

void ATDGPlayerController::HandleAttack(const FInputActionValue& Value)
{
	if (const ATDGCharacter* Body = GetActingBody())
	{
		if (Value.Get<bool>())
		{
			Body->GetCombat()->Attack();
		}
		else
		{
			Body->GetCombat()->ReleaseAttack();
		}
	}
}

void ATDGPlayerController::HandleCameraCut(float PreviousYaw, float NewYaw)
{
	if (const ATDGCharacter* Body = GetPawn<ATDGCharacter>())
	{
		Body->GetLocomotion()->HandleCameraCut(PreviousYaw);
	}
}
