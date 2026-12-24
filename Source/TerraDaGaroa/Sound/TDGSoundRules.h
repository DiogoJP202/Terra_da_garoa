// Terra da Garoa

#pragma once

#include "CoreMinimal.h"

/** As contas do som, todas em metros. Explicação e exemplos em Docs/AI/SOUND.md. */
namespace TDGSoundRules
{
	/** Com menos margem que isto, dá para ouvir, mas não para saber o que foi. */
	constexpr float MarginToRecognize = 3.f;

	/**
	 * Quanto sobra de um ruído quando ele chega a um ouvido. Acima de zero, foi ouvido.
	 *
	 * Uma audição melhor aumenta o alcance do ruído. O caminho pelo ar, as portas e
	 * janelas no meio dele e o barulho de fundo do lugar gastam esse alcance.
	 *
	 * Os gastos são subtraídos, e não multiplicados: assim a chuva esconde um passo
	 * sem calar um tiro.
	 */
	inline float Margin(float Reach, float Hearing, float Path, float Barriers, float Background)
	{
		return Reach * Hearing - Path - Barriers - Background;
	}

	/** Erro de quem tenta apontar de onde veio um ruído na mesma sala: de 3 m, no limite da audição, a 0,3 m. */
	inline float PlaceError(float HeardMargin)
	{
		return FMath::Max(0.3f, 3.f - HeardMargin / 3.f);
	}
}
