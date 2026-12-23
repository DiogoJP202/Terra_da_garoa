// Terra da Garoa

#pragma once

#include "CoreMinimal.h"

/**
 * Regra que decide qual zona de câmera vale agora. Não conhece atores nem mundo.
 *
 * 1. A zona atual vale até o jogador sair dela.
 * 2. Só uma zona de prioridade maior a substitui antes disso.
 * 3. Ao sair, vale a maior prioridade entre as restantes; no empate, a mais recente.
 *
 * A regra 1 é o que impede a imagem de piscar na passagem entre duas zonas.
 */
struct FTDGZoneSelector
{
	void Enter(int32 ZoneId, int32 Priority)
	{
		if (Zones.ContainsByPredicate([ZoneId](const FZone& Zone) { return Zone.Id == ZoneId; }))
		{
			return;
		}
		Zones.Add({ ZoneId, Priority });

		if (Current.Id == INDEX_NONE || Priority > Current.Priority)
		{
			Current = Zones.Last();
		}
	}

	void Exit(int32 ZoneId)
	{
		Zones.RemoveAll([ZoneId](const FZone& Zone) { return Zone.Id == ZoneId; });
		if (Current.Id != ZoneId)
		{
			return;
		}

		Current = FZone();
		for (const FZone& Zone : Zones)
		{
			// ">=" porque a lista está em ordem de entrada: no empate fica a última.
			if (Current.Id == INDEX_NONE || Zone.Priority >= Current.Priority)
			{
				Current = Zone;
			}
		}
	}

	void Reset() { *this = FTDGZoneSelector(); }

	/** INDEX_NONE quando o jogador não está em nenhuma zona. */
	int32 GetCurrent() const { return Current.Id; }

private:
	struct FZone
	{
		int32 Id = INDEX_NONE;
		int32 Priority = 0;
	};

	TArray<FZone> Zones;
	FZone Current;
};
