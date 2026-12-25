// Terra da Garoa

#pragma once

#include "Data/TDGDefinition.h"
#include "TDGDocumentDefinition.generated.h"

class UTexture2D;

UENUM(BlueprintType)
enum class ETDGDocumentKind : uint8
{
	/** Um papel que existe no mundo. */
	Paper UMETA(DisplayName = "Papel"),

	/** O que o personagem descobriu e anotou, como o número no verso de uma foto. É a evidência. */
	Note UMETA(DisplayName = "Anotação")
};

/** Um papel ou uma anotação. Não ocupa espaço no inventário e pode ser relido a qualquer hora. */
UCLASS()
class UTDGDocumentDefinition : public UTDGDefinition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TDG")
	FText Title;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TDG")
	ETDGDocumentKind Kind = ETDGDocumentKind::Paper;

	/** Uma por página. O texto não rola: o que não couber vai para a seguinte. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TDG", meta = (MultiLine = "true"))
	TArray<FText> Pages;

	/** Opcional. Aparece no alto da primeira página. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TDG")
	TObjectPtr<UTexture2D> Image;
};
