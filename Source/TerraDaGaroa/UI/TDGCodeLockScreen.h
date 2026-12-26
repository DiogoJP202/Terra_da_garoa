// Terra da Garoa

#pragma once

#include "UI/TDGScreen.h"
#include "TDGCodeLockScreen.generated.h"

class UTDGPuzzleComponent;
class UTDGTextEntry;
class UTDGWheelEntry;
class UTextBlock;

/** Um cadeado de números, com uma roda para cada algarismo. Só monta a resposta: quem sabe a certa é o puzzle. */
UCLASS(Abstract)
class UTDGCodeLockScreen : public UTDGScreen
{
	GENERATED_BODY()

public:
	/** Chame antes de abrir. */
	void SetPuzzle(UTDGPuzzleComponent& InPuzzle);

	virtual void Open() override;
	virtual bool HandleCommand(ETDGMenuCommand Command) override;

	/** Os números que estão nas rodas agora. */
	FString GetCode() const;
	FText GetNote() const;

protected:
	virtual void NativeOnInitialized() override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply NativeOnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event) override;

private:
	void Select(int32 Wheel);
	void Turn(int32 Wheel, int32 Step);
	void Pull();
	void Refresh();

	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	TSubclassOf<UTDGWheelEntry> WheelClass;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> WheelPanel;

	/** O que aconteceu na última tentativa. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Note;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTDGTextEntry> PullCommand;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTDGTextEntry> BackCommand;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Hint;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTDGWheelEntry>> Wheels;

	TArray<int32> Digits;
	int32 Selected = 0;
	TWeakObjectPtr<UTDGPuzzleComponent> Puzzle;
};
