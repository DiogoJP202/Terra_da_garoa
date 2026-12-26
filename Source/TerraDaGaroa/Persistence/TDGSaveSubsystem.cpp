// Terra da Garoa

#include "Persistence/TDGSaveSubsystem.h"

#include "Components/CapsuleComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerStart.h"
#include "HAL/PlatformProcess.h"
#include "Health/TDGHealthComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Persistence/TDGSaveGame.h"
#include "Persistence/TDGWorldStateSubsystem.h"
#include "TerraDaGaroa.h"

#define LOCTEXT_NAMESPACE "TDGSave"

namespace
{
	/** Até onde o chão pode estar do ponto de volta. */
	constexpr double ReturnFloorTolerance = 30.0;

	/** Folga da cápsula com as paredes e o chão. */
	constexpr float Clearance = 3.f;

	/** Os pés ficam na base da cápsula, e a posição de um ator é o centro. */
	FVector StandOn(const APawn& Body, const FVector& Floor)
	{
		return Floor + FVector(0.0, 0.0, Body.GetSimpleCollisionHalfHeight() + 2.0);
	}
}

UTDGSaveSubsystem* UTDGSaveSubsystem::Find(const UWorld& World)
{
	const UGameInstance* Game = World.GetGameInstance();
	return Game ? Game->GetSubsystem<UTDGSaveSubsystem>() : nullptr;
}

void UTDGSaveSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	FParse::Value(FCommandLine::Get(), TEXT("TDGSave="), FileName);
}

FString UTDGSaveSubsystem::GetFileName() const
{
	if (!FileName.IsEmpty())
	{
		return FileName;
	}
	// Com o número do processo, porque vários rodam os testes ao mesmo tempo.
	return GIsAutomationTesting ? FString::Printf(TEXT("Automation%u"), FPlatformProcess::GetCurrentProcessId()) : TEXT("TerraDaGaroa");
}

FString UTDGSaveSubsystem::GetMapName(const UWorld& World)
{
	// Ao jogar dentro do editor, a Unreal põe um prefixo no nome do mapa.
	return UWorld::RemovePIEPrefix(World.GetOutermost()->GetName());
}

bool UTDGSaveSubsystem::IsSafePlace(const UWorld& World, const APawn& Body, const FVector& Floor)
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(TDGSafePlace), false, &Body);
	const float Radius = Body.GetSimpleCollisionRadius();
	const float HalfHeight = Body.GetSimpleCollisionHalfHeight();
	const FVector Center = Floor + FVector(0.0, 0.0, HalfHeight + Clearance);
	FHitResult Ground;
	return !World.OverlapBlockingTestByChannel(Center, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(Radius, HalfHeight - Clearance), Params)
		&& World.LineTraceSingleByChannel(Ground, Center, Floor - FVector(0.0, 0.0, ReturnFloorTolerance), ECC_Pawn, Params);
}

UTDGSaveGame* UTDGSaveSubsystem::Capture(const UWorld& World, const APawn& Body) const
{
	UTDGSaveGame* Save = NewObject<UTDGSaveGame>();
	Save->Map = GetMapName(World);
	Save->FirstMap = HasStarted() ? FirstMap : Save->Map;
	Save->When = FDateTime::Now();
	Save->Player.Take(Body);
	Save->Progress = Progress;
	Save->Maps = Visited;
	Save->Maps.Add(Save->Map, World.GetSubsystem<UTDGWorldStateSubsystem>()->Capture());
	return Save;
}

bool UTDGSaveSubsystem::SaveAt(FName Checkpoint, const FTransform& ReturnPoint, FText& OutWhyNot)
{
	const UWorld& World = *GetGameInstance()->GetWorld();
	const APawn* Body = UGameplayStatics::GetPlayerPawn(&World, 0);
	const UTDGHealthComponent* Health = Body ? Body->FindComponentByClass<UTDGHealthComponent>() : nullptr;
	OutWhyNot = FText::GetEmpty();
	if (!Body || bLeaving || (Health && Health->IsIncapacitated()))
	{
		return false;
	}
	if (World.GetSubsystem<UTDGWorldStateSubsystem>()->IsSavingBlocked(OutWhyNot))
	{
		return false;
	}
	if (!IsSafePlace(World, *Body, ReturnPoint.GetLocation()))
	{
		UE_LOG(LogTDG, Warning, TEXT("Não há onde ficar de pé no ponto de volta de %s."), *Checkpoint.ToString());
		OutWhyNot = LOCTEXT("NoRoom", "Há alguma coisa no caminho.");
		return false;
	}

	UTDGSaveGame* Save = Capture(World, *Body);
	Save->Checkpoint = Checkpoint;
	Save->Location = ReturnPoint.GetLocation();
	Save->Yaw = ReturnPoint.Rotator().Yaw;
	if (!TDGSaveFile::Write(GetFileName(), *Save))
	{
		OutWhyNot = LOCTEXT("WriteFailed", "Não foi possível gravar. O registro anterior continua valendo.");
		return false;
	}
	Record = Save;
	return true;
}

TDGSaveFile::FFound UTDGSaveSubsystem::FindSave() const
{
	TDGSaveFile::FFound Found = TDGSaveFile::Read(GetFileName());
	if (Found.Save && !FPackageName::DoesPackageExist(Found.Save->Map))
	{
		Found.Status = ETDGSaveStatus::MapMissing;
		Found.Save = nullptr;
	}
	return Found;
}

bool UTDGSaveSubsystem::Continue()
{
	const TDGSaveFile::FFound Found = FindSave();
	if (!Found.Save)
	{
		return false;
	}
	Record = Found.Save;
	FirstMap = FPackageName::DoesPackageExist(Record->FirstMap) ? Record->FirstMap : Record->Map;
	Load(*Record);
	return true;
}

void UTDGSaveSubsystem::StartHere()
{
	Forget();
	FirstMap = GetMapName(*GetGameInstance()->GetWorld());
}

void UTDGSaveSubsystem::Forget()
{
	Record = nullptr;
	Visited.Reset();
	Progress.Reset();
	FirstMap.Reset();
}

void UTDGSaveSubsystem::StartOver()
{
	const FString Map = HasStarted() ? FirstMap : GetMapName(*GetGameInstance()->GetWorld());
	Forget();
	FirstMap = Map;
	Open(Map);
}

void UTDGSaveSubsystem::ReturnToTitle()
{
	StartOver();
	FirstMap.Reset();
}

void UTDGSaveSubsystem::ReturnToRecord()
{
	if (Record)
	{
		Load(*Record);
	}
	else
	{
		StartOver();
	}
}

void UTDGSaveSubsystem::Travel(const FString& Map, FName InEntrance)
{
	const UWorld& World = *GetGameInstance()->GetWorld();
	const APawn* Body = UGameplayStatics::GetPlayerPawn(&World, 0);
	if (bLeaving || !Body || !FPackageName::DoesPackageExist(Map))
	{
		UE_LOG(LogTDG, Error, TEXT("Não dá para viajar para o mapa %s."), *Map);
		return;
	}
	if (!HasStarted())
	{
		FirstMap = GetMapName(World);
	}
	Arriving = Capture(World, *Body);
	Arriving->Map = Map;
	Entrance = InEntrance;
	Open(Map);
}

void UTDGSaveSubsystem::Load(UTDGSaveGame& Save)
{
	Arriving = &Save;
	Entrance = NAME_None;
	Open(Save.Map);
}

void UTDGSaveSubsystem::Open(const FString& Map)
{
	bLeaving = true;
	UGameplayStatics::OpenLevel(GetGameInstance()->GetWorld(), FName(Map));
}

void UTDGSaveSubsystem::Arrive(UWorld& World)
{
	bLeaving = false;
	const UTDGSaveGame* Save = Arriving;
	Arriving = nullptr;
	APawn* Body = UGameplayStatics::GetPlayerPawn(&World, 0);
	if (!Save || Save->Map != GetMapName(World) || !Body)
	{
		return; // Um mapa aberto direto, sem passar por aqui, começa como nasceu.
	}

	Progress = Save->Progress;
	Visited = Save->Maps;
	if (const FTDGMapState* State = Visited.Find(Save->Map))
	{
		World.GetSubsystem<UTDGWorldStateSubsystem>()->Apply(*State);
	}

	FVector Floor = Save->Location;
	FRotator Facing(0.0, Save->Yaw, 0.0);
	if (!Entrance.IsNone())
	{
		Floor = Body->GetActorLocation() - FVector(0.0, 0.0, Body->GetSimpleCollisionHalfHeight());
		Facing = Body->GetActorRotation();
		for (TActorIterator<APlayerStart> It(&World); It; ++It)
		{
			if (It->PlayerStartTag == Entrance)
			{
				Floor = It->GetActorLocation() - FVector(0.0, 0.0, It->GetSimpleCollisionHalfHeight());
				Facing = FRotator(0.0, It->GetActorRotation().Yaw, 0.0);
			}
		}
	}
	Body->SetActorLocationAndRotation(StandOn(*Body, Floor), Facing, false, nullptr, ETeleportType::ResetPhysics);
	if (AController* Controller = Body->GetController())
	{
		Controller->SetControlRotation(Facing);
	}
	Save->Player.Give(*Body);
}

#undef LOCTEXT_NAMESPACE
