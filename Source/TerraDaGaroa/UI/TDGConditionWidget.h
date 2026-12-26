// Terra da Garoa

#pragma once

#include "Blueprint/UserWidget.h"
#include "Health/TDGHealthRules.h"
#include "TDGConditionWidget.generated.h"

class UImage;
class UTextBlock;

/** Como uma condição aparece no monitor. */
USTRUCT()
struct FTDGConditionLook
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "TDG")
	FLinearColor Color = FLinearColor::White;

	/** Batidas por segundo. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0"))
	float Rate = 1.f;

	/** Altura do traçado. 1 ocupa o monitor inteiro, e zero é uma linha reta. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0", ClampMax = "1"))
	float Strength = 1.f;
};

/**
 * A condição do jogador, como em um monitor de hospital. A palavra e o ritmo dizem o mesmo que a
 * cor, para quem não distingue uma da outra.
 */
UCLASS(Abstract)
class UTDGConditionWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UTDGConditionWidget(const FObjectInitializer& ObjectInitializer);

	void Show(ETDGCondition Condition);
	FText GetText() const;

private:
	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	TMap<ETDGCondition, FTDGConditionLook> Looks;

	/** Um material com os parâmetros Color, Rate e Strength. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Trace;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Label;
};
