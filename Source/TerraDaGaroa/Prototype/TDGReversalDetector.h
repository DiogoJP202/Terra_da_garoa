// Terra da Garoa

#pragma once

#include "CoreMinimal.h"

/**
 * Detecta quando o jogador inverte o sentido logo depois de um corte de câmera,
 * sinal de que o enquadramento novo o confundiu. Conta no máximo uma vez por corte.
 */
struct FTDGReversalDetector
{
	static constexpr double WindowSeconds = 1.0;
	static constexpr double ReversalAngle = 120.0;

	void OnCut(double Time, const FVector& Velocity)
	{
		DirectionAtCut = Velocity.GetSafeNormal2D();
		// Quem estava parado não tem sentido a inverter.
		WindowEnd = DirectionAtCut.IsNearlyZero() ? -1.0 : Time + WindowSeconds;
	}

	/** Verdadeiro no quadro em que a inversão é percebida. */
	bool Update(double Time, const FVector& Velocity)
	{
		const FVector Direction = Velocity.GetSafeNormal2D();
		if (Time > WindowEnd || Direction.IsNearlyZero())
		{
			return false;
		}
		if (FVector::DotProduct(Direction, DirectionAtCut) > FMath::Cos(FMath::DegreesToRadians(ReversalAngle)))
		{
			return false;
		}
		WindowEnd = -1.0;
		return true;
	}

private:
	FVector DirectionAtCut = FVector::ZeroVector;
	double WindowEnd = -1.0;
};
