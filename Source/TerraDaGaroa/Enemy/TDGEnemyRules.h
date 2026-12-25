// Terra da Garoa

#pragma once

#include "CoreMinimal.h"
#include "TDGEnemyRules.generated.h"

/** O que a criatura está fazendo. */
UENUM(BlueprintType)
enum class ETDGEnemyState : uint8
{
	/** Anda de sala em sala e chama. */
	Patrol UMETA(DisplayName = "Ronda"),

	/** Parada, ouvindo melhor. */
	Listen UMETA(DisplayName = "Escuta"),

	/** Vai conferir um ruído e procura em volta. */
	Investigate UMETA(DisplayName = "Investiga"),

	/** Corre até um ruído forte ou até quem encostou nela. */
	Hunt UMETA(DisplayName = "Caça"),

	/** Avisa e, em seguida, agarra. */
	Attack UMETA(DisplayName = "Ataca")
};

/** O que mudou para ela desde a última decisão. */
struct FTDGEnemySituation
{
	/** Força do que ela acabou de ouvir e resolveu seguir, em metros. Zero se não foi um ruído. */
	float News = 0.f;

	/** Acabou o que havia para fazer neste estado: chegou, procurou em tudo ou o tempo passou. */
	bool bDone = false;

	/** Já decidiu procurar em um lugar e ainda não terminou. */
	bool bSearching = false;

	/** O ruído veio de onde ela não entra, como a rua, e ela já está na abertura. */
	bool bNowhereToGo = false;

	/** Encostou em alguém. */
	bool bTouched = false;

	/** E foi a primeira vez. */
	bool bFirstTouch = false;
};

namespace TDGEnemyRules
{
	/**
	 * Decide o próximo estado. É uma conta pura: não anda, não faz som e não lê o mundo.
	 * InvestigateAbove e HuntAbove são as margens, em metros, que a fazem ir conferir e correr.
	 */
	inline ETDGEnemyState NextState(ETDGEnemyState Current, const FTDGEnemySituation& Now, float InvestigateAbove, float HuntAbove)
	{
		// Um golpe começado vai até o fim. Se errar, ela volta a caçar.
		if (Current == ETDGEnemyState::Attack)
		{
			return Now.bDone ? ETDGEnemyState::Hunt : ETDGEnemyState::Attack;
		}

		// O primeiro encontrão só a faz caçar, para dar tempo de fugir. Depois dele, encostar é atacar.
		if (Now.bTouched)
		{
			return Now.bFirstTouch ? ETDGEnemyState::Hunt : ETDGEnemyState::Attack;
		}

		// Mais perto que isto ela não chega, por mais alto que seja o ruído.
		if (Now.bNowhereToGo)
		{
			return ETDGEnemyState::Listen;
		}

		if (Now.News > HuntAbove)
		{
			return ETDGEnemyState::Hunt;
		}

		switch (Current)
		{
		case ETDGEnemyState::Patrol:
			if (Now.News > InvestigateAbove)
			{
				return ETDGEnemyState::Investigate;
			}
			return Now.News > 0.f || Now.bDone ? ETDGEnemyState::Listen : ETDGEnemyState::Patrol;

		case ETDGEnemyState::Listen:
			if (Now.News > InvestigateAbove || (Now.bDone && Now.bSearching))
			{
				return ETDGEnemyState::Investigate;
			}
			return Now.bDone ? ETDGEnemyState::Patrol : ETDGEnemyState::Listen;

		case ETDGEnemyState::Investigate:
			return Now.bDone ? ETDGEnemyState::Listen : ETDGEnemyState::Investigate;

		default: // Caça: só para ao chegar. Um ruído fraco no caminho não a acalma.
			if (!Now.bDone)
			{
				return ETDGEnemyState::Hunt;
			}
			return Now.bSearching ? ETDGEnemyState::Investigate : ETDGEnemyState::Listen;
		}
	}
}
