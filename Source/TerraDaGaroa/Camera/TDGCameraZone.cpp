// Terra da Garoa

#include "Camera/TDGCameraZone.h"

#include "Camera/CameraActor.h"
#include "Camera/TDGCameraDirectorComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "TerraDaGaroa.h"

ATDGCameraZone::ATDGCameraZone()
{
	const auto CreateBox = [this](const TCHAR* Name)
	{
		UBoxComponent* Box = CreateDefaultSubobject<UBoxComponent>(Name);
		Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Box->SetCollisionResponseToAllChannels(ECR_Ignore);
		Box->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
		return Box;
	};

	EntryBox = CreateBox(TEXT("EntryBox"));
	SetRootComponent(EntryBox);
	EntryBox->ShapeColor = FColor::Green;

	ExitBox = CreateBox(TEXT("ExitBox"));
	ExitBox->SetupAttachment(EntryBox);
	ExitBox->ShapeColor = FColor::Orange;

	UpdateBoxes();
}

void ATDGCameraZone::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UpdateBoxes();
}

void ATDGCameraZone::Setup(ACameraActor* InCamera, const FVector& InExtent, int32 InPriority)
{
	Camera = InCamera;
	Extent = InExtent;
	Priority = InPriority;
	UpdateBoxes();
}

void ATDGCameraZone::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	// Não pode ser no BeginPlay: a ordem entre atores não é garantida, e o jogador
	// que nasce dentro da zona poderia tocar a caixa antes de alguém escutar.
	if (!GetWorld()->IsGameWorld())
	{
		return;
	}
	if (!Camera)
	{
		UE_LOG(LogTDG, Error, TEXT("A zona de câmera %s não tem câmera associada e será ignorada."), *GetName());
		return;
	}

	EntryBox->OnComponentBeginOverlap.AddDynamic(this, &ATDGCameraZone::OnEntryBegin);
	ExitBox->OnComponentEndOverlap.AddDynamic(this, &ATDGCameraZone::OnExitEnd);
}

bool ATDGCameraZone::IsInsideEntry(const APawn& Pawn) const
{
	return Camera && EntryBox->IsOverlappingComponent(Cast<UPrimitiveComponent>(Pawn.GetRootComponent()));
}

FBox ATDGCameraZone::GetExitBounds() const
{
	const FVector Half = Extent + FVector(ExitMargin);
	return FBox(-Half, Half).TransformBy(GetActorTransform());
}

void ATDGCameraZone::OnEntryBegin(UPrimitiveComponent*, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32, bool, const FHitResult&)
{
	if (UTDGCameraDirectorComponent* Director = FindDirector(OtherActor, OtherComp))
	{
		Director->EnterZone(this);
	}
}

void ATDGCameraZone::OnExitEnd(UPrimitiveComponent*, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32)
{
	if (UTDGCameraDirectorComponent* Director = FindDirector(OtherActor, OtherComp))
	{
		Director->ExitZone(this);
	}
}

UTDGCameraDirectorComponent* ATDGCameraZone::FindDirector(const AActor* Actor, const UPrimitiveComponent* TouchingComponent)
{
	const APawn* Pawn = Cast<APawn>(Actor);

	// Só o corpo conta. A esfera de interação do personagem é maior que ele e
	// dispararia a zona antes da hora.
	if (!Pawn || TouchingComponent != Pawn->GetRootComponent() || !Pawn->GetController())
	{
		return nullptr;
	}
	return Pawn->GetController()->FindComponentByClass<UTDGCameraDirectorComponent>();
}

void ATDGCameraZone::UpdateBoxes()
{
	EntryBox->SetBoxExtent(Extent);
	ExitBox->SetBoxExtent(Extent + FVector(ExitMargin));
}
