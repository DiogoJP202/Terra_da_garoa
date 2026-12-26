// Terra da Garoa

#pragma once

#include "Blueprint/UserWidget.h"
#include "TDGEntryWidgets.generated.h"

class UImage;
class UTextBlock;
struct FTDGItemStack;

DECLARE_DELEGATE_OneParam(FTDGOnEntry, int32 /*Index*/);

/**
 * Algo que se escolhe em uma tela. Quem guarda a seleção é a tela: o teclado e o mouse mexem na
 * mesma, e nunca há dois itens acesos.
 */
UCLASS(Abstract)
class UTDGEntryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Posição na lista de quem o criou. */
	int32 Index = INDEX_NONE;

	FTDGOnEntry OnPointed;
	FTDGOnEntry OnClicked;

	virtual void SetSelected(bool bSelected);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeOnMouseEnter(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply NativeOnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply NativeOnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;

	/** Só aparece no item escolhido. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> Selection;

private:
	/** O cursor só escolhe uma vez por passagem. Senão, um esbarrão no mouse desfaria a escolha do teclado. */
	bool bPointed = false;
};

/** Uma linha de texto: aba, comando, documento, resposta. */
UCLASS(Abstract)
class UTDGTextEntry : public UTDGEntryWidget
{
	GENERATED_BODY()

public:
	/** A marca é um texto curto ao lado, como "novo". */
	void SetText(const FText& Text, const FText& MarkText = FText::GetEmpty());
	FText GetText() const;

	virtual void SetSelected(bool bSelected) override;

private:
	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	FLinearColor TextColor = FLinearColor::White;

	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	FLinearColor SelectedTextColor = FLinearColor::White;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Label;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Mark;
};

/** Uma roda de cadeado. Mostra o número que vale e um pouco dos vizinhos. */
UCLASS(Abstract)
class UTDGWheelEntry : public UTDGEntryWidget
{
	GENERATED_BODY()

public:
	void Show(int32 Digit);

private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Above;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Current;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Below;
};

/** Um espaço do inventário. */
UCLASS(Abstract)
class UTDGSlotEntry : public UTDGEntryWidget
{
	GENERATED_BODY()

public:
	void Show(const FTDGItemStack& Stack);

	/** Escolhido antes, à espera do segundo item. */
	void SetHeld(bool bHeld);

private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Icon;

	/** O nome, quando o item não tem ícone. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Name;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Quantity;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> Equipped;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> Held;
};
