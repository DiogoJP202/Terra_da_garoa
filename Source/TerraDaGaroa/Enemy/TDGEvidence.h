// Terra da Garoa

#pragma once

#include "Sound/TDGNoise.h"

class UTDGEnemyProfile;

/** Como a criatura esquece e se acostuma. São contas puras: a memória em si é FTDGEnemyMemory. */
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

	/** Ela só se acostuma com objetos. Alguém andando é sempre novidade. */
	inline bool CanGetUsedTo(ETDGNoiseKind Kind)
	{
		return Kind == ETDGNoiseKind::TV || Kind == ETDGNoiseKind::PhoneRing || Kind == ETDGNoiseKind::DoorSoft || Kind == ETDGNoiseKind::Door || Kind == ETDGNoiseKind::DoorSlam || Kind == ETDGNoiseKind::DoorSpring;
	}

	/** Vale a pena ir? De 0 a 1: força, até HuntAbove, vezes proximidade. A 10 m, vale a metade. */
	inline float Note(float Strength, float HuntAbove, float Meters)
	{
		return FMath::Min(1.f, Strength / HuntAbove) / (1.f + Meters / 10.f);
	}
}

/** Um indício: algo que ela ouviu ou em que encostou. Diz onde pareceu ser, nunca quem foi. */
struct FTDGEvidence
{
	FTDGHeardNoise Heard;

	/** A margem de quando ouviu, em metros, já com o costume. */
	float Strength = 0.f;

	/** Quando ouviu pela última vez. */
	double Time = 0.0;

	/** Veio do tato. */
	bool bTouch = false;
};

/** O que a criatura lembra. Só guarda, enfraquece e compara: quem decide é o controller. */
class FTDGEnemyMemory
{
public:
	/** Começa vazia. O perfil precisa continuar existindo enquanto ela for usada. */
	void Reset(const UTDGEnemyProfile& InProfile);

	/** Guarda um ruído. O mesmo ruído de novo renova o que já havia. Vazio se é uma fonte que ela já conferiu. */
	TOptional<FTDGEvidence> Remember(const FTDGHeardNoise& Heard, double Now);

	float GetStrength(const FTDGEvidence& Evidence, double Now) const;

	/** Quanto vale a pena seguir, de 0 a 1, para quem está em From. */
	float GetNote(const FTDGEvidence& Evidence, const FVector& From, double Now) const;

	/** O que mais vale a pena conferir, entre o que ela ouviu depois de After. Vazio se nada merece a caminhada. */
	TOptional<FTDGEvidence> FindBest(const FVector& From, double Now, double After = -1.0) const;

	/** Procurou e não achou nada: esquece o que tinha ouvido ali e se acostuma um pouco. */
	void Settle(const FTDGEvidence& Searched, double Now);

	/** Quanto este ruído ainda interessa, vindo deste cômodo. 1 é novidade. */
	float GetNovelty(ETDGNoiseKind Kind, const ATDGRoomVolume* Room, double Now) const;

	/** Do mais antigo ao mais novo. Para o painel. */
	const TArray<FTDGEvidence>& GetAll() const { return Evidences; }

private:
	struct FHabit
	{
		ETDGNoiseKind Kind = ETDGNoiseKind::Unknown;
		TWeakObjectPtr<const ATDGRoomVolume> Room;
		float Novelty = 1.f;
		double Time = 0.0;
	};

	const UTDGEnemyProfile* Profile = nullptr;
	TArray<FTDGEvidence> Evidences;
	TArray<FHabit> Habits;

	/** Fontes contínuas que ela já conferiu. Uma TV atrai uma vez a cada vez que é ligada. */
	TArray<int32> SettledSources;
};
