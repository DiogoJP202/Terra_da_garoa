// Terra da Garoa

#include "Persistence/TDGPersistentComponent.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Persistence/TDGWorldStateSubsystem.h"

void UTDGPersistentComponent::OnComponentCreated()
{
	Super::OnComponentCreated();

	// Também é chamado ao abrir um mapa. Quem já tem ID fica com ele.
	const UWorld* World = GetWorld();
	if (!Id.IsValid() && World && World->WorldType == EWorldType::Editor)
	{
		Id = FGuid::NewGuid();
	}
}

void UTDGPersistentComponent::PostDuplicate(bool bDuplicateForPIE)
{
	Super::PostDuplicate(bDuplicateForPIE);
	if (!bDuplicateForPIE)
	{
		Id = FGuid::NewGuid();
	}
}

#if WITH_EDITOR
void UTDGPersistentComponent::PostEditImport()
{
	// É assim que a Unreal avisa um componente de que ele é a cópia de outro, colada ou arrastada com Alt.
	Super::PostEditImport();
	Id = FGuid::NewGuid();
}
#endif

void UTDGPersistentComponent::BeginPlay()
{
	Super::BeginPlay();
	GetWorld()->GetSubsystem<UTDGWorldStateSubsystem>()->Add(*this);
}

void UTDGPersistentComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorld()->GetSubsystem<UTDGWorldStateSubsystem>()->Remove(*this);
	Super::EndPlay(EndPlayReason);
}

TArray<ITDGPersistent*> UTDGPersistentComponent::FindParts() const
{
	TArray<ITDGPersistent*> Parts;
	if (ITDGPersistent* Owner = Cast<ITDGPersistent>(GetOwner()))
	{
		Parts.Add(Owner);
	}
	for (UActorComponent* Component : GetOwner()->GetComponents())
	{
		if (ITDGPersistent* Part = Cast<ITDGPersistent>(Component))
		{
			Parts.Add(Part);
		}
	}
	return Parts;
}

FTDGObjectState UTDGPersistentComponent::Save() const
{
	FTDGObjectState State;
	for (const ITDGPersistent* Part : FindParts())
	{
		Part->SaveState(State);
	}
	return State;
}

void UTDGPersistentComponent::Load(const FTDGObjectState& State)
{
	for (ITDGPersistent* Part : FindParts())
	{
		Part->LoadState(State);
	}
}
