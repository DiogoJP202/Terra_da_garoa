// Terra da Garoa

#include "Persistence/TDGWorldStateSubsystem.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Persistence/TDGPersistentComponent.h"
#include "Persistence/TDGSaveSubsystem.h"
#include "TerraDaGaroa.h"

bool UTDGWorldStateSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UTDGWorldStateSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	// Isto vem antes do BeginPlay dos atores. O aviso de mesmo nome do UWorld vem depois do de todos.
	InWorld.OnWorldBeginPlay.AddUObject(this, &UTDGWorldStateSubsystem::HandleEverythingBegan);
}

void UTDGWorldStateSubsystem::HandleEverythingBegan()
{
	if (UTDGSaveSubsystem* Saves = UTDGSaveSubsystem::Find(*GetWorld()))
	{
		Saves->Arrive(*GetWorld());
	}
	bReady = true;
	OnReady.Broadcast();
}

void UTDGWorldStateSubsystem::Add(UTDGPersistentComponent& Object)
{
	if (!Object.GetId().IsValid())
	{
		return;
	}
	const TWeakObjectPtr<UTDGPersistentComponent>& Known = Objects.FindOrAdd(Object.GetId(), &Object);
	if (Known.IsValid() && Known != &Object)
	{
		UE_LOG(LogTDG, Error, TEXT("%s e %s têm o mesmo ID. O segundo não entra no save. Copie e cole um deles de novo para refazer o ID."), *Known->GetOwner()->GetName(), *Object.GetOwner()->GetName());
		return;
	}
	Objects.Add(Object.GetId(), &Object);
}

void UTDGWorldStateSubsystem::Remove(UTDGPersistentComponent& Object)
{
	const TWeakObjectPtr<UTDGPersistentComponent>* Known = Objects.Find(Object.GetId());
	if (Known && *Known == &Object)
	{
		Objects.Remove(Object.GetId());
	}
}

FTDGMapState UTDGWorldStateSubsystem::Capture() const
{
	FTDGMapState State;
	for (const TPair<FGuid, TWeakObjectPtr<UTDGPersistentComponent>>& Each : Objects)
	{
		if (Each.Value.IsValid())
		{
			State.Objects.Add(Each.Key, Each.Value->Save());
		}
	}
	return State;
}

void UTDGWorldStateSubsystem::Apply(const FTDGMapState& State)
{
	for (const TPair<FGuid, FTDGObjectState>& Each : State.Objects)
	{
		const TWeakObjectPtr<UTDGPersistentComponent> Object = Objects.FindRef(Each.Key);
		if (Object.IsValid())
		{
			Object->Load(Each.Value);
		}
		else
		{
			UE_LOG(LogTDG, Warning, TEXT("O save cita o objeto %s, que não existe mais neste mapa."), *Each.Key.ToString());
		}
	}
}

bool UTDGWorldStateSubsystem::IsSavingBlocked(FText& OutMessage) const
{
	for (const TPair<TWeakObjectPtr<const UObject>, FText>& Each : Blockers)
	{
		if (Each.Key.IsValid())
		{
			OutMessage = Each.Value;
			return true;
		}
	}
	return false;
}
