// Terra da Garoa

#pragma once

#include "Data/TDGDefinition.h"
#include "TDGItemDefinition.generated.h"

class UStaticMesh;
class UTexture2D;

/** A ordem é a de "Organizar". Documentos não estão aqui: eles não ocupam espaço (UTDGDocumentDefinition). */
UENUM(BlueprintType)
enum class ETDGItemCategory : uint8
{
	Weapon UMETA(DisplayName = "Arma"),
	Ammunition UMETA(DisplayName = "Munição"),
	Tool UMETA(DisplayName = "Ferramenta"),
	Consumable UMETA(DisplayName = "Consumível"),
	Key UMETA(DisplayName = "Item-chave"),
	Evidence UMETA(DisplayName = "Evidência"),
	Component UMETA(DisplayName = "Componente")
};

/**
 * Ficha de um item: o que nunca muda. O que muda, como a quantidade, fica em FTDGItemStack.
 *
 * Só há aqui escolhas de verdade. O que dá para deduzir não é perguntado, para uma ficha não se
 * contradizer: examina-se o que tem malha, combina-se o que tem receita e descarta-se o que não é essencial.
 */
UCLASS()
class UTDGItemDefinition : public UTDGDefinition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TDG")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TDG", meta = (MultiLine = "true"))
	FText Description;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TDG")
	ETDGItemCategory Category = ETDGItemCategory::Tool;

	/** Vazio, a tela mostra o nome no lugar. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TDG")
	TObjectPtr<UTexture2D> Icon;

	/** O objeto no mundo e na inspeção. Vazio, o item não pode ser examinado. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TDG")
	TObjectPtr<UStaticMesh> Mesh;

	/** Quantos cabem em um espaço. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TDG", meta = (ClampMin = "1"))
	int32 MaxStack = 1;

	/** A história depende dele. Não pode ser descartado. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TDG")
	bool bEssential = false;

	/** Tem o comando "Usar": em si mesmo ou no objeto à frente. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TDG")
	bool bUsable = false;

	/** Fica na mão. Só um por vez. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TDG")
	bool bEquippable = false;
};
