// Terra da Garoa

#include "Prototype/TDGPrototypeTextHUD.h"

#include "Character/TDGCharacter.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Interaction/TDGInteractable.h"
#include "Interaction/TDGInteractionComponent.h"

void ATDGPrototypeTextHUD::DrawTextLine(const FString& Text, float X, float Y, float Scale, const FLinearColor& Color)
{
	// O tamanho acompanha a altura da tela, para o texto não sumir em telas grandes.
	const float ScreenScale = Canvas->SizeY / 1080.f;
	const float Top = (Y < 0.f ? 1080.f + Y : Y) * ScreenScale;
	UFont* Font = GEngine->GetMediumFont();

	DrawText(Text, FLinearColor::Black, X * ScreenScale + 2.f, Top + 2.f, Font, Scale * ScreenScale * 1.5f);
	DrawText(Text, Color, X * ScreenScale, Top, Font, Scale * ScreenScale * 1.5f);
}

void ATDGPrototypeTextHUD::DrawInteraction(const ATDGCharacter* Body, float Y)
{
	if (const ITDGInteractable* Focus = Body ? Cast<ITDGInteractable>(Body->GetInteraction()->GetFocus()) : nullptr)
	{
		DrawTextLine(FString::Printf(TEXT("[E] %s"), *Focus->GetInteractionText().ToString()), 32.f, Y, 1.6f, FLinearColor(0.4f, 0.95f, 1.f));
	}
}
