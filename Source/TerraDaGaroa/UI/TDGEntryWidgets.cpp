// Terra da Garoa

#include "UI/TDGEntryWidgets.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Inventory/TDGInventoryState.h"
#include "Inventory/TDGItemDefinition.h"

namespace
{
	ESlateVisibility ShownIf(bool bShown)
	{
		return bShown ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden;
	}
}

void UTDGEntryWidget::SetSelected(bool bSelected)
{
	Selection->SetVisibility(ShownIf(bSelected));
}

void UTDGEntryWidget::NativeOnMouseEnter(const FGeometry& Geometry, const FPointerEvent& Event)
{
	Super::NativeOnMouseEnter(Geometry, Event);
	OnPointed.ExecuteIfBound(Index);
}

FReply UTDGEntryWidget::NativeOnMouseButtonDown(const FGeometry&, const FPointerEvent& Event)
{
	if (Event.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return FReply::Unhandled();
	}
	OnClicked.ExecuteIfBound(Index);
	return FReply::Handled(); // Sem pedir o foco: ele fica na tela, que lê o teclado.
}

void UTDGTextEntry::SetText(const FText& Text, const FText& MarkText)
{
	Label->SetText(Text);
	if (Mark)
	{
		Mark->SetText(MarkText);
	}
}

FText UTDGTextEntry::GetText() const
{
	return Label->GetText();
}

void UTDGSlotEntry::Show(const FTDGItemStack& Stack)
{
	const UTDGItemDefinition* Item = Stack.Item;
	const bool bHasIcon = Item && Item->Icon;
	if (bHasIcon)
	{
		Icon->SetBrushFromTexture(Item->Icon);
	}
	Icon->SetVisibility(ShownIf(bHasIcon));
	Name->SetText(Item ? Item->DisplayName : FText::GetEmpty());
	Name->SetVisibility(ShownIf(Item && !bHasIcon));
	Quantity->SetText(FText::AsNumber(Stack.Quantity));
	Quantity->SetVisibility(ShownIf(Item && Item->MaxStack > 1));
	Equipped->SetVisibility(ShownIf(Stack.bEquipped));
}

void UTDGSlotEntry::SetHeld(bool bHeld)
{
	Held->SetVisibility(ShownIf(bHeld));
}
