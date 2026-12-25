// Terra da Garoa

#pragma once

#include "UObject/PrimaryAssetId.h"

class UObject;

/**
 * Encontra os Data Assets do jogo pelo nome interno, com o Asset Manager da Unreal.
 *
 * Carrega na hora, sem segundo plano: são poucas dezenas de fichas pequenas.
 */
namespace TDGCatalog
{
	UObject* Load(const FPrimaryAssetId& Id);
	TArray<FPrimaryAssetId> GetIds(const UClass& Type);

	/** Nulo se não existe mais nenhum com este nome. */
	template <typename T>
	T* Find(FName Id)
	{
		return Cast<T>(Load(FPrimaryAssetId(T::StaticClass()->GetFName(), Id)));
	}

	template <typename T>
	TArray<T*> GetAll()
	{
		TArray<T*> Found;
		for (const FPrimaryAssetId& Id : GetIds(*T::StaticClass()))
		{
			if (T* Definition = Cast<T>(Load(Id)))
			{
				Found.Add(Definition);
			}
		}
		return Found;
	}
}
