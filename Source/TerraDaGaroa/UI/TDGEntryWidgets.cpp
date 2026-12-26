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

void UTDGEntryWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetVisibility(ESlateVisibility::Visible); // Posta à mão dentro de outra tela, ela nasceria sem receber o mouse.
}

void UTDGEntryWidget::SetSelected(bool bSelected)
{
	Selection->SetVisibility(ShownIf(bSelected));
}

void UTDGEntryWidget::NativeOnMouseEnter(const FGeometry& Geometry, const FPointerEvent& Event)
{
	Super::NativeOnMouseEnter(Geometry, Event);
	bPointed = false;
}

FReply UTDGEntryWidget::NativeOnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
	// Com o cursor parado, a Unreal repete este evento com deslocamento zero. Sem a conferência, uma tela
	// que abrisse debaixo dele já nasceria com aquela linha escolhida.
	if (!bPointed && !Event.GetCursorDelta().IsNearlyZero())
	{
		bPointed = true;
		OnPointed.ExecuteIfBound(Index);
	}
	return Super::NativeOnMouseMove(Geometry, Event);
}

FReply UTDGEntryWidget::NativeOnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event)
{
	OnPointed.ExecuteIfBound(Index);
	return Super::NativeOnMouseWheel(Geometry, Event); // Quem gira é a tela, e ela gira a linha escolhida.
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

void UTDGTextEntry::SetSelected(bool bSelected)
{
	Super::SetSelected(bSelected);
	// Da classe, e não desta: uma linha posta dentro de outra tela nasce antes de a classe ser lida do disco.
	const UTDGTextEntry& Style = *GetDefault<UTDGTextEntry>(GetClass());
	Label->SetColorAndOpacity(bSelected ? Style.SelectedTextColor : Style.TextColor);
}

FText UTDGTextEntry::GetText() const
{
	return Label->GetText();
}

void UTDGWheelEntry::Show(int32 Digit)
{
	// Girar para cima traz o número seguinte, que está embaixo.
	Above->SetText(FText::AsNumber((Digit + 9) % 10));
	Current->SetText(FText::AsNumber(Digit));
	Below->SetText(FText::AsNumber((Digit + 1) % 10));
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
