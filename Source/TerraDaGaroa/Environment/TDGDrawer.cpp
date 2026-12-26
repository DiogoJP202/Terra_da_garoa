// Terra da Garoa

#include "Environment/TDGDrawer.h"

#include "Algo/AllOf.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Environment/TDGLockComponent.h"
#include "Interaction/TDGInteractionChannel.h"
#include "Persistence/TDGPersistentComponent.h"
#include "Puzzles/TDGPuzzleComponent.h"
#include "Sound/TDGSoundSubsystem.h"

#define LOCTEXT_NAMESPACE "TDGEnvironment"

ATDGDrawer::ATDGDrawer()
{
	// O Tick só fica ligado enquanto ela corre.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	InteractionText = LOCTEXT("OpenDrawer", "Abrir gaveta");
	CloseText = LOCTEXT("CloseDrawer", "Fechar gaveta");
	PuzzleText = LOCTEXT("TryPadlock", "Mexer no cadeado");

	Cabinet = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Cabinet"));
	Cabinet->SetupAttachment(GetRootComponent());
	Clearance = CreateDefaultSubobject<UBoxComponent>(TEXT("Clearance"));
	Clearance->SetupAttachment(GetRootComponent());
	Clearance->SetCollisionResponseToAllChannels(ECR_Ignore);
	Clearance->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	Tray = CreateDefaultSubobject<USceneComponent>(TEXT("Tray"));
	Tray->SetupAttachment(GetRootComponent());
	Mesh->SetupAttachment(Tray);
	Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore); // Uma gaveta aberta não prende ninguém. O móvel é que segura.
	Mesh->SetCollisionResponseToChannel(TDGInteractionChannel, ECR_Ignore); // Não esconde de quem abriu o que está dentro dela.
	Mesh->SetCanEverAffectNavigation(false);
	LockMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LockMesh"));
	LockMesh->SetupAttachment(Tray);
	LockMesh->SetCollisionProfileName(TEXT("NoCollision"));

	Lock = CreateDefaultSubobject<UTDGLockComponent>(TEXT("Lock"));
	Lock->SetTexts(LOCTEXT("DrawerLocked", "A gaveta está trancada."), LOCTEXT("DrawerUnlocked", "Você destrancou a gaveta."));
	Persistent = CreateDefaultSubobject<UTDGPersistentComponent>(TEXT("Persistent"));
}

void ATDGDrawer::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (const UStaticMesh* Body = Cabinet->GetStaticMesh())
	{
		// Um corpo para a uns 12 cm do que o segura, e a cápsula dele tem 32: os 20 de diferença já estão livres.
		const FBox Shape = Body->GetBoundingBox();
		const double Room = FMath::Max(Travel - 20.0, 1.0);
		Clearance->SetRelativeLocation(FVector(Shape.Max.X + Room / 2.0, Shape.GetCenter().Y, Shape.GetCenter().Z));
		Clearance->SetBoxExtent(FVector(Room / 2.0, Shape.GetExtent().Y, Shape.GetExtent().Z));
	}
}

void ATDGDrawer::BeginPlay()
{
	Super::BeginPlay();
	for (ATDGInteractableActor* Thing : Contents)
	{
		if (Thing)
		{
			Thing->AttachToComponent(Tray, FAttachmentTransformRules::KeepWorldTransform);
		}
	}
	Lock->OnChanged.AddWeakLambda(this, [this]()
	{
		ShowState();
		if (Lock->IsFree())
		{
			OnStateChanged.Broadcast(TDGState::Unlocked);
		}
	});
	ShowState();
}

FText ATDGDrawer::GetInteractionText() const
{
	const UTDGPuzzleComponent* Puzzle = FindComponentByClass<UTDGPuzzleComponent>();
	return bOpen ? CloseText : !Lock->IsFree() && Puzzle ? PuzzleText : InteractionText;
}

bool ATDGDrawer::IsEmpty() const
{
	return Algo::AllOf(Contents, [](const ATDGInteractableActor* Thing) { return !Thing || Thing->IsRemoved(); });
}

FTDGInteractionResult ATDGDrawer::HandleInteraction(AActor* Interactor)
{
	if (!Lock->IsFree())
	{
		UTDGPuzzleComponent* Puzzle = FindComponentByClass<UTDGPuzzleComponent>();
		if (Puzzle && !Puzzle->IsSolved())
		{
			FText WhyNot;
			return Puzzle->CanTry(Interactor, WhyNot) ? FTDGInteractionResult::Done(FText::GetEmpty(), Puzzle) : FTDGInteractionResult::Refused(WhyNot);
		}
		if (!Interactor)
		{
			return FTDGInteractionResult::Refused(FText::GetEmpty());
		}
		const FTDGInteractionResult Tried = Lock->Try(*Interactor);
		if (!Lock->IsFree() || !Tried.Message.IsEmpty())
		{
			return Tried; // Recém-destrancada, ela abre no próximo toque.
		}
	}

	MovedBy = Interactor;
	Slide(!bOpen);
	return FTDGInteractionResult::Done(bOpen && IsEmpty() ? LOCTEXT("DrawerEmpty", "A gaveta está vazia.") : FText::GetEmpty());
}

TOptional<FTDGInteractionResult> ATDGDrawer::HandleItem(AActor* Interactor, FName ItemId)
{
	return Interactor ? Lock->UseItem(*Interactor, ItemId) : TOptional<FTDGInteractionResult>();
}

void ATDGDrawer::Slide(bool bInOpen)
{
	bOpen = bInOpen;
	SetActorTickEnabled(true);
	ShowState();
	GetWorld()->GetSubsystem<UTDGSoundSubsystem>()->MakeNoise(ETDGNoiseKind::Drawer, Mesh->GetComponentLocation(), MovedBy.Get());
	OnStateChanged.Broadcast(bOpen ? TDGState::Open : TDGState::Closed);
}

void ATDGDrawer::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Target = bOpen ? Travel : 0.f;
	Extension = FMath::FInterpConstantTo(Extension, Target, DeltaSeconds, Travel / FMath::Max(SlideSeconds, 0.05f));
	PlaceTray();
	if (Extension == Target)
	{
		SetActorTickEnabled(false);
		ShowState();
	}
}

void ATDGDrawer::PlaceTray()
{
	Tray->SetRelativeLocation(FVector(Extension, 0.0, 0.0));
}

void ATDGDrawer::ShowState()
{
	LockMesh->SetVisibility(!Lock->IsFree());
	for (ATDGInteractableActor* Thing : Contents)
	{
		if (Thing)
		{
			Thing->SetStored(bOpen, bOpen || Extension > 0.f); // Ninguém pega algo de uma gaveta que se fecha.
		}
	}
}

void ATDGDrawer::SaveState(FTDGObjectState& State) const
{
	State.Set(TDGState::Open, bOpen ? 1 : 0);
}

void ATDGDrawer::LoadState(const FTDGObjectState& State)
{
	bOpen = State.Get(TDGState::Open) != 0;
	SetActorTickEnabled(false);
	Extension = bOpen ? Travel : 0.f;
	ShowState();
	PlaceTray(); // Depois: é ao se mover que as coisas de dentro encostam na esfera de quem já está na frente.
}

#undef LOCTEXT_NAMESPACE
