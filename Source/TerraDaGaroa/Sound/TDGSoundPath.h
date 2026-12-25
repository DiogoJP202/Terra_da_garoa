// Terra da Garoa

#pragma once

#include "Sound/TDGSoundRules.h"

/** Uma abertura entre dois cômodos, como o som a vê. Os cômodos são números. */
struct FTDGOpening
{
	FVector Location = FVector::ZeroVector;
	int32 RoomA = INDEX_NONE;
	int32 RoomB = INDEX_NONE;

	/** Quanto ela cobra de quem passa, em metros. */
	float Loss = 0.f;

	/** Só em uma linha de telefone, em que o som sai longe de onde entrou. Ela leva de A para B, e outra traz de volta. */
	TOptional<FVector> Exit;
};

/** Por onde um som chegou. Distâncias em metros. */
struct FTDGSoundPath
{
	float Length = 0.f;
	float Barriers = 0.f;

	/** Última abertura do caminho e o cômodo de onde o som entrou nela. Vazios se foi tudo no mesmo cômodo. */
	int32 LastOpening = INDEX_NONE;
	int32 LastRoom = INDEX_NONE;

	float GetCost() const { return Length + Barriers; }
};

namespace TDGSoundPath
{
	/** Quanto o som gasta para ir de um ponto a outro dentro de um cômodo, em metros. */
	using FCostInRoom = TFunctionRef<float(int32 /*Room*/, const FVector& /*From*/, const FVector& /*To*/)>;

	/**
	 * Menor caminho do som: a soma do que ele gasta em cada cômodo com o que as aberturas
	 * cobram. É a busca de Dijkstra. Sai do ruído, avança sempre pela abertura mais barata
	 * até ali e para quando nenhuma outra pode melhorar o que já chegou.
	 *
	 * Um ponto no vão de uma porta está nos dois cômodos, por isso as pontas são listas.
	 * Vazio se não há ligação.
	 */
	inline TOptional<FTDGSoundPath> Search(TConstArrayView<FTDGOpening> Openings, TConstArrayView<int32> FromRooms, const FVector& From, TConstArrayView<int32> ToRooms, const FVector& To, FCostInRoom CostInRoom)
	{
		for (const int32 Room : FromRooms)
		{
			if (ToRooms.Contains(Room))
			{
				FTDGSoundPath Straight;
				Straight.Length = CostInRoom(Room, From, To);
				return Straight;
			}
		}

		// Um passo é "atravessou esta abertura e saiu neste cômodo".
		struct FStep
		{
			FTDGSoundPath Path;
			int32 Room = INDEX_NONE;
		};
		const auto Cheaper = [](const FStep& A, const FStep& B) { return A.Path.GetCost() < B.Path.GetCost(); };
		TArray<FStep> Next;

		const auto AddExits = [&](int32 Room, const FVector& Location, const FTDGSoundPath& SoFar)
		{
			for (int32 Index = 0; Index < Openings.Num(); ++Index)
			{
				const FTDGOpening& Opening = Openings[Index];
				const bool bFromA = Opening.RoomA == Room;
				const bool bFromB = Opening.RoomB == Room && !Opening.Exit;
				if (Index == SoFar.LastOpening || (!bFromA && !bFromB))
				{
					continue;
				}
				FStep Step;
				Step.Path.Length = SoFar.Length + CostInRoom(Room, Location, Opening.Location);
				Step.Path.Barriers = SoFar.Barriers + Opening.Loss;
				Step.Path.LastOpening = Index;
				Step.Path.LastRoom = Room;
				Step.Room = bFromA ? Opening.RoomB : Opening.RoomA;
				Next.HeapPush(Step, Cheaper);
			}
		};
		for (const int32 Room : FromRooms)
		{
			AddExits(Room, From, FTDGSoundPath());
		}

		TOptional<FTDGSoundPath> Best;
		TSet<TPair<int32, int32>> Crossed;
		while (!Next.IsEmpty())
		{
			FStep Step;
			Next.HeapPop(Step, Cheaper);
			if (Best && Step.Path.GetCost() >= Best->GetCost())
			{
				break; // Todos os que faltam são ainda mais caros.
			}

			// A primeira vez que uma abertura sai da fila já é o jeito mais barato de atravessá-la.
			bool bAlreadyCrossed = false;
			Crossed.Add({ Step.Path.LastOpening, Step.Room }, &bAlreadyCrossed);
			if (bAlreadyCrossed)
			{
				continue;
			}

			const FTDGOpening& Last = Openings[Step.Path.LastOpening];
			const FVector& Here = Last.Exit.Get(Last.Location);
			if (ToRooms.Contains(Step.Room))
			{
				Step.Path.Length += CostInRoom(Step.Room, Here, To);
				if (!Best || Step.Path.GetCost() < Best->GetCost())
				{
					Best = Step.Path;
				}
			}
			else
			{
				AddExits(Step.Room, Here, Step.Path);
			}
		}
		return Best;
	}

	/** Caminho de um ruído que aconteceu em um ponto: gasta a distância. */
	inline TOptional<FTDGSoundPath> Find(TConstArrayView<FTDGOpening> Openings, TConstArrayView<int32> FromRooms, const FVector& From, TConstArrayView<int32> ToRooms, const FVector& To)
	{
		return Search(Openings, FromRooms, From, ToRooms, To, [](int32, const FVector& A, const FVector& B) { return static_cast<float>(FVector::Dist(A, B) / 100.0); });
	}

	/** Caminho de um barulho que vem da rua inteira: na rua não gasta nada, e em cada cômodo gasta o mesmo, longe ou perto da janela. */
	inline TOptional<FTDGSoundPath> FindFromOutdoors(TConstArrayView<FTDGOpening> Openings, TConstArrayView<int32> Outdoors, TConstArrayView<int32> ToRooms)
	{
		return Search(Openings, Outdoors, FVector::ZeroVector, ToRooms, FVector::ZeroVector, [Outdoors](int32 Room, const FVector&, const FVector&) { return Outdoors.Contains(Room) ? 0.f : TDGSoundRules::OutdoorsLossPerRoom; });
	}
}
