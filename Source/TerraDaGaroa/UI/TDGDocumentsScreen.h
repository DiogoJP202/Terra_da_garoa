// Terra da Garoa

#pragma once

#include "UI/TDGCaseScreen.h"
#include "TDGDocumentsScreen.generated.h"

class UImage;
class UTDGDocumentDefinition;
class UTextBlock;

/** Documentos: a lista de um lado e o papel do outro. Mostrar um papel já conta como lê-lo. */
UCLASS(Abstract)
class UTDGDocumentsScreen : public UTDGCaseScreen
{
	GENERATED_BODY()

public:
	/** O papel que a próxima abertura mostra. Sem um, mostra o que estava aberto. */
	void SetNext(const UTDGDocumentDefinition* Document) { Next = Document; }

	virtual void Open() override;
	virtual bool HandleCommand(ETDGMenuCommand Command) override;

	/** O papel na tela, ou nulo se o jogador não tem nenhum. */
	const UTDGDocumentDefinition* GetShown() const;
	int32 GetPage() const { return Page; }

protected:
	virtual void NativeOnInitialized() override;
	virtual ETDGCaseTab GetTab() const override { return ETDGCaseTab::Documents; }

private:
	/** Posição na coleção, e não na tela. */
	void Select(int32 Index);
	void ClickEntry(int32 EntryIndex) { Select(FirstVisible + EntryIndex); }
	void TurnPage(int32 Step);
	void Refresh();

	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	TSubclassOf<UTDGTextEntry> EntryClass;

	/** Quantos títulos cabem na lista. O resto aparece ao andar por ela. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG", meta = (ClampMin = "1"))
	int32 VisibleEntries = 9;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> ListPanel;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Title;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Text;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Picture;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PageCount;

	/** Só aparecem quando há para onde virar. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTDGTextEntry> PreviousPage;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTDGTextEntry> NextPage;

	/** O papel inteiro. Some quando não há nenhum. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> Paper;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Hint;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTDGTextEntry>> Entries;

	TWeakObjectPtr<const UTDGDocumentDefinition> Next;
	int32 Selected = 0;
	int32 FirstVisible = 0;
	int32 Page = 0;
};
