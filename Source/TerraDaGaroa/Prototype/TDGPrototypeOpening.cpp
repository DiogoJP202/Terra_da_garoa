// Terra da Garoa

#include "Prototype/TDGPrototypeOpening.h"

#include "Character/TDGLocomotionComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Sound/TDGPortalComponent.h"
#include "Sound/TDGSoundSubsystem.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "TDGPrototype"

namespace
{
	constexpr double LeafThickness = 6.0;

	/** Folga entre a folha e o batente. */
	constexpr double LeafGap = 1.0;
}

ATDGPrototypeOpening::ATDGPrototypeOpening()
{
	// O Tick só fica ligado enquanto a folha está girando.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	InteractionText = LOCTEXT("OpenDoor", "Abrir porta");
	CloseText = LOCTEXT("CloseDoor", "Fechar porta");

	Portal = CreateDefaultSubobject<UTDGPortalComponent>(TEXT("Portal"));
	Portal->SetupAttachment(GetRootComponent());
	Portal->Setup(true, 6.f, false);

	Hinge = CreateDefaultSubobject<USceneComponent>(TEXT("Hinge"));
	Hinge->SetupAttachment(GetRootComponent());
	Mesh->SetupAttachment(Hinge);

	// A rota da criatura passa pelo vão mesmo com a folha fechada. Ela descobre a porta ao encostar.
	Mesh->SetCanEverAffectNavigation(false);
}

void ATDGPrototypeOpening::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	const double Side = bHingeOnRight ? 1.0 : -1.0;
	const double Middle = Sill + Height * 0.5;
	Portal->SetRelativeLocation(FVector(0.0, 0.0, Middle));
	Hinge->SetRelativeLocation(FVector(0.0, Side * Width * 0.5, 0.0));
	Mesh->SetRelativeLocation(FVector(0.0, -Side * Width * 0.5, Middle));
	Mesh->SetRelativeScale3D(FVector(LeafThickness, Width - LeafGap * 2.0, Height - LeafGap * 2.0) / 100.0);
}

void ATDGPrototypeOpening::BeginPlay()
{
	Super::BeginPlay();
	Portal->OnOpenRequested.AddUObject(this, &ATDGPrototypeOpening::HandleOpenRequested);
}

bool ATDGPrototypeOpening::CanInteract() const
{
	return !IsActorTickEnabled() && (!Portal->IsOpen() || IsDoorwayClear());
}

FText ATDGPrototypeOpening::GetInteractionText() const
{
	return Portal->IsOpen() ? CloseText : InteractionText;
}

FVector ATDGPrototypeOpening::GetInteractionLocation() const
{
	return Portal->GetComponentLocation();
}

void ATDGPrototypeOpening::Interact(AActor* Interactor)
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
}

void ATDGPrototypeOpening::HandleOpenRequested(AActor* By, float Seconds)
{
	if (!Portal->IsOpen())
	{
		Swing(true, Seconds, ETDGNoiseKind::Door, By);
	}
}

void ATDGPrototypeOpening::Swing(bool bOpen, float Seconds, ETDGNoiseKind Kind, AActor* By)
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
	}
}

void ATDGPrototypeOpening::CloseBySpring()
{
	// Com alguém no vão ela espera, e o relógio tenta de novo.
	if (IsDoorwayClear())
	{
		Swing(false, SoftSeconds, ETDGNoiseKind::DoorSpring, nullptr);
	}
}

void ATDGPrototypeOpening::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Angle = FMath::FInterpConstantTo(Angle, TargetAngle, DeltaSeconds, DegreesPerSecond);
	Hinge->SetRelativeRotation(FRotator(0.0, bHingeOnRight ? -Angle : Angle, 0.0));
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
	}
	else if (SpringSeconds > 0.f)
	{
		GetWorldTimerManager().SetTimer(SpringTimer, this, &ATDGPrototypeOpening::CloseBySpring, SpringSeconds, true);
	}
	SetActorTickEnabled(false);
}

void ATDGPrototypeOpening::MakeNoise()
{
	GetWorld()->GetSubsystem<UTDGSoundSubsystem>()->MakeNoise(NoiseKind, Portal->GetComponentLocation(), MovedBy.Get());
}

bool ATDGPrototypeOpening::IsDoorwayClear() const
{
	const FCollisionShape Leaf = FCollisionShape::MakeBox(FVector(LeafThickness, Width, Height) * 0.5);
	return !GetWorld()->OverlapAnyTestByObjectType(Portal->GetComponentLocation(), GetActorQuat(), FCollisionObjectQueryParams(ECC_Pawn), Leaf);
}

#undef LOCTEXT_NAMESPACE
