// Terra da Garoa

#pragma once

#include "UI/TDGScreen.h"
#include "TDGChoiceScreen.generated.h"

class UTDGTextEntry;
class UTextBlock;

/** Uma resposta de uma UTDGChoiceScreen. */
struct FTDGChoice
{
	FText Text;

	/** O que se perde com ela. Com algo aqui, a tela pergunta de novo antes de agir. */
	FText Warning;

	TFunction<void()> Act;
};

/** Uma pergunta com respostas em lista. Cada tela derivada diz quais são. */
UCLASS(Abstract)
class UTDGChoiceScreen : public UTDGScreen
{
	GENERATED_BODY()

public:
	virtual void Open() override;
	virtual bool HandleCommand(ETDGMenuCommand Command) override;

	/** O texto da resposta acesa. */
	FText GetSelected() const;
	FText GetNote() const;

protected:
	virtual TArray<FTDGChoice> FindChoices() PURE_VIRTUAL(UTDGChoiceScreen::FindChoices, return {};);

	/** O que fica escrito embaixo das respostas enquanto a tela não pergunta de novo. */
	virtual FText DescribeSituation() const { return FText::GetEmpty(); }

	/** Falso para uma tela que não tem partida para onde voltar. Nela, só uma resposta tira o jogador daqui. */
	virtual bool HasGameBehind() const { return true; }

	void Quit();

private:
	void Select(int32 Index);
	void Confirm(int32 Index);
	void Ask(int32 Index);
	void Refresh();

	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	TSubclassOf<UTDGTextEntry> EntryClass;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> ListPanel;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Note;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTDGTextEntry>> Entries;

	TArray<FTDGChoice> Choices;
	int32 Selected = 0;

	/** A resposta que espera um "sim". */
	int32 Asked = INDEX_NONE;
};
