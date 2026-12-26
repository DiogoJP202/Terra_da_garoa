// Terra da Garoa

#include "UI/TDGInspectionScreen.h"

#include "Character/TDGCharacter.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Documents/TDGDocumentDefinition.h"
#include "Documents/TDGDocumentsComponent.h"
#include "Inspection/TDGObjectDefinition.h"
#include "UI/TDGEntryWidgets.h"
#include "UI/TDGInterfaceComponent.h"

#define LOCTEXT_NAMESPACE "TDGInterface"

void UTDGInspectionScreen::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	NoteCommand->SetText(LOCTEXT("WriteDown", "Anotar"));
	ResetCommand->SetText(LOCTEXT("Straighten", "Endireitar"));
	BackCommand->SetText(LOCTEXT("PutDown", "Voltar"));
	NoteCommand->OnClicked.BindWeakLambda(this, [this](int32) { WriteDown(); });
	ResetCommand->OnClicked.BindWeakLambda(this, [this](int32) { Straighten(); });
	BackCommand->OnClicked.BindWeakLambda(this, [this](int32) { GoBack(); });
	Hint->SetText(LOCTEXT("HintInspection", "WASD ou arrastar: girar   Q, E ou roda: aproximar   R: endireitar"));
}

void UTDGInspectionScreen::SetObject(const UTDGObjectDefinition& InObject, bool bInFromItems)
{
	Object = &InObject;
	bFromItems = bInFromItems;
}

void UTDGInspectionScreen::Open()
{
	Super::Open();
	Held.Reset();
	ObjectName->SetText(Object->DisplayName);
	ObjectDescription->SetText(Object->Description);
	for (UTDGTextEntry* Command : { NoteCommand.Get(), ResetCommand.Get(), BackCommand.Get() })
	{
		Command->SetSelected(false);
	}
	View.Reset(Object->StartRotation);
	Refresh();
}

const FTDGInspectionPoint* UTDGInspectionScreen::FindSeen() const
{
	return Object.IsValid() ? Object->Points.FindByPredicate([this](const FTDGInspectionPoint& Point) { return View.Look(Point) != ETDGFaceView::Hidden; }) : nullptr;
}

FText UTDGInspectionScreen::GetFinding() const
{
	return Finding->GetText();
}

void UTDGInspectionScreen::Refresh()
{
	const FTDGInspectionPoint* Seen = FindSeen();
	const bool bReadable = Seen && View.Look(*Seen) == ETDGFaceView::Readable;
	const ATDGCharacter* Body = GetBody();
	const bool bKnown = bReadable && Seen->Reveals && Body && Body->GetDocuments()->Has(Seen->Reveals);

	Finding->SetText(!Seen ? FText::GetEmpty()
		: !bReadable ? LOCTEXT("TooFar", "Há alguma coisa aqui, pequena demais para ler desta distância.")
		: bKnown ? FText::Format(LOCTEXT("AlreadyWritten", "{0}\n\nAnotado em Documentos."), Seen->Finding)
		: Seen->Finding);

	const bool bCanWrite = bReadable && Seen->Reveals && !bKnown;
	NoteCommand->SetVisibility(bCanWrite ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
	NoteCommand->SetSelected(bCanWrite); // Aceso: é o que Enter faz agora.
	ZoomLevel->SetText(FText::Format(LOCTEXT("ZoomLevel", "{0}x"), FText::AsNumber(View.GetZoom(), &FNumberFormattingOptions().SetMinimumFractionalDigits(1).SetMaximumFractionalDigits(1))));
	bNeedsPhoto = true;
}

void UTDGInspectionScreen::NativeTick(const FGeometry& Geometry, float DeltaSeconds)
{
	Super::NativeTick(Geometry, DeltaSeconds);
	if (!Held.IsEmpty())
	{
		const double Step = KeyDegreesPerSecond * FMath::Min(DeltaSeconds, 0.1f);
		const auto Axis = [this](ETDGMenuCommand Plus, ETDGMenuCommand Minus) { return (Held.Contains(Plus) ? 1.0 : 0.0) - (Held.Contains(Minus) ? 1.0 : 0.0); };
		Turn(Axis(ETDGMenuCommand::Right, ETDGMenuCommand::Left) * Step, Axis(ETDGMenuCommand::Up, ETDGMenuCommand::Down) * Step);
	}
	if (bNeedsPhoto && Object.IsValid())
	{
		bNeedsPhoto = false;
		GetInterface().ShowObject(*ObjectView, *Object, View);
	}
}

void UTDGInspectionScreen::Turn(double RightDegrees, double UpDegrees)
{
	View.Turn(RightDegrees, UpDegrees);
	Refresh();
}

void UTDGInspectionScreen::Zoom(float Steps)
{
	View.ZoomBy(Steps);
	Refresh();
}

void UTDGInspectionScreen::Straighten()
{
	View.Reset(Object->StartRotation);
	GetInterface().PlayMove();
	Refresh();
}

void UTDGInspectionScreen::WriteDown()
{
	const FTDGInspectionPoint* Seen = FindSeen();
	if (Seen && Seen->Reveals && View.Look(*Seen) == ETDGFaceView::Readable && GetBody()->GetDocuments()->Add(*Seen->Reveals))
	{
		GetInterface().PlayPaper();
		Refresh();
	}
}

void UTDGInspectionScreen::GoBack()
{
	if (!bFromItems || !GetInterface().OpenItems())
	{
		GetInterface().Close();
	}
}

bool UTDGInspectionScreen::HandleCommand(ETDGMenuCommand Command)
{
	switch (Command)
	{
	case ETDGMenuCommand::Confirm:
		WriteDown();
		return true;
	case ETDGMenuCommand::Back:
		GoBack();
		return true;
	default:
		return Super::HandleCommand(Command);
	}
}

FReply UTDGInspectionScreen::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	const FKey Key = Event.GetKey();
	const ETDGMenuCommand Command = TDGMenuRules::Translate(Key);
	if (TDGMenuRules::IsDirection(Command))
	{
		Held.Add(Command);
		return FReply::Handled();
	}
	if (Key == EKeys::E || Key == EKeys::Add || Key == EKeys::Equals || Key == EKeys::Gamepad_RightTrigger)
	{
		Zoom(1.f);
		return FReply::Handled();
	}
	if (Key == EKeys::Q || Key == EKeys::Subtract || Key == EKeys::Hyphen || Key == EKeys::Gamepad_LeftTrigger)
	{
		Zoom(-1.f);
		return FReply::Handled();
	}
	if (Key == EKeys::R || Key == EKeys::Gamepad_FaceButton_Top)
	{
		Straighten();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(Geometry, Event);
}

FReply UTDGInspectionScreen::NativeOnKeyUp(const FGeometry& Geometry, const FKeyEvent& Event)
{
	Held.Remove(TDGMenuRules::Translate(Event.GetKey()));
	return Super::NativeOnKeyUp(Geometry, Event);
}

FReply UTDGInspectionScreen::NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	// Com o mouse preso à tela, o objeto continua girando mesmo se o cursor sair de cima dele.
	return Super::NativeOnMouseButtonDown(Geometry, Event).CaptureMouse(TakeWidget());
}

FReply UTDGInspectionScreen::NativeOnMouseButtonUp(const FGeometry&, const FPointerEvent&)
{
	return FReply::Handled().ReleaseMouseCapture();
}

FReply UTDGInspectionScreen::NativeOnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (!HasMouseCapture())
	{
		return FReply::Unhandled();
	}
	const FVector2D Moved = Event.GetCursorDelta() / FMath::Max(Geometry.Scale, UE_KINDA_SMALL_NUMBER);
	Turn(Moved.X * MouseDegreesPerPixel, -Moved.Y * MouseDegreesPerPixel);
	return FReply::Handled();
}

FReply UTDGInspectionScreen::NativeOnMouseWheel(const FGeometry&, const FPointerEvent& Event)
{
	Zoom(Event.GetWheelDelta());
	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE
