// Terra da Garoa

#include "Data/TDGCatalog.h"

#include "Engine/AssetManager.h"

UObject* TDGCatalog::Load(const FPrimaryAssetId& Id)
{
	const UAssetManager& Manager = UAssetManager::Get();
	UObject* Loaded = Manager.GetPrimaryAssetObject(Id);
	return Loaded ? Loaded : Manager.GetPrimaryAssetPath(Id).TryLoad();
}

TArray<FPrimaryAssetId> TDGCatalog::GetIds(const UClass& Type)
{
	TArray<FPrimaryAssetId> Ids;
	UAssetManager::Get().GetPrimaryAssetIdList(FPrimaryAssetType(Type.GetFName()), Ids);
	Ids.Sort([](const FPrimaryAssetId& A, const FPrimaryAssetId& B) { return A.PrimaryAssetName.LexicalLess(B.PrimaryAssetName); });
	return Ids;
}
