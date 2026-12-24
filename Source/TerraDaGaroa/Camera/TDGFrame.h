// Terra da Garoa

#pragma once

#include "CoreMinimal.h"

/** Onde um ponto do mundo aparece no quadro. */
struct FTDGFramePoint
{
	/** De -1 a 1 nos dois eixos, com Y para baixo. Fora do quadro, fica na borda mais próxima. */
	FVector2D Position = FVector2D::ZeroVector;
	bool bInside = false;
};

/**
 * Converte entre o mundo e o quadro de uma câmera. Não depende de uma tela aberta,
 * então a mira, a interface, o registro de playtest e os testes usam a mesma conta.
 */
struct FTDGFrameView
{
	FVector Location = FVector::ZeroVector;
	FRotator Rotation = FRotator::ZeroRotator;

	/** Horizontal, em graus. */
	float FieldOfView = 90.f;
	float AspectRatio = 16.f / 9.f;

	/** Não considera obstáculos: um alvo atrás de um pilar está dentro do quadro. */
	FTDGFramePoint Project(const FVector& Point) const
	{
		// No espaço da câmera, X é a profundidade, Y a direita e Z o alto.
		const FVector Local = Rotation.UnrotateVector(Point - Location);
		const FVector2D Offset(Local.Y / GetHalfWidth(), -Local.Z * AspectRatio / GetHalfWidth());

		FTDGFramePoint Result;
		if (Local.X > UE_KINDA_SMALL_NUMBER)
		{
			Result.Position = Offset / Local.X;
			Result.bInside = Result.Position.GetAbsMax() <= 1.0;
		}
		if (!Result.bInside)
		{
			// Atrás da câmera a divisão pela profundidade espelharia o ponto. Só a direção interessa.
			const FVector2D Direction = Local.X > 0.0 ? Result.Position : Offset;
			Result.Position = Direction.IsNearlyZero() ? FVector2D(0.0, 1.0) : Direction / Direction.GetAbsMax();
		}
		return Result;
	}

	/** O inverso: para que direção do mundo aponta uma posição do quadro. */
	FVector Deproject(const FVector2D& Position) const
	{
		const FVector Local(1.0, Position.X * GetHalfWidth(), -Position.Y * GetHalfWidth() / AspectRatio);
		return Rotation.RotateVector(Local).GetSafeNormal();
	}

private:
	/** Metade da largura do quadro a um centímetro da câmera. */
	double GetHalfWidth() const { return FMath::Tan(FMath::DegreesToRadians(FieldOfView) * 0.5); }
};
