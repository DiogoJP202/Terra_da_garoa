// Terra da Garoa

#include "Sound/TDGSoundSubsystem.h"

#include "ProfilingDebugging/CsvProfiler.h"
#include "Sound/TDGNoiseConfig.h"
#include "Sound/TDGPortalComponent.h"
#include "Sound/TDGRoomVolume.h"
#include "Sound/TDGSoundPath.h"

namespace
{
	/** Até esta distância da parede, um ponto conta nos dois cômodos. Só cabe um corpo tão perto dela em um vão. */
	constexpr double DoorwayDepth = 15.0;

	/** Do centro de uma abertura até a borda, nas mais largas. */
	constexpr double DoorwayWidth = 75.0;

	/** Distância da abertura em que se procura o cômodo de cada lado. */
	constexpr double SideDistance = 50.0;

	/** Da divisa de um cômodo até o centro de quem está encostado na parede. */
	constexpr double WallDistance = 45.0;

	/** Caminho atribuído a um som que não tem por onde chegar, em metros. */
	constexpr float NoPath = 10000.f;
}

void UTDGSoundSubsystem::AddRoom(ATDGRoomVolume& Room)
{
	Rooms.AddUnique(&Room);
}

void UTDGSoundSubsystem::RemoveRoom(ATDGRoomVolume& Room)
{
	Rooms.Remove(&Room);
}

void UTDGSoundSubsystem::AddPortal(UTDGPortalComponent& Portal)
{
	Portals.AddUnique(&Portal);
}

void UTDGSoundSubsystem::RemovePortal(UTDGPortalComponent& Portal)
{
	Portals.Remove(&Portal);
}

const UTDGNoiseConfig& UTDGSoundSubsystem::GetConfig() const
{
	return Config ? *Config : *GetDefault<UTDGNoiseConfig>();
}

FTDGNoise UTDGSoundSubsystem::Create(ETDGNoiseKind Kind, const FVector& Location, const AActor* Emitter, int32 OriginId)
{
	const FTDGNoiseEntry* Entry = GetConfig().Find(Kind);

	FTDGNoise Noise;
	Noise.Kind = Kind;
	Noise.Location = Location;
	Noise.Reach = Entry ? Entry->Reach : 0.f;
	Noise.EmitterId = Emitter ? Emitter->GetUniqueID() : 0;
	Noise.OriginId = OriginId != 0 ? OriginId : ++LastOriginId;
	return Noise;
}

void UTDGSoundSubsystem::Announce(const FTDGNoise& Noise)
{
	CSV_SCOPED_TIMING_STAT_EXCLUSIVE(TDGSound);

	OnNoise.Broadcast(Noise);
	for (const TWeakInterfacePtr<ITDGNoiseListener>& Listener : TArray(Listeners)) // Cópia: ouvir pode mudar a lista.
	{
		if (Listener.IsValid())
		{
			Judge(*Listener.Get(), Noise);
		}
	}
}

int32 UTDGSoundSubsystem::MakeNoise(ETDGNoiseKind Kind, const FVector& Location, const AActor* Emitter, int32 OriginId)
{
	const FTDGNoise Noise = Create(Kind, Location, Emitter, OriginId);
	Announce(Noise);
	return Noise.OriginId;
}

int32 UTDGSoundSubsystem::StartSource(ETDGNoiseKind Kind, const FVector& Location, const AActor* Emitter)
{
	FTDGNoise Source = Create(Kind, Location, Emitter);
	Source.bContinuous = true;
	Sources.Add(Source);
	Announce(Source);
	return Source.OriginId;
}

int32 UTDGSoundSubsystem::StartOutdoors(ETDGNoiseKind Kind)
{
	FTDGNoise Source = Create(Kind, FVector::ZeroVector, nullptr);
	Source.bContinuous = true;
	Source.bOutdoors = true;
	Sources.Add(Source);
	return Source.OriginId;
}

void UTDGSoundSubsystem::StopSource(int32 OriginId)
{
	Sources.RemoveAll([OriginId](const FTDGNoise& Source) { return Source.OriginId == OriginId; });
}

void UTDGSoundSubsystem::ListenToSources(ITDGNoiseListener& Listener)
{
	for (const FTDGNoise& Source : TArray(Sources))
	{
		if (!Source.bOutdoors)
		{
			Judge(Listener, Source);
		}
	}
}

void UTDGSoundSubsystem::Judge(ITDGNoiseListener& Listener, const FTDGNoise& Noise)
{
	const AActor* Ear = Listener.GetEar();
	if (!Ear || Ear->GetUniqueID() == Noise.EmitterId)
	{
		return;
	}

	const FTDGSoundSum Sum = Measure(Noise, Ear->GetActorLocation(), Listener.GetHearing());
	OnJudged.Broadcast(Noise, Sum);

	const float Margin = Sum.GetMargin();
	if (Margin <= 0.f)
	{
		return;
	}

	FTDGHeardNoise Heard;
	Heard.Kind = Margin >= TDGSoundRules::MarginToRecognize ? Noise.Kind : ETDGNoiseKind::Unknown;
	Heard.OriginId = Noise.OriginId;
	Heard.bContinuous = Noise.bContinuous;
	Heard.Sum = Sum;
	if (const UTDGPortalComponent* Via = Sum.Via.Get())
	{
		Heard.Place = Via->GetComponentLocation();
		Heard.Room = Sum.ViaRoom;
	}
	else
	{
		Heard.Uncertainty = TDGSoundRules::PlaceError(Margin);
		Heard.Room = GetRoomAt(Noise.Location);

		// A raiz espalha os pontos por igual no círculo. Sem ela, a maioria cairia perto do centro.
		const double Distance = Heard.Uncertainty * 100.0 * FMath::Sqrt(Random.FRand());
		const FVector Error = FRotator(0.0, Random.FRandRange(0.f, 360.f), 0.0).Vector() * Distance;
		Heard.Place = Noise.Location + Error;
		if (Heard.Room.IsValid())
		{
			// Ela sabe que foi alguém dentro do cômodo. Rente à parede, o chão livre mais próximo poderia ser o do outro lado.
			Heard.Place = Heard.Room->GetBounds().ExpandBy(FVector(-WallDistance, -WallDistance, 0.0)).GetClosestPointTo(Heard.Place);
		}
	}
	Listener.HearNoise(Heard);
}

FTDGSoundSum UTDGSoundSubsystem::Measure(const FTDGNoise& Noise, const FVector& Ear, float Hearing) const
{
	FTDGSoundSum Sum;
	Sum.Reach = Noise.Reach;
	Sum.Hearing = Hearing;
	Sum.Background = GetBackground(Ear, Noise.OriginId);
	if (const TOptional<FTDGSoundPath> Path = FindPath(Noise, Ear))
	{
		Sum.Path = Path->Length;
		Sum.Barriers = Path->Barriers;
		if (Path->LastOpening != INDEX_NONE)
		{
			Sum.Via = Portals[Path->LastOpening];
			Sum.ViaRoom = Rooms[Path->LastRoom];
		}
		else if (const UTDGPortalComponent* Doorway = Noise.bOutdoors ? nullptr : FindDoorway(Noise.Location))
		{
			// Foi na própria porta. Quem ouve pensa no outro lado: alguém veio de lá ou saiu por ela.
			const TPair<const ATDGRoomVolume*, const ATDGRoomVolume*> Sides = GetRoomsOf(*Doorway);
			Sum.Via = Doorway;
			Sum.ViaRoom = Sides.Key == GetRoomAt(Ear) ? Sides.Value : Sides.Key;
		}
	}
	else
	{
		Sum.Path = NoPath;
	}
	return Sum;
}

float UTDGSoundSubsystem::GetBackground(const FVector& Location, int32 IgnoredOriginId) const
{
	float Loudest = 0.f;
	for (const FTDGNoise& Source : Sources)
	{
		const TOptional<FTDGSoundPath> Path = Source.OriginId != IgnoredOriginId ? FindPath(Source, Location) : TOptional<FTDGSoundPath>();
		if (Path)
		{
			Loudest = FMath::Max(Loudest, Source.Reach - Path->GetCost());
		}
	}
	return Loudest;
}

TOptional<FTDGSoundPath> UTDGSoundSubsystem::FindPath(const FTDGNoise& Noise, const FVector& To) const
{
	if (Rooms.IsEmpty())
	{
		FTDGSoundPath Straight; // Mapa sem cômodos marcados: é tudo rua, e vale a linha reta.
		Straight.Length = Noise.bOutdoors ? 0.f : static_cast<float>(FVector::Dist(Noise.Location, To) / 100.0);
		return Straight;
	}
	if (Noise.bOutdoors)
	{
		TArray<int32> Outdoors;
		for (int32 Index = 0; Index < Rooms.Num(); ++Index)
		{
			if (Rooms[Index].IsValid() && Rooms[Index]->IsOutdoors())
			{
				Outdoors.Add(Index);
			}
		}
		return TDGSoundPath::FindFromOutdoors(GetOpenings(), Outdoors, FindRooms(To));
	}
	return TDGSoundPath::Find(GetOpenings(), FindRooms(Noise.Location), Noise.Location, FindRooms(To), To);
}

const UTDGPortalComponent* UTDGSoundSubsystem::FindDoorway(const FVector& Location) const
{
	for (const UTDGPortalComponent* Portal : GetPortals())
	{
		// Um telefone tocando não é um vão. Sem isto, o toque pareceria vir de quem ligou.
		const FVector Offset = Location - Portal->GetComponentLocation();
		if (!Portal->IsHandset() && FMath::Abs(Offset | Portal->GetForwardVector()) <= DoorwayDepth && Offset.Size2D() <= DoorwayWidth)
		{
			return Portal;
		}
	}
	return nullptr;
}

TArray<int32> UTDGSoundSubsystem::FindRooms(const FVector& Location) const
{
	TArray<int32> Found;
	for (int32 Index = 0; Index < Rooms.Num(); ++Index)
	{
		if (Rooms[Index].IsValid() && Rooms[Index]->GetBounds().ComputeSquaredDistanceToPoint(Location) <= FMath::Square(DoorwayDepth))
		{
			Found.Add(Index);
		}
	}
	if (Found.IsEmpty())
	{
		Found.Add(FindNearestRoom(Location));
	}
	return Found;
}

int32 UTDGSoundSubsystem::FindNearestRoom(const FVector& Location) const
{
	int32 Nearest = INDEX_NONE;
	double NearestDistance = TNumericLimits<double>::Max();
	for (int32 Index = 0; Index < Rooms.Num(); ++Index)
	{
		const double Distance = Rooms[Index].IsValid() ? Rooms[Index]->GetBounds().ComputeSquaredDistanceToPoint(Location) : NearestDistance;
		if (Distance < NearestDistance)
		{
			Nearest = Index;
			NearestDistance = Distance;
		}
	}
	return Nearest;
}

TArray<FTDGOpening> UTDGSoundSubsystem::GetOpenings() const
{
	TArray<FTDGOpening> Openings;
	Openings.Reserve(Portals.Num());
	for (const TWeakObjectPtr<const UTDGPortalComponent>& Portal : Portals)
	{
		// Uma abertura inválida ocupa a posição dela, para os índices continuarem iguais aos de Portals.
		FTDGOpening& Opening = Openings.AddDefaulted_GetRef();
		if (Portal.IsValid() && Portal->IsHandset())
		{
			// Cada fone é a saída do outro. Assim, quem ouve sempre encontra o que está no próprio cômodo.
			if (const UTDGPortalComponent* FarEnd = Portal->GetFarEnd())
			{
				Opening.Location = FarEnd->GetComponentLocation();
				Opening.Exit = Portal->GetComponentLocation();
				Opening.RoomA = FindNearestRoom(Opening.Location);
				Opening.RoomB = FindNearestRoom(*Opening.Exit);
				Opening.Loss = Portal->GetLoss();
			}
		}
		else if (Portal.IsValid())
		{
			const FVector Side = Portal->GetForwardVector() * SideDistance;
			Opening.Location = Portal->GetComponentLocation();
			Opening.RoomA = FindNearestRoom(Opening.Location - Side);
			Opening.RoomB = FindNearestRoom(Opening.Location + Side);
			Opening.Loss = Portal->GetLoss();
		}
	}
	return Openings;
}

const ATDGRoomVolume* UTDGSoundSubsystem::GetRoomAt(const FVector& Location) const
{
	const int32 Room = FindNearestRoom(Location);
	return Room != INDEX_NONE ? Rooms[Room].Get() : nullptr;
}

TPair<const ATDGRoomVolume*, const ATDGRoomVolume*> UTDGSoundSubsystem::GetRoomsOf(const UTDGPortalComponent& Portal) const
{
	const FVector Side = Portal.GetForwardVector() * SideDistance;
	return { GetRoomAt(Portal.GetComponentLocation() - Side), GetRoomAt(Portal.GetComponentLocation() + Side) };
}

TArray<const ATDGRoomVolume*> UTDGSoundSubsystem::GetNeighbors(const ATDGRoomVolume& Room) const
{
	TArray<const ATDGRoomVolume*> Neighbors;
	for (const UTDGPortalComponent* Portal : GetPortals())
	{
		const TPair<const ATDGRoomVolume*, const ATDGRoomVolume*> Sides = GetRoomsOf(*Portal);
		if (Portal->IsWalkable() && (Sides.Key == &Room || Sides.Value == &Room))
		{
			Neighbors.AddUnique(Sides.Key == &Room ? Sides.Value : Sides.Key);
		}
	}
	return Neighbors;
}

TArray<const ATDGRoomVolume*> UTDGSoundSubsystem::GetRooms() const
{
	TArray<const ATDGRoomVolume*> Valid;
	for (const TWeakObjectPtr<const ATDGRoomVolume>& Room : Rooms)
	{
		if (Room.IsValid())
		{
			Valid.Add(Room.Get());
		}
	}
	return Valid;
}

TArray<const UTDGPortalComponent*> UTDGSoundSubsystem::GetPortals() const
{
	TArray<const UTDGPortalComponent*> Valid;
	for (const TWeakObjectPtr<const UTDGPortalComponent>& Portal : Portals)
	{
		if (Portal.IsValid())
		{
			Valid.Add(Portal.Get());
		}
	}
	return Valid;
}
