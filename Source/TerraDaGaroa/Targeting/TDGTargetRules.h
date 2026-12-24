// Terra da Garoa

#pragma once

#include "CoreMinimal.h"

namespace TDGTargetRules
{
	/** Valor devolvido quando o alvo está fora do alcance ou do ângulo. */
	constexpr float NotSelectable = -1.f;

	/**
	 * Usada para escolher com o que interagir e em quem mirar.
	 *
	 * Pontua um alvo por distância e por quanto o corpo está virado para ele. Ganha
	 * o maior valor. Só considera o plano do chão: um objeto no alto da parede não
	 * deve perder pontos por isso.
	 *
	 * Parte do corpo e não do centro da tela, porque com câmera fixa o centro da
	 * tela não diz para onde o personagem olha.
	 */
	inline float Score(const FVector& Origin, const FVector& Forward, const FVector& Target, float MaxDistance, float MaxAngle)
	{
		const FVector ToTarget = (Target - Origin) * FVector(1.0, 1.0, 0.0);
		const double Distance = ToTarget.Size();
		if (Distance > MaxDistance)
		{
			return NotSelectable;
		}

		const double Facing = FVector::DotProduct(ToTarget.GetSafeNormal(), Forward.GetSafeNormal2D());
		if (Facing < FMath::Cos(FMath::DegreesToRadians(MaxAngle)))
		{
			return NotSelectable;
		}

		// Pesos iguais: entre dois objetos à mesma distância vence o que está à
		// frente; entre dois à frente vence o mais próximo.
		return static_cast<float>(0.5 * (1.0 - Distance / MaxDistance) + 0.5 * Facing);
	}
}
