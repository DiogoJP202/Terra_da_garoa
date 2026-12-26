// Terra da Garoa

#pragma once

#include "Tests/TDGTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Camera/TDGCameraDirectorComponent.h"
#include "Character/TDGLocomotionComponent.h"
#include "Interaction/TDGInteractable.h"
#include "Interaction/TDGInteractionComponent.h"

/**
 * Alguém que joga pelo teclado, no controle B. Aperta e solta teclas de verdade, então
 * passa por todo o caminho do input, da tecla ao movimento.
 */
struct FTDGKeyboardPlayer
{
	/** Chamado uma vez por quadro, antes das outras funções. */
	void Tick(float DeltaSeconds)
	{
		Elapsed += DeltaSeconds;
	}

	void HoldOnly(APlayerController& Player, const TArray<FKey>& Wanted)
	{
		for (const FKey& Key : Held)
		{
			if (!Wanted.Contains(Key))
			{
				TDGSendKey(Player, Key, IE_Released);
			}
		}
		for (const FKey& Key : Wanted)
		{
			if (!Held.Contains(Key))
			{
				TDGSendKey(Player, Key, IE_Pressed);
			}
		}
		Held = Wanted;
	}

	/** Segura as teclas que levam nesta direção do mundo. O teclado só tem oito. */
	void WalkTowards(ATDGPlayerController& Player, float Yaw, ETDGGait Gait)
	{
		// Um corte de câmera muda o sentido das teclas. Como uma pessoa, solta e aperta de novo.
		if (LastView != Player.GetViewTarget())
		{
			LastView = Player.GetViewTarget();
			HoldOnly(Player, {});
			return;
		}
		const int32 Octant = FMath::RoundToInt32(FRotator::ClampAxis(Yaw - Player.GetCameraDirector()->GetViewYaw()) / 45.0) % 8;
		TArray<FKey> Keys;
		if (Octant == 7 || Octant <= 1) { Keys.Add(EKeys::W); }
		if (Octant >= 1 && Octant <= 3) { Keys.Add(EKeys::D); }
		if (Octant >= 3 && Octant <= 5) { Keys.Add(EKeys::S); }
		if (Octant >= 5 && Octant <= 7) { Keys.Add(EKeys::A); }
		if (Gait != ETDGGait::Walk)
		{
			Keys.Add(Gait == ETDGGait::Run ? EKeys::LeftShift : EKeys::LeftControl);
		}
		HoldOnly(Player, Keys);
	}

	/**
	 * Verdadeiro ao chegar. As teclas de andar continuam apertadas. Empurrado para o lado de uma
	 * porta, ele ficaria contra a parede para sempre, porque o teclado só tem oito direções. Por
	 * isso, quando não sai do lugar, anda de lado até ficar de frente para o ponto.
	 */
	bool WalkTo(ATDGPlayerController& Player, const FVector2D& Point, ETDGGait Gait, double Near = 25.0)
	{
		const FVector2D Here(Player.GetPawn()->GetActorLocation());
		const FVector2D ToPoint = Point - Here;
		if (ToPoint.Size() <= Near)
		{
			Blocked.Reset();
			return true;
		}

		const bool bJustStarted = Elapsed - WalkedAt > 0.1f;
		if (bJustStarted || FVector2D::Distance(Here, LastPlace) > 5.0)
		{
			LastPlace = Here;
			MovedAt = Elapsed;
		}
		WalkedAt = Elapsed;

		double Yaw = FMath::RadiansToDegrees(FMath::Atan2(ToPoint.Y, ToPoint.X));
		if (Elapsed - MovedAt > 0.4f)
		{
			const double View = Player.GetCameraDirector()->GetViewYaw();
			Blocked = FVector2D(FRotator(0.0, View + FMath::GridSnap(Yaw - View, 45.0), 0.0).Vector());
			MovedAt = Elapsed;
		}
		if (Blocked)
		{
			const FVector2D Aside = ToPoint - *Blocked * (ToPoint | *Blocked);
			if (Aside.Size() > 10.0)
			{
				Yaw = FMath::RadiansToDegrees(FMath::Atan2(Aside.Y, Aside.X));
			}
			else
			{
				Blocked.Reset();
			}
		}
		WalkTowards(Player, static_cast<float>(Yaw), Gait);
		return false;
	}

	/**
	 * Vira para o objeto, espera o texto aparecer e aperta E uma vez. Verdadeiro depois de
	 * soltar a tecla. O jeito de andar continua apertado, porque define a força.
	 */
	bool Use(ATDGPlayerController& Player, const AActor& Target, ETDGGait Gait)
	{
		if (PressedAt >= 0.f)
		{
			if (Elapsed - PressedAt < 0.1f)
			{
				return false;
			}
			TDGSendKey(Player, EKeys::E, IE_Released);
			PressedAt = -1.f;
			return true;
		}
		const ATDGCharacter* Body = Player.GetPawn<ATDGCharacter>();
		if (Body->GetInteraction()->GetFocus() != &Target)
		{
			const FVector ToTarget = CastChecked<ITDGInteractable>(&Target)->GetInteractionLocation() - Body->GetActorLocation();
			WalkTowards(Player, static_cast<float>(ToTarget.Rotation().Yaw), Gait);
			SeenAt = -1.f;
			return false;
		}
		HoldOnly(Player, Gait == ETDGGait::Walk ? TArray<FKey>() : TArray<FKey>{ Gait == ETDGGait::Run ? EKeys::LeftShift : EKeys::LeftControl });
		if (SeenAt < 0.f)
		{
			SeenAt = Elapsed;
		}
		if (Elapsed - SeenAt >= ReactionSeconds)
		{
			TDGSendKey(Player, EKeys::E, IE_Pressed);
			PressedAt = Elapsed;
			SeenAt = -1.f;
		}
		return false;
	}

	/** A tecla de interagir está apertada. Use ainda precisa rodar para soltá-la. */
	bool IsPressing() const { return PressedAt >= 0.f; }

private:
	/** Tempo entre ver o texto e apertar. */
	static constexpr float ReactionSeconds = 0.2f;

	TArray<FKey> Held;
	TWeakObjectPtr<AActor> LastView;
	float Elapsed = 0.f;

	/** Direção em que ele andava quando parou de sair do lugar. */
	TOptional<FVector2D> Blocked;
	FVector2D LastPlace = FVector2D::ZeroVector;
	float MovedAt = 0.f;
	float WalkedAt = -1.f;

	float SeenAt = -1.f;
	float PressedAt = -1.f;
};

#endif // WITH_DEV_AUTOMATION_TESTS
