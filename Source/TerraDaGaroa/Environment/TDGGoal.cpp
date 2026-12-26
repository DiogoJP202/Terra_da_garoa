// Terra da Garoa

#include "Environment/TDGGoal.h"

#include "Components/BoxComponent.h"
#include "Documents/TDGDocumentsComponent.h"

ATDGGoal::ATDGGoal()
{
	Area = CreateDefaultSubobject<UBoxComponent>(TEXT("Area"));
	SetRootComponent(Area);
	Area->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Area->SetCollisionResponseToAllChannels(ECR_Ignore);
	Area->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
}

void ATDGGoal::Setup(const UTDGDocumentDefinition& InDocument, const FVector& Extent)
{
	Document = &InDocument;
	Area->SetBoxExtent(Extent);
}

void ATDGGoal::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	Area->OnComponentBeginOverlap.AddDynamic(this, &ATDGGoal::HandleArrival);
}

bool ATDGGoal::IsCarriedBy(const AActor& Player) const
{
	const UTDGDocumentsComponent* Documents = Player.FindComponentByClass<UTDGDocumentsComponent>();
	return Document && Documents && Documents->Has(Document);
}

const FText& ATDGGoal::GetObjective(const AActor& Player) const
{
	return IsCarriedBy(Player) ? ReturnObjective : SearchObjective;
}

void ATDGGoal::HandleArrival(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent* OtherComponent, int32, bool, const FHitResult&)
{
	// Só o corpo conta. A esfera de interação do personagem chega antes dele.
	if (Other && OtherComponent == Other->GetRootComponent() && IsCarriedBy(*Other))
	{
		OnReached.Broadcast();
	}
}
