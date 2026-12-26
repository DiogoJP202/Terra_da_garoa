// Terra da Garoa

#include "Environment/TDGOpening.h"

#include "Character/TDGLocomotionComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Persistence/TDGPersistentComponent.h"
#include "Sound/TDGPortalComponent.h"
#include "Sound/TDGSoundSubsystem.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "TDGEnvironment"

namespace
{
	constexpr double LeafThickness = 6.0;

	/** Folga entre a folha e o batente. */
	constexpr double LeafGap = 1.0;
}

ATDGOpening::ATDGOpening()
{
	// O Tick só fica ligado enquanto a folha está girando.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	InteractionText = LOCTEXT("OpenDoor", "Abrir porta");
	CloseText = LOCTEXT("CloseDoor", "Fechar porta");

	Portal = CreateDefaultSubobject<UTDGPortalComponent>(TEXT("Portal"));
	Portal->SetupAttachment(GetRootComponent());
	Portal->Setup(true, 6.f, false);
	Persistent = CreateDefaultSubobject<UTDGPersistentComponent>(TEXT("Persistent"));

	Hinge = CreateDefaultSubobject<USceneComponent>(TEXT("Hinge"));
	Hinge->SetupAttachment(GetRootComponent());
	Mesh->SetupAttachment(Hinge);

	// A rota da criatura passa pelo vão mesmo com a folha fechada. Ela descobre a porta ao encostar.
	Mesh->SetCanEverAffectNavigation(false);
}

void ATDGOpening::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	const double Side = bHingeOnRight ? 1.0 : -1.0;
	const double Middle = Sill + Height * 0.5;
	Portal->SetRelativeLocation(FVector(0.0, 0.0, Middle));
	Hinge->SetRelativeLocation(FVector(0.0, Side * Width * 0.5, 0.0));
	Mesh->SetRelativeLocation(FVector(0.0, -Side * Width * 0.5, Middle));
	Mesh->SetRelativeScale3D(FVector(LeafThickness, Width - LeafGap * 2.0, Height - LeafGap * 2.0) / 100.0);
}

void ATDGOpening::BeginPlay()
{
	Super::BeginPlay();
	Portal->OnOpenRequested.AddUObject(this, &ATDGOpening::HandleOpenRequested);
}

bool ATDGOpening::CanInteract() const
{
	return !IsActorTickEnabled() && (!Portal->IsOpen() || IsDoorwayClear());
}

FText ATDGOpening::GetInteractionText() const
{
	return Portal->IsOpen() ? CloseText : InteractionText;
}

FVector ATDGOpening::GetInteractionLocation() const
{
	return Portal->GetComponentLocation();
}

FTDGInteractionResult ATDGOpening::HandleInteraction(AActor* Interactor)
{
	const UTDGLocomotionComponent* Locomotion = Interactor ? Interactor->FindComponentByClass<UTDGLocomotionComponent>() : nullptr;
	const bool bOpen = !Portal->IsOpen();
	switch (Locomotion ? Locomotion->GetGait() : ETDGGait::Walk)
	{
	case ETDGGait::Soft:
		Swing(bOpen, SoftSeconds, ETDGNoiseKind::DoorSoft, Interactor);
		break;
	case ETDGGait::Walk:
		Swing(bOpen, NormalSeconds, ETDGNoiseKind::Door, Interactor);
		break;
	case ETDGGait::Run:
		Swing(bOpen, SlamSeconds, ETDGNoiseKind::DoorSlam, Interactor);
		break;
	}
	return FTDGInteractionResult::Done();
}

void ATDGOpening::HandleOpenRequested(AActor* By, float Seconds)
{
	if (!Portal->IsOpen())
	{
		Swing(true, Seconds, ETDGNoiseKind::Door, By);
	}
}

void ATDGOpening::Swing(bool bOpen, float Seconds, ETDGNoiseKind Kind, AActor* By)
{
	TargetAngle = bOpen ? OpenAngle : 0.f;
	DegreesPerSecond = OpenAngle / FMath::Max(Seconds, 0.05f);
	NoiseKind = Kind;
	MovedBy = By;
	SetActorTickEnabled(true);
	GetWorldTimerManager().ClearTimer(SpringTimer); // Mexeram nela. A mola volta a contar quando ela acabar de abrir.

	// A folha em movimento atravessa quem estiver perto em vez de empurrar. Ela só
	// bloqueia depois de fechada.
	Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	if (bOpen)
	{
		Portal->SetOpen(true);
		MakeNoise();
		OnStateChanged.Broadcast(TDGState::Open);
	}
}

void ATDGOpening::SaveState(FTDGObjectState& State) const
{
	State.Set(TDGState::Open, TargetAngle != 0.f ? 1 : 0); // No meio do caminho, vale para onde a folha vai.
}

void ATDGOpening::LoadState(const FTDGObjectState& State)
{
	const bool bOpen = State.Get(TDGState::Open) != 0;
	SetActorTickEnabled(false);
	GetWorldTimerManager().ClearTimer(SpringTimer);
	TargetAngle = bOpen ? OpenAngle : 0.f;
	Angle = TargetAngle;
	TurnLeaf();
	Mesh->SetCollisionResponseToChannel(ECC_Pawn, bOpen ? ECR_Ignore : ECR_Block);
	Portal->SetOpen(bOpen);
	if (bOpen)
	{
		StartSpring();
	}
}

void ATDGOpening::TurnLeaf()
{
	Hinge->SetRelativeRotation(FRotator(0.0, bHingeOnRight ? -Angle : Angle, 0.0));
}

void ATDGOpening::StartSpring()
{
	if (SpringSeconds > 0.f)
	{
		GetWorldTimerManager().SetTimer(SpringTimer, this, &ATDGOpening::CloseBySpring, SpringSeconds, true);
	}
}

void ATDGOpening::CloseBySpring()
{
	// Com alguém no vão ela espera, e o relógio tenta de novo.
	if (IsDoorwayClear())
	{
		Swing(false, SoftSeconds, ETDGNoiseKind::DoorSpring, nullptr);
	}
}

void ATDGOpening::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Angle = FMath::FInterpConstantTo(Angle, TargetAngle, DeltaSeconds, DegreesPerSecond);
	TurnLeaf();
	if (Angle != TargetAngle)
	{
		return;
	}

	if (TargetAngle == 0.f)
	{
		if (!IsDoorwayClear())
		{
			TargetAngle = OpenAngle; // Alguém entrou no vão enquanto ela fechava.
			return;
		}
		Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
		Portal->SetOpen(false);
		MakeNoise();
		OnStateChanged.Broadcast(TDGState::Closed);
	}
	else
	{
		StartSpring();
	}
	SetActorTickEnabled(false);
}

void ATDGOpening::MakeNoise()
{
	GetWorld()->GetSubsystem<UTDGSoundSubsystem>()->MakeNoise(NoiseKind, Portal->GetComponentLocation(), MovedBy.Get());
}

bool ATDGOpening::IsDoorwayClear() const
{
	const FCollisionShape Leaf = FCollisionShape::MakeBox(FVector(LeafThickness, Width, Height) * 0.5);
	return !GetWorld()->OverlapAnyTestByObjectType(Portal->GetComponentLocation(), GetActorQuat(), FCollisionObjectQueryParams(ECC_Pawn), Leaf);
}

#undef LOCTEXT_NAMESPACE
