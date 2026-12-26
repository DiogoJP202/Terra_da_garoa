// Terra da Garoa

#include "Data/TDGCatalog.h"

#include "Data/TDGDefinition.h"
#include "Engine/AssetManager.h"

TArray<UTDGDefinition*> TDGCatalog::GetAll(const UClass& Type)
{
	const UAssetManager& Manager = UAssetManager::Get();
	TArray<FSoftObjectPath> Paths;
	Manager.GetPrimaryAssetPathList(FPrimaryAssetType(Type.GetFName()), Paths);

	TArray<UTDGDefinition*> Found;
	for (const FSoftObjectPath& Path : Paths)
	{
		if (UTDGDefinition* Definition = Cast<UTDGDefinition>(Path.TryLoad()))
		{
			Found.Add(Definition);
		}
	}
	Found.Sort([](const UTDGDefinition& A, const UTDGDefinition& B) { return A.Id.LexicalLess(B.Id); });
	return Found;
}

UTDGDefinition* TDGCatalog::Find(const UClass& Type, FName Id)
{
	const TArray<UTDGDefinition*> All = GetAll(Type);
	UTDGDefinition* const* Found = All.FindByPredicate([Id](const UTDGDefinition* Each) { return Each->Id == Id; });
	return Found ? *Found : nullptr;
}
