// Terra da Garoa

#include "UI/TDGCodeLockScreen.h"

#include "Character/TDGCharacter.h"
#include "Components/TextBlock.h"
#include "Puzzles/TDGPuzzleComponent.h"
#include "UI/TDGEntryWidgets.h"
#include "UI/TDGInterfaceComponent.h"

#define LOCTEXT_NAMESPACE "TDGInterface"

namespace
{
	/** O algarismo de uma tecla, ou nada. */
	TOptional<int32> GetDigit(const FKey& Key)
	{
		static const FKey Row[] = { EKeys::Zero, EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine };
		static const FKey Pad[] = { EKeys::NumPadZero, EKeys::NumPadOne, EKeys::NumPadTwo, EKeys::NumPadThree, EKeys::NumPadFour, EKeys::NumPadFive, EKeys::NumPadSix, EKeys::NumPadSeven, EKeys::NumPadEight, EKeys::NumPadNine };
		for (int32 Digit = 0; Digit < 10; ++Digit)
		{
			if (Key == Row[Digit] || Key == Pad[Digit])
			{
				return Digit;
			}
		}
		return {};
	}
}

void UTDGCodeLockScreen::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	PullCommand->SetText(LOCTEXT("PullPadlock", "Puxar"));
	BackCommand->SetText(LOCTEXT("LeavePadlock", "Voltar"));
	PullCommand->OnClicked.BindWeakLambda(this, [this](int32) { Pull(); });
	BackCommand->OnClicked.BindWeakLambda(this, [this](int32) { GetInterface().Close(); });
	Hint->SetText(LOCTEXT("HintPadlock", "A e D escolhem a roda   W e S giram   0 a 9 escrevem   Enter puxa"));
}

void UTDGCodeLockScreen::SetPuzzle(UTDGPuzzleComponent& InPuzzle)
{
	Puzzle = &InPuzzle;
}

void UTDGCodeLockScreen::Open()
{
	Super::Open();
	Selected = 0;
	Digits.Init(0, Puzzle->GetLength());
	const FString& Left = Puzzle->GetLastGiven(); // Um cadeado fica como foi deixado.
	for (int32 Wheel = 0; Wheel < Digits.Num() && Left.Len() == Digits.Num(); ++Wheel)
	{
		Digits[Wheel] = FChar::IsDigit(Left[Wheel]) ? Left[Wheel] - TEXT('0') : 0;
	}
	Note->SetText(FText::GetEmpty());
	PullCommand->SetSelected(true); // Aceso: é o que Enter faz.
	BackCommand->SetSelected(false);
	Refresh();
}

FString UTDGCodeLockScreen::GetCode() const
{
	FString Code;
	for (const int32 Digit : Digits)
	{
		Code.AppendInt(Digit);
	}
	return Code;
}

FText UTDGCodeLockScreen::GetNote() const
{
	return Note->GetText();
}

void UTDGCodeLockScreen::Refresh()
{
	Fill<UTDGWheelEntry>(*WheelPanel, WheelClass, Wheels, Digits.Num(), [this](UTDGWheelEntry& Wheel)
	{
		Wheel.OnPointed.BindUObject(this, &UTDGCodeLockScreen::Select);
		Wheel.OnClicked.BindWeakLambda(this, [this](int32 Index) { Turn(Index, 1); });
	});
	for (int32 Wheel = 0; Wheel < Digits.Num(); ++Wheel)
	{
		Wheels[Wheel]->Show(Digits[Wheel]);
		Wheels[Wheel]->SetSelected(Wheel == Selected);
	}
}

void UTDGCodeLockScreen::Select(int32 Wheel)
{
	if (Wheel != Selected)
	{
		Selected = Wheel;
		GetInterface().PlayMove();
		Refresh();
	}
}

void UTDGCodeLockScreen::Turn(int32 Wheel, int32 Step)
{
	Digits[Wheel] = TDGMenuRules::Cycle(Digits[Wheel], 10, Step);
	Note->SetText(FText::GetEmpty());
	GetInterface().PlayMove();
	Refresh();
}

void UTDGCodeLockScreen::Pull()
{
	const FTDGInteractionResult Result = Puzzle.IsValid() ? Puzzle->Submit(GetCode(), GetBody()) : FTDGInteractionResult::Refused(FText::GetEmpty());
	if (Result.bDone)
	{
		GetInterface().Close();
		GetInterface().ShowResult(Result);
		return;
	}
	GetInterface().PlayRefuse();
	Note->SetText(Result.Message);
}

bool UTDGCodeLockScreen::HandleCommand(ETDGMenuCommand Command)
{
	switch (Command)
	{
	case ETDGMenuCommand::Left:
		Select(TDGMenuRules::Cycle(Selected, Digits.Num(), -1));
		return true;
	case ETDGMenuCommand::Right:
		Select(TDGMenuRules::Cycle(Selected, Digits.Num(), 1));
		return true;
	case ETDGMenuCommand::Up:
		Turn(Selected, 1);
		return true;
	case ETDGMenuCommand::Down:
		Turn(Selected, -1);
		return true;
	case ETDGMenuCommand::Confirm:
		Pull();
		return true;
	default:
		return false;
	}
}

FReply UTDGCodeLockScreen::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	const TOptional<int32> Digit = GetDigit(Event.GetKey());
	if (!Digit)
	{
		return Super::NativeOnKeyDown(Geometry, Event);
	}
	if (!Event.IsRepeat())
	{
		Turn(Selected, *Digit - Digits[Selected]);
		Select(FMath::Min(Selected + 1, Digits.Num() - 1));
	}
	return FReply::Handled();
}

FReply UTDGCodeLockScreen::NativeOnMouseWheel(const FGeometry&, const FPointerEvent& Event)
{
	Turn(Selected, Event.GetWheelDelta() > 0.f ? 1 : -1);
	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE
