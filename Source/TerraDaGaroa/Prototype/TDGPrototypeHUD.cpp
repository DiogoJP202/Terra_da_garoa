// Terra da Garoa

#include "Prototype/TDGPrototypeHUD.h"

#include "Character/TDGCharacter.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Interaction/TDGInteractable.h"
#include "Interaction/TDGInteractionComponent.h"
#include "Prototype/TDGPlaytestRecorder.h"
#include "Prototype/TDGPrototypeController.h"

void ATDGPrototypeHUD::DrawHUD()
{
	Super::DrawHUD();

	const ATDGPrototypeController* Player = Cast<ATDGPrototypeController>(GetOwningPlayerController());
	if (!Player)
	{
		return;
	}

	const TCHAR* SetupName = TEXT("");
	const TCHAR* MoveHelp = TEXT("");
	switch (Player->GetSetup())
	{
	case ETDGPrototypeSetup::A:
		SetupName = TEXT("A: câmera fixa, controle de tanque");
		MoveHelp = TEXT("W/S frente e trás   A/D giram");
		break;
	case ETDGPrototypeSetup::B:
		SetupName = TEXT("B: câmera fixa, movimento pela tela");
		MoveHelp = TEXT("WASD andam pela tela");
		break;
	case ETDGPrototypeSetup::C:
		SetupName = TEXT("C: terceira pessoa");
		MoveHelp = TEXT("WASD andam   Mouse gira a câmera");
		break;
	}

	DrawLine(SetupName, 32.f, 28.f, 1.4f, FLinearColor::White);
	DrawLine(FString::Printf(TEXT("%s   Shift corre   E interage   1/2/3 trocam a opção   R volta ao início"), MoveHelp), 32.f, 62.f, 1.f, FLinearColor(0.7f, 0.7f, 0.7f));
	DrawLine(DescribeRun(*Player->GetRecorder()), 32.f, 90.f, 1.f, FLinearColor(1.f, 0.85f, 0.5f));

	const ATDGCharacter* Body = Player->GetPawn<ATDGCharacter>();
	const ITDGInteractable* Focus = Body ? Cast<ITDGInteractable>(Body->GetInteraction()->GetFocus()) : nullptr;
	if (Focus)
	{
		DrawLine(FString::Printf(TEXT("[E] %s"), *Focus->GetInteractionText().ToString()), 32.f, -90.f, 1.6f, FLinearColor(0.4f, 0.95f, 1.f));
	}
}

FString ATDGPrototypeHUD::DescribeRun(const UTDGPlaytestRecorder& Recorder)
{
	const int32 Seconds = FMath::FloorToInt32(Recorder.GetElapsedSeconds());
	switch (Recorder.GetState())
	{
	case ETDGRunState::Ready:
		return TEXT("Objetivo: chegar à última sala e usar o interruptor. O tempo conta a partir do primeiro passo.");
	case ETDGRunState::Running:
		return FString::Printf(TEXT("Percurso em andamento: %d s"), Seconds);
	case ETDGRunState::Completed:
		return FString::Printf(TEXT("Percurso concluído em %d s. R volta ao início."), Seconds);
	default:
		return TEXT("Medição interrompida pela troca de opção. R volta ao início.");
	}
}

void ATDGPrototypeHUD::DrawLine(const FString& Text, float X, float Y, float Scale, const FLinearColor& Color)
{
	// O tamanho acompanha a altura da tela, para o texto não sumir em telas grandes.
	const float ScreenScale = Canvas->SizeY / 1080.f;
	const float Top = (Y < 0.f ? 1080.f + Y : Y) * ScreenScale;
	UFont* Font = GEngine->GetMediumFont();

	DrawText(Text, FLinearColor::Black, X * ScreenScale + 2.f, Top + 2.f, Font, Scale * ScreenScale * 1.5f);
	DrawText(Text, Color, X * ScreenScale, Top, Font, Scale * ScreenScale * 1.5f);
}
