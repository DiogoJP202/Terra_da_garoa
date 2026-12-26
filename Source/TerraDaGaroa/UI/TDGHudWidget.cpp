// Terra da Garoa

#include "UI/TDGHudWidget.h"

#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "TimerManager.h"

void UTDGHudWidget::SetPrompt(const FText& Text)
{
	PromptText->SetText(Text);
	Prompt->SetVisibility(Text.IsEmpty() ? ESlateVisibility::Hidden : ESlateVisibility::HitTestInvisible);
}

FText UTDGHudWidget::GetPrompt() const
{
	return Prompt->IsVisible() ? PromptText->GetText() : FText::GetEmpty();
}

void UTDGHudWidget::ShowMessage(const FText& Text)
{
	Message->SetText(Text);
	MessagePanel->SetVisibility(Text.IsEmpty() ? ESlateVisibility::Hidden : ESlateVisibility::HitTestInvisible);
	GetWorld()->GetTimerManager().SetTimer(MessageTimer, this, &UTDGHudWidget::HideMessage, MinimumSeconds + SecondsPerLetter * Text.ToString().Len(), false);
}

FText UTDGHudWidget::GetMessage() const
{
	return MessagePanel->IsVisible() ? Message->GetText() : FText::GetEmpty();
}

void UTDGHudWidget::HideMessage()
{
	MessagePanel->SetVisibility(ESlateVisibility::Hidden);
}
