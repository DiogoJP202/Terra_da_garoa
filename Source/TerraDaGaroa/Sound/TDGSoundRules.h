// Terra da Garoa

#pragma once

#include "CoreMinimal.h"

/** As contas do som, todas em metros. Explicação e exemplos em Docs/AI/SOUND.md. */
namespace TDGSoundRules
{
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
}
