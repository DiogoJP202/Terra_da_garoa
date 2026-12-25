// Terra da Garoa

#pragma once

#include "CoreMinimal.h"

/**
 * Em que ponto do passo um corpo está. Avança com a distância andada, e não com o tempo: a
 * animação lê este número, e por isso o pé não desliza no chão. O ruído sai quando um pé
 * encosta, então o passo que se ouve é o que se vê.
 */
class FTDGStepCycle
{
public:
	/**
	 * Anda uma distância, negativa se for de costas. Length é o comprimento do passo nesta
	 * velocidade. Devolve se este pedaço de caminhada faz ruído.
	 */
	bool Walk(float Distance, float Length)
	{
		const float Steps = Distance / Length;
		const float Before = Phase;
		Phase += Steps / StepsPerCycle;
		Unheard += FMath::Abs(Steps);

		const bool bTouched = FMath::FloorToInt32(Phase * StepsPerCycle) != FMath::FloorToInt32(Before * StepsPerCycle);
		Phase = FMath::Frac(Phase);
		if ((bTouched && Unheard >= MinUnheard) || Unheard >= MaxUnheard)
		{
			Unheard = 0.f;
			return true;
		}
		return false;
	}

	/** Gira no lugar. Os pés se alternam, em silêncio. */
	void Turn(float Degrees) { Phase = FMath::Frac(Phase + FMath::Abs(Degrees) / DegreesPerCycle); }

	/** De 0 a 1, dois passos: em 0, o pé esquerdo encosta no chão; em 0,5, o direito. */
	float GetPhase() const { return Phase; }

private:
	static constexpr float StepsPerCycle = 2.f;
	static constexpr float DegreesPerCycle = 120.f;

	/** Ir e voltar em cima do ponto em que o pé encosta não são dois passos. */
	static constexpr float MinUnheard = 0.5f;

	/** Girar entre dois pedacinhos de caminhada pula o ponto em que o pé encosta. Sem este limite, seria um jeito de andar em silêncio. */
	static constexpr float MaxUnheard = 1.25f;

	float Phase = 0.f;

	/** Passos andados desde o último ruído. Não zera ao parar: andar aos pedacinhos não pode ser silencioso. */
	float Unheard = 0.f;
};
