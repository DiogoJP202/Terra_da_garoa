// Terra da Garoa

#include "Enemy/TDGEvidence.h"

#include "Enemy/TDGEnemyProfile.h"
#include "Sound/TDGRoomVolume.h"

void FTDGEnemyMemory::Reset(const UTDGEnemyProfile& InProfile)
{
	Profile = &InProfile;
	Evidences.Reset();
	Habits.Reset();
	SettledSources.Reset();
}

TOptional<FTDGEvidence> FTDGEnemyMemory::Remember(const FTDGHeardNoise& Heard, double Now)
{
	if (SettledSources.Contains(Heard.OriginId))
	{
		return {};
	}

	// O mais novo fica sempre no fim, então o mesmo ruído sai do lugar antigo.
	Evidences.RemoveAll([this, &Heard, Now](const FTDGEvidence& Old)
	{
		return Old.Heard.OriginId == Heard.OriginId || GetStrength(Old, Now) < Profile->ForgetBelow;
	});
	if (Evidences.Num() >= Profile->MaxMemories)
	{
		int32 Weakest = 0;
		for (int32 Index = 1; Index < Evidences.Num(); ++Index)
		{
			if (GetStrength(Evidences[Index], Now) < GetStrength(Evidences[Weakest], Now))
			{
				Weakest = Index;
			}
		}
		Evidences.RemoveAt(Weakest);
	}

	FTDGEvidence& Evidence = Evidences.AddDefaulted_GetRef();
	Evidence.Heard = Heard;
	Evidence.Strength = Heard.Sum.GetMargin() * GetNovelty(Heard.Kind, Heard.Room.Get(), Now);
	Evidence.Time = Now;
	return Evidence;
}

float FTDGEnemyMemory::GetStrength(const FTDGEvidence& Evidence, double Now) const
{
	return TDGEvidenceRules::StrengthAt(Evidence.Strength, static_cast<float>(Now - Evidence.Time), Profile->HalfLifeSeconds);
}

float FTDGEnemyMemory::GetNote(const FTDGEvidence& Evidence, const FVector& From, double Now) const
{
	const float Meters = static_cast<float>(FVector::Dist2D(From, Evidence.Heard.Place) / 100.0);
	return TDGEvidenceRules::Note(GetStrength(Evidence, Now), Profile->HuntAbove, Meters);
}

TOptional<FTDGEvidence> FTDGEnemyMemory::FindBest(const FVector& From, double Now, double After) const
{
	TOptional<FTDGEvidence> Best;
	float BestNote = 0.f;
	for (const FTDGEvidence& Evidence : Evidences)
	{
		const float Note = GetNote(Evidence, From, Now);
		if (Evidence.Time > After && Note > BestNote && GetStrength(Evidence, Now) > Profile->InvestigateAbove)
		{
			Best = Evidence;
			BestNote = Note;
		}
	}
	return Best;
}

void FTDGEnemyMemory::Settle(const FTDGEvidence& Searched, double Now)
{
	const FTDGHeardNoise& Place = Searched.Heard;

	// De outro cômodo ela só sabia a porta, então procurou no cômodo todo.
	const bool bWholeRoom = Place.Sum.Via.IsValid();
	Evidences.RemoveAll([&](const FTDGEvidence& Old)
	{
		return Old.Time <= Searched.Time && Old.Heard.Room == Place.Room && (bWholeRoom || FVector::Dist2D(Old.Heard.Place, Place.Place) <= Profile->SearchRadius);
	});
	if (Place.bContinuous)
	{
		SettledSources.AddUnique(Place.OriginId);
	}
	if (Searched.bTouch || !TDGEvidenceRules::CanGetUsedTo(Place.Kind))
	{
		return;
	}

	const float Novelty = GetNovelty(Place.Kind, Place.Room.Get(), Now);
	FHabit* Habit = Habits.FindByPredicate([&Place](const FHabit& Other) { return Other.Kind == Place.Kind && Other.Room == Place.Room; });
	if (!Habit)
	{
		Habit = &Habits.AddDefaulted_GetRef();
		Habit->Kind = Place.Kind;
		Habit->Room = Place.Room;
	}
	Habit->Novelty = TDGEvidenceRules::NoveltyAfterMiss(Novelty, Profile->NoveltyFactor, Profile->NoveltyFloor);
	Habit->Time = Now;
}

float FTDGEnemyMemory::GetNovelty(ETDGNoiseKind Kind, const ATDGRoomVolume* Room, double Now) const
{
	const FHabit* Habit = Habits.FindByPredicate([Kind, Room](const FHabit& Other) { return Other.Kind == Kind && Other.Room == Room; });
	return Habit ? TDGEvidenceRules::NoveltyAt(Habit->Novelty, static_cast<float>(Now - Habit->Time), Profile->NoveltyFloor, Profile->NoveltyRecoverySeconds) : 1.f;
}
