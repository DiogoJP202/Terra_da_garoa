// Terra da Garoa

#pragma once

#include "CoreMinimal.h"

/**
 * Quando um ataque pode sair, sem ator nem mundo. Quem usa decide o que acontece
 * no golpe; aqui só se conta o tempo.
 *
 *   erguer → pronta → [pedido] → preparação → golpe → recuperação
 */
struct FTDGAttackState
{
	/** Começa a erguer a arma. Chamado de novo, volta a contar: trocar de alvo também custa tempo. */
	void Raise(float RaiseTime)
	{
		bAiming = true;
		RaiseLeft = RaiseTime;
	}

	void Lower()
	{
		bAiming = false;
		RaiseLeft = 0.f;

		// Um disparo pedido e ainda não feito é cancelado. Ele não pode sair com a
		// arma baixa.
		if (bPendingAimed)
		{
			bPending = false;
		}
	}

	/** Pede um ataque. Falso se outro ainda está em andamento. */
	bool Request(float WindUp, float Recovery)
	{
		if (!CanRequest())
		{
			return false;
		}
		bPending = true;
		bPendingAimed = bAiming;
		WindUpLeft = WindUp;
		NextRecovery = Recovery;
		return true;
	}

	/** Avança o tempo. Verdadeiro apenas no quadro em que o golpe sai. */
	bool Advance(float DeltaTime)
	{
		RecoveryLeft = FMath::Max(0.f, RecoveryLeft - DeltaTime);
		RaiseLeft = FMath::Max(0.f, RaiseLeft - DeltaTime);

		// O pedido feito enquanto a arma sobe espera por ela. Ignorá-lo pareceria
		// que o jogo não registrou o clique.
		if (!bPending || (bPendingAimed && RaiseLeft > 0.f))
		{
			return false;
		}

		WindUpLeft -= DeltaTime;
		if (WindUpLeft > 0.f)
		{
			return false;
		}
		bPending = false;
		RecoveryLeft = NextRecovery;
		return true;
	}

	bool IsAiming() const { return bAiming; }
	bool IsReady() const { return bAiming && RaiseLeft <= 0.f; }

	/** Nenhum golpe em andamento, nem se recuperando de um. */
	bool CanRequest() const { return !bPending && RecoveryLeft <= 0.f; }

	/** Nada em andamento: não é preciso contar o tempo. */
	bool IsIdle() const { return !bAiming && CanRequest(); }

private:
	bool bAiming = false;
	bool bPending = false;
	bool bPendingAimed = false;
	float RaiseLeft = 0.f;
	float WindUpLeft = 0.f;
	float RecoveryLeft = 0.f;
	float NextRecovery = 0.f;
};
