// Terra da Garoa

#pragma once

#include "CoreMinimal.h"

/** Regras da mira, sem ator nem mundo. A escolha do primeiro alvo da trava está em TDGTargetRules. */
namespace TDGAimRules
{
	/**
	 * Quanto a mira se afasta da frente do corpo para apontar na direção Path, sem
	 * passar dos limites. É o que faz o corpo mandar e o cursor só ajustar.
	 */
	inline FRotator LimitAim(double BodyYaw, const FVector& Path, float SideLimit, float HeightLimit)
	{
		const FRotator Wanted = Path.Rotation();
		const double Side = FMath::FindDeltaAngleDegrees(BodyYaw, Wanted.Yaw);
		return FRotator(FMath::Clamp(Wanted.Pitch, -HeightLimit, HeightLimit), FMath::Clamp(Side, -SideLimit, SideLimit), 0.0);
	}

	/** Valor devolvido quando o candidato não está do lado pedido. */
	constexpr float NotOnSide = -1.f;

	/**
	 * Quão bom é passar de quem está na direção Current para quem está em Candidate,
	 * tendo pedido o lado Wanted. Ganha o maior valor, que é o do vizinho mais próximo
	 * em ângulo. As direções partem do corpo.
	 */
	inline float SideScore(const FVector& Current, const FVector& Candidate, const FVector& Wanted)
	{
		const FVector From = Current.GetSafeNormal2D();
		const FVector To = Candidate.GetSafeNormal2D();

		// Uma folga pequena: alvos quase alinhados não estão "ao lado" um do outro.
		if (FVector::DotProduct(To - From, Wanted.GetSafeNormal2D()) < 0.05)
		{
			return NotOnSide;
		}
		return static_cast<float>(0.5 * (1.0 + FVector::DotProduct(From, To)));
	}

	/** O jogador apertou uma direção nova, em vez de só continuar segurando a mesma. */
	inline bool IsNewPress(const FVector2D& Previous, const FVector2D& Current)
	{
		if (Current.IsNearlyZero())
		{
			return false;
		}
		// 0,75 separa W de W+D (45°), que já é uma tecla a mais.
		return Previous.IsNearlyZero() || FVector2D::DotProduct(Previous.GetSafeNormal(), Current.GetSafeNormal()) < 0.75;
	}
}
