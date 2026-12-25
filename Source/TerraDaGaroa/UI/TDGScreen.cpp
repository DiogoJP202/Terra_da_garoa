// Terra da Garoa

#include "UI/TDGScreen.h"

#include "Character/TDGCharacter.h"
#include "UI/TDGInterfaceComponent.h"

void UTDGScreen::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
}

void UTDGScreen::SetInterface(UTDGInterfaceComponent& InInterface)
{
	Interface = &InInterface;
}

ATDGCharacter* UTDGScreen::GetBody() const
{
	return GetOwningPlayerPawn<ATDGCharacter>();
}

bool UTDGScreen::Press(const FKey& Key)
{
	const ETDGMenuCommand Command = TDGMenuRules::Translate(Key);
	if (Command == ETDGMenuCommand::None)
	{
		return false;
	}
	if (!HandleCommand(Command) && (Command == ETDGMenuCommand::Back || Command == ETDGMenuCommand::Close))
	{
		GetInterface().Close();
	}
	return true;
}

FReply UTDGScreen::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	// Segurar uma seta percorre a lista. Segurar Enter não confirma várias vezes.
	const bool bIgnored = Event.IsRepeat() && !TDGMenuRules::IsDirection(TDGMenuRules::Translate(Event.GetKey()));
	return bIgnored || Press(Event.GetKey()) ? FReply::Handled() : Super::NativeOnKeyDown(Geometry, Event);
}

FReply UTDGScreen::NativeOnMouseButtonDown(const FGeometry&, const FPointerEvent&)
{
	// Um clique no vazio não pode levar o teclado embora.
	return FReply::Handled().SetUserFocus(TakeWidget());
}
