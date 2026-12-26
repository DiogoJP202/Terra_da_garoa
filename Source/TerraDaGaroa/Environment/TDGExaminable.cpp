// Terra da Garoa

#include "Environment/TDGExaminable.h"

#include "Components/StaticMeshComponent.h"
#include "Inspection/TDGObjectDefinition.h"

#define LOCTEXT_NAMESPACE "TDGEnvironment"

void ATDGExaminable::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (Object && Object->Mesh)
	{
		Mesh->SetStaticMesh(Object->Mesh);
	}
}

FText ATDGExaminable::GetInteractionText() const
{
	return FText::Format(LOCTEXT("Examine", "Examinar: {0}"), Object ? Object->DisplayName : FText::GetEmpty());
}

FTDGInteractionResult ATDGExaminable::HandleInteraction(AActor*)
{
	return FTDGInteractionResult::Done(FText::GetEmpty(), Object);
}

#undef LOCTEXT_NAMESPACE
