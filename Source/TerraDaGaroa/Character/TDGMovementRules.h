// Terra da Garoa

#pragma once

#include "CoreMinimal.h"

/**
 * Regras de direção do personagem, sem ator nem mundo: recebem valores e devolvem
 * valores. Por isso podem ser lidas e testadas isoladamente.
 *
 * Convenção do input em todo o projeto: X = direita, Y = frente.
 */
namespace TDGMovementRules
{
	/** Converte o input em direção no chão, vista por uma câmera que aponta para ViewYaw. */
	inline FVector ToWorldDirection(const FVector2D& Input, float ViewYaw)
	{
		const FVector Local(Input.Y, Input.X, 0.0);

		// W+D soma (1,1). Sem o limite, andar na diagonal seria 41% mais rápido.
		return FRotator(0.0, ViewYaw, 0.0).RotateVector(Local).GetClampedToMaxSize(1.0);
	}
}

/**
 * Trava de direção usada quando a câmera corta.
 *
 * Sem ela, segurar W durante um corte para uma câmera oposta faria o personagem
 * dar meia-volta sozinho, porque "frente" passou a ser o outro lado. Com ela, a
 * referência antiga vale até o jogador soltar as teclas ou pedir uma direção
 * claramente diferente.
 */
struct FTDGCutLatch
{
	/** Chamado no corte. PreviousYaw é a direção da câmera que acabou de sair. */
	void Engage(float PreviousYaw, const FVector2D& Input)
	{
		// Parado não há direção a preservar. Já travado, vale a primeira referência:
		// o jogador ainda está executando o mesmo comando.
		if (bEngaged || Input.IsNearlyZero())
		{
			return;
		}
		bEngaged = true;
		HeldYaw = PreviousYaw;
		HeldInput = Input.GetSafeNormal();
	}

	/** Devolve o ângulo a usar neste quadro e solta a trava quando for a hora. */
	float Resolve(const FVector2D& Input, float ViewYaw, float ReleaseAngle)
	{
		if (bEngaged)
		{
			const double Cosine = FVector2D::DotProduct(Input.GetSafeNormal(), HeldInput);
			const bool bChangedDirection = Cosine < FMath::Cos(FMath::DegreesToRadians(ReleaseAngle));
			if (Input.IsNearlyZero() || bChangedDirection)
			{
				bEngaged = false;
			}
		}
		return bEngaged ? HeldYaw : ViewYaw;
	}

	void Reset() { bEngaged = false; }
	bool IsEngaged() const { return bEngaged; }

private:
	bool bEngaged = false;
	float HeldYaw = 0.f;
	FVector2D HeldInput = FVector2D::ZeroVector;
};
