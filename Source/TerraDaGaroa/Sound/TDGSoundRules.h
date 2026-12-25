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

	/** Barulho da rua, como o da chuva: quanto se perde a cada cômodo em que ele entra. */
	constexpr float OutdoorsLossPerRoom = 2.f;

	/** Erro de quem tenta apontar de onde veio um ruído na mesma sala: de 3 m, no limite da audição, a 0,3 m. */
	inline float PlaceError(float HeardMargin)
	{
		return FMath::Max(0.3f, 3.f - HeardMargin / 3.f);
	}

	/** Sobra do ruído mais alto do jogo, o chamado da criatura, ao pé do ouvido. */
	constexpr float LoudestMargin = 28.f;

	/**
	 * Volume no fone, de 0 a 1. Some no mesmo ponto em que a criatura deixaria de ouvir e só
	 * chega ao máximo no ruído mais alto, para a distância dela se ouvir em todo o caminho.
	 */
	inline float Volume(float HeardMargin)
	{
		return FMath::Clamp(HeardMargin / LoudestMargin, 0.f, 1.f);
	}

	/**
	 * Volume mínimo do barulho da rua. Com tudo fechado ele não encobre nada lá dentro, mas quem
	 * joga ainda ouve, abafado, que chove lá fora.
	 */
	constexpr float OutdoorsMinVolume = 0.04f;

	/** Abafamento no fone, em Hz: acima disto nada passa. Uma porta fechada, de 6 m, corta em cerca de 1.000. */
	inline float Cutoff(float Barriers)
	{
		return 20000.f / (1.f + 3.f * Barriers);
	}
}
