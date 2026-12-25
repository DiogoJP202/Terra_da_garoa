// Terra da Garoa

#pragma once

#include "Engine/DataAsset.h"
#include "TDGDefinition.generated.h"

/** Base do que a equipe descreve em Data Assets e o jogo procura pelo nome: itens, documentos e receitas. */
UCLASS(Abstract, BlueprintType)
class UTDGDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/**
	 * Nome interno, sem acento nem espaço, único entre os do mesmo tipo. É ele que vai para o save:
	 * renomear o arquivo não quebra nada, mas mudar isto faz um save antigo perder o que ele citava.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TDG")
	FName Id;

	/** O tipo é o nome da classe, como está em DefaultGame.ini. */
	virtual FPrimaryAssetId GetPrimaryAssetId() const override { return FPrimaryAssetId(GetClass()->GetFName(), Id.IsNone() ? GetFName() : Id); }
};
