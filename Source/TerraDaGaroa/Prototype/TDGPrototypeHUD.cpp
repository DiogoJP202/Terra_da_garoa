// Terra da Garoa

#include "Prototype/TDGPrototypeHUD.h"

#include "Camera/TDGFrame.h"
#include "Character/TDGCharacter.h"
#include "Combat/TDGCombatComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Interaction/TDGInteractable.h"
#include "Interaction/TDGInteractionComponent.h"
#include "Prototype/TDGPlaytestRecorder.h"
#include "Prototype/TDGPrototypeController.h"

namespace
{
	const FLinearColor ReadyColor(1.f, 0.9f, 0.3f);

	/** Enquanto a arma sobe: o clique já conta, mas o tiro ainda não sai. */
	const FLinearColor RaisingColor(0.6f, 0.6f, 0.6f);
}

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
		SetupName = TEXT("A: controle de tanque");
		MoveHelp = TEXT("W/S frente e trás   A/D giram");
		break;
	case ETDGPrototypeSetup::B:
		SetupName = TEXT("B: movimento pela tela");
		MoveHelp = TEXT("WASD andam pela tela");
		break;
	}

	DrawTextLine(SetupName, 32.f, 28.f, 1.4f, FLinearColor::White);
	DrawTextLine(FString::Printf(TEXT("%s   Shift corre   E interage   1/2 trocam a opção   R volta ao início"), MoveHelp), 32.f, 62.f, 1.f, FLinearColor(0.7f, 0.7f, 0.7f));
	DrawTextLine(TEXT("Botão direito segurado mira: as teclas viram o corpo, o mouse ajusta e o botão esquerdo dispara"), 32.f, 90.f, 1.f, FLinearColor(0.7f, 0.7f, 0.7f));
	DrawTextLine(TEXT("Sem mirar, o botão esquerdo é a faca: um toque é rápido, segurar e soltar é forte"), 32.f, 118.f, 1.f, FLinearColor(0.7f, 0.7f, 0.7f));
	DrawTextLine(Player->IsLockOn() ? TEXT("Mira: trava automática   T volta à mira pelo corpo") : TEXT("Mira: pelo corpo   T troca pela trava automática"), 32.f, 146.f, 1.f, FLinearColor(0.7f, 0.7f, 0.7f));
	DrawTextLine(DescribeRun(*Player->GetRecorder()), 32.f, 174.f, 1.f, FLinearColor(1.f, 0.85f, 0.5f));

	const ATDGCharacter* Body = Player->GetPawn<ATDGCharacter>();
	if (Body && Body->GetCombat()->IsAiming())
	{
		DrawAim(*Player, *Body);
	}

	// O começo da carga não aparece, para um toque não piscar a barra.
	const float Charge = Body ? Body->GetCombat()->GetCharge() : 0.f;
	if (Charge > 0.3f)
	{
		DrawCharge(*Player, *Body, Charge);
	}

	const ITDGInteractable* Focus = Body ? Cast<ITDGInteractable>(Body->GetInteraction()->GetFocus()) : nullptr;
	if (Focus)
	{
		DrawTextLine(FString::Printf(TEXT("[E] %s"), *Focus->GetInteractionText().ToString()), 32.f, -90.f, 1.6f, FLinearColor(0.4f, 0.95f, 1.f));
	}
}

void ATDGPrototypeHUD::DrawAim(const ATDGPrototypeController& Player, const ATDGCharacter& Body)
{
	const UTDGCombatComponent& Combat = *Body.GetCombat();
	if (Combat.GetAimMode() == ETDGAimMode::Body)
	{
		DrawAimLine(Player, Combat, Combat.IsWeaponReady());
	}
	else if (const AActor* Target = Combat.GetLockedTarget())
	{
		DrawTargetMarker(Player, *Target, Combat.IsWeaponReady() ? ReadyColor : RaisingColor);
	}
}

void ATDGPrototypeHUD::DrawCharge(const ATDGPrototypeController& Player, const ATDGCharacter& Body, float Charge)
{
	const FTDGFramePoint Feet = Player.GetFrameView().Project(Body.GetActorLocation() - FVector(0, 0, Body.GetSimpleCollisionHalfHeight()));
	const float Scale = Canvas->SizeY / 1080.f;
	const FVector2D Size(110.f * Scale, 12.f * Scale);

	// Perto da borda de baixo, a barra sobe para continuar visível.
	const FVector2D Center = (Feet.Position + FVector2D(1, 1)) * 0.5 * FVector2D(Canvas->SizeX, Canvas->SizeY);
	const float X = Center.X - Size.X * 0.5f;
	const float Y = FMath::Min(Center.Y + 14.f * Scale, Canvas->SizeY - Size.Y * 2.f);
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), X, Y, Size.X, Size.Y);
	DrawRect(Charge < 1.f ? RaisingColor : ReadyColor, X, Y, Size.X * Charge, Size.Y);
}

void ATDGPrototypeHUD::DrawAimLine(const ATDGPrototypeController& Player, const UTDGCombatComponent& Combat, bool bReady)
{
	const FTDGFrameView View = Player.GetFrameView();
	const FVector2D Size(Canvas->SizeX, Canvas->SizeY);
	const float Scale = Canvas->SizeY / 1080.f;
	const auto ToScreen = [&Size](const FTDGFramePoint& Point) { return (Point.Position + FVector2D(1, 1)) * 0.5 * Size; };

	const FTDGAttackResult Shot = Combat.PreviewShot();
	const FLinearColor Color = !bReady ? RaisingColor : (Shot.bHitTarget ? ReadyColor : FLinearColor(0.75f, 0.85f, 0.9f));

	// Começa à frente do corpo, para não cobri-lo.
	const FVector Path = Shot.End - Shot.Start;
	const FVector Start = Shot.Start + Path.GetSafeNormal() * FMath::Min(45.0, Path.Size());
	const FTDGFramePoint From = View.Project(Start);
	if (From.bInside)
	{
		// Um ponto fora do quadro não tem posição exata na tela. Procura o último da
		// linha que ainda aparece, senão ela sairia torta.
		double Visible = 1.0;
		if (!View.Project(Shot.End).bInside)
		{
			double Hidden = 1.0;
			Visible = 0.0;
			for (int32 Step = 0; Step < 12; ++Step)
			{
				const double Middle = (Visible + Hidden) * 0.5;
				if (View.Project(FMath::Lerp(Start, Shot.End, Middle)).bInside)
				{
					Visible = Middle;
				}
				else
				{
					Hidden = Middle;
				}
			}
		}
		const FVector2D A = ToScreen(From);
		const FVector2D B = ToScreen(View.Project(FMath::Lerp(Start, Shot.End, Visible)));
		DrawLine(A.X, A.Y, B.X, B.Y, Color, 2.5f * Scale);
		if (Visible == 1.0)
		{
			const float Half = 5.f * Scale;
			DrawRect(Color, B.X - Half, B.Y - Half, Half * 2.f, Half * 2.f);
		}
	}

	const FTDGFramePoint Cursor = View.Project(Combat.GetAimPoint());
	if (Cursor.bInside)
	{
		// Uma cruz vazada no meio, para não tapar o alvo. O contorno escuro a separa de
		// um fundo claro, como a cabeça dele.
		const FVector2D At = ToScreen(Cursor);
		const auto DrawCross = [&](const FLinearColor& CrossColor, double Border)
		{
			for (const FVector2D& Side : { FVector2D(1, 0), FVector2D(-1, 0), FVector2D(0, 1), FVector2D(0, -1) })
			{
				const FVector2D Inner = At + Side * (9.0 - Border) * Scale;
				const FVector2D Outer = At + Side * (24.0 + Border) * Scale;
				DrawLine(Inner.X, Inner.Y, Outer.X, Outer.Y, CrossColor, (4.0 + Border * 2.0) * Scale);
			}
		};
		DrawCross(FLinearColor(0.f, 0.f, 0.f, 0.85f), 2.5);
		DrawCross(Color, 0.0);
	}
}

void ATDGPrototypeHUD::DrawTargetMarker(const ATDGPrototypeController& Player, const AActor& Target, const FLinearColor& Color)
{
	const float Scale = Canvas->SizeY / 1080.f;
	const FVector2D Size(Canvas->SizeX, Canvas->SizeY);
	const FVector Location = Target.GetTargetLocation();

	const FTDGFramePoint Point = Player.GetFrameView().Project(Location);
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
