// Terra da Garoa

#pragma once

#include "CoreMinimal.h"

/** Como a criatura esquece e se acostuma. São contas puras: a memória em si fica no controller. */
namespace TDGEvidenceRules
{
	/**
	 * Quanto vale agora uma lembrança que tinha InitialStrength quando nasceu.
	 *
	 * Ela perde metade do valor a cada HalfLifeSeconds, em curva e não em linha reta:
	 * com meia-vida de 10 s, 8 vira 5,66 em 5 s, 4 em 10 s e 2 em 20 s.
	 *
	 * A conta é feita na hora de ler. Nada precisa ser atualizado a cada quadro.
	 */
	inline float StrengthAt(float InitialStrength, float AgeSeconds, float HalfLifeSeconds)
	{
		return InitialStrength * FMath::Pow(0.5f, AgeSeconds / HalfLifeSeconds);
	}

	/**
	 * Quanto um ruído ainda interessa depois de ela conferir e não achar nada.
	 *
	 * Floor existe para uma distração repetida render menos sem nunca parar de funcionar.
	 */
	inline float NoveltyAfterMiss(float Novelty, float Factor, float Floor)
	{
		return FMath::Max(Floor, Novelty * Factor);
	}

	/** Quanto esse interesse já voltou, passados alguns segundos. Vai de Floor a 1 em RecoverySeconds. */
	inline float NoveltyAt(float Novelty, float Seconds, float Floor, float RecoverySeconds)
	{
		return FMath::Min(1.f, Novelty + (1.f - Floor) * Seconds / RecoverySeconds);
	}
}
