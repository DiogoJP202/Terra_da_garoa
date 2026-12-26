// Terra da Garoa

#include "UI/TDGDocumentsScreen.h"

#include "Character/TDGCharacter.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Documents/TDGDocumentDefinition.h"
#include "Documents/TDGDocumentsComponent.h"
#include "Engine/Texture2D.h"
#include "UI/TDGEntryWidgets.h"
#include "UI/TDGInterfaceComponent.h"

#define LOCTEXT_NAMESPACE "TDGInterface"

void UTDGDocumentsScreen::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	PreviousPage->Index = -1;
	PreviousPage->SetText(LOCTEXT("PreviousPage", "Anterior"));
	NextPage->Index = 1;
	NextPage->SetText(LOCTEXT("NextPage", "Próxima"));
	for (UTDGTextEntry* Button : { PreviousPage.Get(), NextPage.Get() })
	{
		Button->SetSelected(false);
		Button->OnClicked.BindUObject(this, &UTDGDocumentsScreen::TurnPage);
	}
}

void UTDGDocumentsScreen::Open()
{
	Super::Open();
	Page = 0;
	if (const ATDGCharacter* Body = GetBody())
	{
		const TArray<FTDGOwnedDocument>& Owned = Body->GetDocuments()->GetDocuments();
		const int32 Asked = Owned.IndexOfByPredicate([this](const FTDGOwnedDocument& Each) { return Next.IsValid() && Each.Document == Next.Get(); });
		Selected = FMath::Clamp(Asked == INDEX_NONE ? Selected : Asked, 0, FMath::Max(0, Owned.Num() - 1));
	}
	Next.Reset();
	Refresh();
}

const UTDGDocumentDefinition* UTDGDocumentsScreen::GetShown() const
{
	const ATDGCharacter* Body = GetBody();
	const bool bAny = Body && Body->GetDocuments()->GetDocuments().IsValidIndex(Selected);
	return bAny ? Body->GetDocuments()->GetDocuments()[Selected].Document.Get() : nullptr;
}

void UTDGDocumentsScreen::Refresh()
{
	ATDGCharacter* Body = GetBody();
	if (!Body)
	{
		return;
	}
	UTDGDocumentsComponent& Documents = *Body->GetDocuments();
	const UTDGDocumentDefinition* Shown = GetShown();
	Documents.MarkRead(Shown);

	const TArray<FTDGOwnedDocument>& Owned = Documents.GetDocuments();
	FirstVisible = FMath::Clamp(FirstVisible, Selected - VisibleEntries + 1, Selected);
	FirstVisible = FMath::Clamp(FirstVisible, 0, FMath::Max(0, Owned.Num() - VisibleEntries));
	Fill<UTDGTextEntry>(*ListPanel, EntryClass, Entries, FMath::Min(Owned.Num(), VisibleEntries), [this](UTDGTextEntry& Entry) { Entry.OnClicked.BindUObject(this, &UTDGDocumentsScreen::ClickEntry); });
	for (int32 Index = 0; Index < Entries.Num() && Owned.IsValidIndex(FirstVisible + Index); ++Index)
	{
		const FTDGOwnedDocument& Each = Owned[FirstVisible + Index];
		Entries[Index]->SetText(Each.Document->Title, Each.bRead ? FText::GetEmpty() : LOCTEXT("New", "novo"));
		Entries[Index]->SetSelected(FirstVisible + Index == Selected);
	}

	Paper->SetVisibility(Shown ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	for (UTDGTextEntry* Button : { PreviousPage.Get(), NextPage.Get() })
	{
		Button->SetVisibility(Shown && Shown->Pages.IsValidIndex(Page + Button->Index) ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
	}
	if (Shown)
	{
		const int32 Pages = FMath::Max(1, Shown->Pages.Num());
		Title->SetText(Shown->Title);
		Text->SetText(Shown->Pages.IsValidIndex(Page) ? Shown->Pages[Page] : FText::GetEmpty());
		PageCount->SetText(Pages > 1 ? FText::Format(LOCTEXT("PageCount", "{0} de {1}"), Page + 1, Pages) : FText::GetEmpty());
		const bool bPicture = Shown->Image && Page == 0;
		if (bPicture)
		{
			Picture->SetBrushResourceObject(Shown->Image);
		}
		Picture->SetVisibility(bPicture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	Hint->SetText(Shown ? LOCTEXT("HintDocuments", "W e S: outro papel   A e D: página   Q: pertences   Esc: voltar")
		: LOCTEXT("HintNoDocuments", "Você ainda não tem documentos.   Q: pertences   Esc: voltar"));
	RefreshTabs();
}

bool UTDGDocumentsScreen::HandleCommand(ETDGMenuCommand Command)
{
	switch (Command)
	{
	case ETDGMenuCommand::Up:
		Select(Selected - 1);
		return true;
	case ETDGMenuCommand::Down:
		Select(Selected + 1);
		return true;
	case ETDGMenuCommand::Left:
		TurnPage(-1);
		return true;
	case ETDGMenuCommand::Right:
	case ETDGMenuCommand::Confirm:
		TurnPage(1);
		return true;
	default:
		return Super::HandleCommand(Command);
	}
}

void UTDGDocumentsScreen::Select(int32 Index)
{
	if (GetBody() && GetBody()->GetDocuments()->GetDocuments().IsValidIndex(Index) && Index != Selected)
	{
		Selected = Index;
		Page = 0;
		GetInterface().PlayPaper();
		Refresh();
	}
}

void UTDGDocumentsScreen::TurnPage(int32 Step)
{
	if (GetShown() && GetShown()->Pages.IsValidIndex(Page + Step))
	{
		Page += Step;
		GetInterface().PlayPaper();
		Refresh();
	}
}

#undef LOCTEXT_NAMESPACE
