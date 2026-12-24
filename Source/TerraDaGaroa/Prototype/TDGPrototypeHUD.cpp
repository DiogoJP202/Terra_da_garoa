// Terra da Garoa

#include "Prototype/TDGPrototypeHUD.h"

#include "Camera/PlayerCameraManager.h"
#include "Camera/TDGCameraDirectorComponent.h"
#include "Character/TDGCharacter.h"
#include "Combat/TDGCombatComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Interaction/TDGInteractable.h"
#include "Interaction/TDGInteractionComponent.h"
#include "Prototype/TDGFrame.h"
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

	DrawTextLine(SetupName, 32.f, 28.f, 1.4f, FLinearColor::White);
	DrawTextLine(FString::Printf(TEXT("%s   Shift corre   E interage   1/2/3 trocam a opção   R volta ao início"), MoveHelp), 32.f, 62.f, 1.f, FLinearColor(0.7f, 0.7f, 0.7f));
	DrawTextLine(TEXT("Botão direito segurado mira   Botão esquerdo dispara, ou usa a faca sem mirar"), 32.f, 90.f, 1.f, FLinearColor(0.7f, 0.7f, 0.7f));
	DrawTextLine(DescribeRun(*Player->GetRecorder()), 32.f, 118.f, 1.f, FLinearColor(1.f, 0.85f, 0.5f));

	const ATDGCharacter* Body = Player->GetPawn<ATDGCharacter>();
	if (Body && Body->GetCombat()->IsAiming())
	{
		DrawAim(*Player, *Body);
	}

	const ITDGInteractable* Focus = Body ? Cast<ITDGInteractable>(Body->GetInteraction()->GetFocus()) : nullptr;
	if (Focus)
	{
		DrawTextLine(FString::Printf(TEXT("[E] %s"), *Focus->GetInteractionText().ToString()), 32.f, -90.f, 1.6f, FLinearColor(0.4f, 0.95f, 1.f));
	}
}

void ATDGPrototypeHUD::DrawAim(const ATDGPrototypeController& Player, const ATDGCharacter& Body)
{
	// Cinza enquanto a arma sobe: o clique já conta, mas o tiro ainda não sai.
	const FLinearColor Color = Body.GetCombat()->IsWeaponReady() ? FLinearColor(1.f, 0.9f, 0.3f) : FLinearColor(0.6f, 0.6f, 0.6f);

	if (Player.GetCameraDirector()->GetMode() == ETDGCameraMode::ThirdPerson)
	{
		const float Scale = Canvas->SizeY / 1080.f;
		const FVector2D Center(Canvas->SizeX * 0.5, Canvas->SizeY * 0.5);
		for (const FVector2D& Side : { FVector2D(1, 0), FVector2D(-1, 0), FVector2D(0, 1), FVector2D(0, -1) })
		{
			const FVector2D From = Center + Side * 8.0 * Scale;
			const FVector2D To = Center + Side * 24.0 * Scale;
			DrawLine(From.X, From.Y, To.X, To.Y, Color, 3.f * Scale);
		}
	}
	else if (const AActor* Target = Body.GetCombat()->GetLockedTarget())
	{
		DrawTargetMarker(Player, *Target, Color);
	}
}

void ATDGPrototypeHUD::DrawTargetMarker(const ATDGPrototypeController& Player, const AActor& Target, const FLinearColor& Color)
{
	const float Scale = Canvas->SizeY / 1080.f;
	const FVector2D Size(Canvas->SizeX, Canvas->SizeY);
	const FVector Location = Target.GetTargetLocation();

	const APlayerCameraManager& Camera = *Player.PlayerCameraManager;
	const FTDGFramePoint Point = TDGProjectToFrame(Camera.GetCameraLocation(), Camera.GetCameraRotation(), Camera.GetFOVAngle(), Size.X / Size.Y, Location);
	const FVector2D Screen = (Point.Position + FVector2D(1, 1)) * 0.5 * Size;

	if (!Point.bInside)
	{
		// Um V na borda, apontando para onde o alvo está.
		const FVector2D Outward = (Point.Position * Size).GetSafeNormal();
		const FVector2D Tip = Screen - Outward * 24.0 * Scale;
		for (const double Angle : { 145.0, -145.0 })
		{
			const FVector2D End = Tip + Outward.GetRotated(Angle) * 40.0 * Scale;
			DrawLine(Tip.X, Tip.Y, End.X, End.Y, Color, 6.f * Scale);
		}
		return;
	}

	// Os cantos acompanham o tamanho do alvo na tela, com um mínimo para os distantes.
	const double HalfHeight = FMath::Max(22.0 * Scale, FMath::Abs(Project(Location + FVector(0, 0, 85)).Y - Screen.Y));
	const FVector2D Half(FMath::Max(18.0 * Scale, HalfHeight * 0.45), HalfHeight);
	const double Arm = 12.0 * Scale;
	for (const FVector2D& Corner : { FVector2D(1, 1), FVector2D(1, -1), FVector2D(-1, 1), FVector2D(-1, -1) })
	{
		const FVector2D At = Screen + Corner * Half;
		DrawLine(At.X, At.Y, At.X - Corner.X * Arm, At.Y, Color, 3.f * Scale);
		DrawLine(At.X, At.Y, At.X, At.Y - Corner.Y * Arm, Color, 3.f * Scale);
	}
}

FString ATDGPrototypeHUD::DescribeRun(const UTDGPlaytestRecorder& Recorder)
{
	const int32 Seconds = FMath::FloorToInt32(Recorder.GetElapsedSeconds());
	switch (Recorder.GetState())
	{
	case ETDGRunState::Ready:
		return TEXT("Objetivo: derrubar os alvos que encontrar e usar o interruptor da última sala. O tempo conta a partir da primeira ação.");
	case ETDGRunState::Running:
		return FString::Printf(TEXT("Percurso em andamento: %d s"), Seconds);
	case ETDGRunState::Completed:
		return FString::Printf(TEXT("Percurso concluído em %d s, com %d alvo(s) derrubado(s). R volta ao início."), Seconds, Recorder.GetCounters().TargetsDown);
	default:
		return TEXT("Medição interrompida pela troca de opção. R volta ao início.");
	}
}

void ATDGPrototypeHUD::DrawTextLine(const FString& Text, float X, float Y, float Scale, const FLinearColor& Color)
{
	// O tamanho acompanha a altura da tela, para o texto não sumir em telas grandes.
	const float ScreenScale = Canvas->SizeY / 1080.f;
	const float Top = (Y < 0.f ? 1080.f + Y : Y) * ScreenScale;
	UFont* Font = GEngine->GetMediumFont();

	DrawText(Text, FLinearColor::Black, X * ScreenScale + 2.f, Top + 2.f, Font, Scale * ScreenScale * 1.5f);
	DrawText(Text, Color, X * ScreenScale, Top, Font, Scale * ScreenScale * 1.5f);
}
