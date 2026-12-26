// Terra da Garoa

#pragma once

#include "Algo/Transform.h"
#include "CoreMinimal.h"

class UTDGDefinition;

/**
 * Encontra as fichas do jogo pelo nome interno. O Asset Manager da Unreal sabe onde elas estão, e o
 * pacote leva todas, mesmo as que nenhum mapa cita (DefaultGame.ini).
 *
 * Carrega na hora, sem segundo plano: são poucas dezenas de fichas pequenas.
 */
namespace TDGCatalog
{
	/** Pela ordem do nome interno. */
	TArray<UTDGDefinition*> GetAll(const UClass& Type);

	/** Nulo se não existe mais nenhuma com este nome. */
	UTDGDefinition* Find(const UClass& Type, FName Id);

	template <typename T>
	T* Find(FName Id)
	{
		return static_cast<T*>(Find(*T::StaticClass(), Id));
	}

	template <typename T>
	TArray<T*> GetAll()
	{
		TArray<T*> Found;
		Algo::Transform(GetAll(*T::StaticClass()), Found, [](UTDGDefinition* Each) { return static_cast<T*>(Each); });
		return Found;
	}
}
