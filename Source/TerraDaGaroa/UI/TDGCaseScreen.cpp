// Terra da Garoa

#include "UI/TDGCaseScreen.h"

#include "Character/TDGCharacter.h"
#include "Documents/TDGDocumentsComponent.h"
#include "UI/TDGEntryWidgets.h"
#include "UI/TDGInterfaceComponent.h"

#define LOCTEXT_NAMESPACE "TDGInterface"

void UTDGCaseScreen::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	int32 Index = 0;
	for (UTDGTextEntry* Tab : { TabItems.Get(), TabDocuments.Get(), TabBack.Get() })
	{
		Tab->Index = Index++;
		Tab->OnClicked.BindUObject(this, &UTDGCaseScreen::OpenTab);
	}
}

void UTDGCaseScreen::Open()
{
	Super::Open();
	RefreshTabs();
}

void UTDGCaseScreen::RefreshTabs()
{
	const ATDGCharacter* Body = GetBody();
	const int32 Unread = Body ? Body->GetDocuments()->CountUnread() : 0;
	TabItems->SetText(LOCTEXT("TabItems", "Pertences"));
	TabDocuments->SetText(LOCTEXT("TabDocuments", "Documentos"), Unread > 0 ? FText::AsNumber(Unread) : FText::GetEmpty());
	TabBack->SetText(LOCTEXT("TabBack", "Voltar"));
	TabItems->SetSelected(GetTab() == ETDGCaseTab::Items);
	TabDocuments->SetSelected(GetTab() == ETDGCaseTab::Documents);
	TabBack->SetSelected(false);
}

bool UTDGCaseScreen::HandleCommand(ETDGMenuCommand Command)
{
	if (Command == ETDGMenuCommand::NextTab)
	{
		OpenTab(GetTab() == ETDGCaseTab::Items ? TabDocuments->Index : TabItems->Index);
		return true;
	}
	return Super::HandleCommand(Command);
}

void UTDGCaseScreen::OpenTab(int32 Index)
{
	if (Index == TabBack->Index)
	{
		GetInterface().Close();
	}
	else if (Index == TabItems->Index && GetTab() != ETDGCaseTab::Items)
	{
		GetInterface().OpenItems();
	}
	else if (Index == TabDocuments->Index && GetTab() != ETDGCaseTab::Documents)
	{
		GetInterface().OpenDocuments();
	}
}

#undef LOCTEXT_NAMESPACE
