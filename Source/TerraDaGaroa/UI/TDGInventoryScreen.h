// Terra da Garoa

#pragma once

#include "UI/TDGCaseScreen.h"
#include "TDGInventoryScreen.generated.h"

class UImage;
class UTDGConditionWidget;
class UTDGItemDefinition;
class UTDGSlotEntry;
class UTextBlock;

enum class ETDGItemCommand : uint8
{
	Use,
	Equip,
	PutAway,
	Examine,
	Combine,
	Move,
	Discard,
	Sort,
	KeepIt,
	ReallyDiscard
};

/** O que as teclas de direção e a confirmação estão fazendo agora. */
enum class ETDGInventoryMode : uint8
{
	/** Escolhendo um item. */
	Slots,
	/** Escolhendo o que fazer com ele. */
	Commands,
	/** Escolhendo com o que combinar. */
	Combining,
	/** Escolhendo para onde levar. */
	Moving,
	/** Confirmando que é para jogar fora. */
	Discarding
};

/**
 * Pertences. Mostra o UTDGInventoryComponent e pede a ele as mudanças; não guarda cópia de nada
 * e não decide nenhuma regra.
 */
UCLASS(Abstract)
class UTDGInventoryScreen : public UTDGCaseScreen
{
	GENERATED_BODY()

public:
	virtual void Open() override;
	virtual bool HandleCommand(ETDGMenuCommand Command) override;

	ETDGInventoryMode GetMode() const { return Mode; }
	int32 GetSelectedSlot() const { return SelectedSlot; }
	const TArray<ETDGItemCommand>& GetCommands() const { return Commands; }
	int32 GetSelectedCommand() const { return SelectedCommand; }
	FText GetFeedback() const;

protected:
	virtual ETDGCaseTab GetTab() const override { return ETDGCaseTab::Items; }

private:
	void SetMode(ETDGInventoryMode NewMode);
	void SelectSlot(int32 Index);
	void ClickSlot(int32 Index);
	void ConfirmSlot();
	void SelectCommand(int32 Index);
	void ClickCommand(int32 Index);
	void Run(ETDGItemCommand Command);

	void ShowItem(const UTDGItemDefinition* Item);
	void UseItem();
	void CombineWith(int32 Index);

	/** O que dá para fazer com o item escolhido. */
	TArray<ETDGItemCommand> FindCommands() const;

	/** Redesenha tudo a partir do inventário. */
	void Refresh();
	void Say(const FText& Text);

	const UTDGItemDefinition* GetSelectedItem() const;

	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	TSubclassOf<UTDGSlotEntry> SlotClass;

	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	TSubclassOf<UTDGTextEntry> CommandClass;

	/** Quantos espaços cabem lado a lado no painel. As setas precisam saber. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG", meta = (ClampMin = "1"))
	int32 Columns = 2;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTDGConditionWidget> Condition;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> SlotPanel;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> CommandPanel;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ItemName;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ItemCategory;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ItemDescription;

	/** O item escolhido, grande: uma foto do objeto ou, sem malha, o ícone. O tamanho do pincel é o da foto. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> ItemView;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> EquippedIcon;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> EquippedName;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Feedback;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Hint;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTDGSlotEntry>> SlotEntries;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTDGTextEntry>> CommandEntries;

	ETDGInventoryMode Mode = ETDGInventoryMode::Slots;
	TArray<ETDGItemCommand> Commands;
	int32 SelectedSlot = 0;
	int32 SelectedCommand = 0;

	/** O item que está em ItemView. Andar pelos comandos não tira outra foto dele. */
	TWeakObjectPtr<const UTDGItemDefinition> Shown;

	/** O primeiro item de uma combinação ou o que está mudando de lugar. */
	int32 HeldSlot = INDEX_NONE;
};
