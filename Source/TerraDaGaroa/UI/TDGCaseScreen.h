// Terra da Garoa

#pragma once

#include "UI/TDGScreen.h"
#include "TDGCaseScreen.generated.h"

class UTDGTextEntry;

enum class ETDGCaseTab : uint8
{
	Items,
	Documents
};

/** O que as abas do inventário têm em comum: a barra do alto. A do mapa entra quando existir um mapa. */
UCLASS(Abstract)
class UTDGCaseScreen : public UTDGScreen
{
	GENERATED_BODY()

public:
	virtual void Open() override;
	virtual bool HandleCommand(ETDGMenuCommand Command) override;

protected:
	virtual void NativeOnInitialized() override;
	virtual ETDGCaseTab GetTab() const PURE_VIRTUAL(UTDGCaseScreen::GetTab, return ETDGCaseTab::Items;);

	void RefreshTabs();

private:
	void OpenTab(int32 Index);

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTDGTextEntry> TabItems;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTDGTextEntry> TabDocuments;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTDGTextEntry> TabBack;
};
