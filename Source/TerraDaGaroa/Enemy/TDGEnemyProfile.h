// Terra da Garoa

#pragma once

#include "Engine/DataAsset.h"
#include "TDGEnemyProfile.generated.h"

/**
 * Os números de uma criatura. Outra criatura com o mesmo jeito de agir é outro Data Asset,
 * não outro código. Alcances e perdas do som ficam em UTDGNoiseConfig, porque valem para todos.
 */
UCLASS(BlueprintType)
class UTDGEnemyProfile : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Para comparar, o jogador anda a 170 e corre a 360. */
	UPROPERTY(EditAnywhere, Category = "Velocidade", meta = (ClampMin = "0", Units = "cm/s"))
	float PatrolSpeed = 100.f;

	UPROPERTY(EditAnywhere, Category = "Velocidade", meta = (ClampMin = "0", Units = "cm/s"))
	float InvestigateSpeed = 140.f;

	/** Mais que o jogador correndo. O que salva não é a velocidade: é o silêncio, ou uma porta entre os dois. */
	UPROPERTY(EditAnywhere, Category = "Velocidade", meta = (ClampMin = "0", Units = "cm/s"))
	float HuntSpeed = 440.f;

	/** Multiplica o alcance de tudo o que ela ouve. */
	UPROPERTY(EditAnywhere, Category = "Audição", meta = (ClampMin = "0"))
	float HearingWalking = 1.f;

	UPROPERTY(EditAnywhere, Category = "Audição", meta = (ClampMin = "0"))
	float HearingListening = 1.5f;

	UPROPERTY(EditAnywhere, Category = "Audição", meta = (ClampMin = "0"))
	float HearingHunting = 0.8f;

	/** Margem acima da qual ela vai conferir. Abaixo disto, só para e escuta. */
	UPROPERTY(EditAnywhere, Category = "Reação", meta = (ClampMin = "0", Units = "m"))
	float InvestigateAbove = 3.f;

	/** Margem acima da qual ela corre. */
	UPROPERTY(EditAnywhere, Category = "Reação", meta = (ClampMin = "0", Units = "m"))
	float HuntAbove = 8.f;

	/** Quanto um ruído novo precisa valer a mais para ela largar o que está seguindo. */
	UPROPERTY(EditAnywhere, Category = "Reação", meta = (ClampMin = "1"))
	float SwitchFactor = 1.3f;

	/** Quanto ela anda entre uma parada e outra. */
	UPROPERTY(EditAnywhere, Category = "Ritmo", meta = (Units = "s"))
	FFloatInterval PatrolSeconds = FFloatInterval(4.f, 6.f);

	UPROPERTY(EditAnywhere, Category = "Ritmo", meta = (ClampMin = "0.1", Units = "s"))
	float ListenSeconds = 2.5f;

	/** Entre um chamado e o seguinte. Ela só chama na ronda, e é assim que o jogador sabe onde ela está. */
	UPROPERTY(EditAnywhere, Category = "Ritmo", meta = (Units = "s"))
	FFloatInterval CallSeconds = FFloatInterval(4.f, 6.f);

	/** Ao começar a caçar ela grita, mas não de novo antes deste tempo. */
	UPROPERTY(EditAnywhere, Category = "Ritmo", meta = (ClampMin = "0", Units = "s"))
	float AlertPauseSeconds = 6.f;

	/** Tempo para uma lembrança perder metade da força. */
	UPROPERTY(EditAnywhere, Category = "Memória", meta = (ClampMin = "0.1", Units = "s"))
	float HalfLifeSeconds = 10.f;

	/** Força abaixo da qual ela esquece. */
	UPROPERTY(EditAnywhere, Category = "Memória", meta = (ClampMin = "0", Units = "m"))
	float ForgetBelow = 0.5f;

	UPROPERTY(EditAnywhere, Category = "Memória", meta = (ClampMin = "1"))
	int32 MaxMemories = 8;

	/** Costume: quanto sobra do interesse cada vez que uma porta ou TV não dá em nada. */
	UPROPERTY(EditAnywhere, Category = "Memória", meta = (ClampMin = "0", ClampMax = "1"))
	float NoveltyFactor = 0.6f;

	/** O costume não passa daqui: uma distração nunca deixa de funcionar. */
	UPROPERTY(EditAnywhere, Category = "Memória", meta = (ClampMin = "0", ClampMax = "1"))
	float NoveltyFloor = 0.3f;

	UPROPERTY(EditAnywhere, Category = "Memória", meta = (ClampMin = "1", Units = "s"))
	float NoveltyRecoverySeconds = 180.f;

	/** Em quantos pontos ela procura antes de desistir. */
	UPROPERTY(EditAnywhere, Category = "Busca", meta = (ClampMin = "1"))
	int32 SearchPoints = 3;

	/** Até onde ela procura em volta de um ruído da própria sala. */
	UPROPERTY(EditAnywhere, Category = "Busca", meta = (ClampMin = "0", Units = "cm"))
	float SearchRadius = 300.f;

	/** Do centro dela à borda de quem encosta. Na ronda, é o próprio corpo. */
	UPROPERTY(EditAnywhere, Category = "Toque", meta = (ClampMin = "0", Units = "cm"))
	float BodyReach = 36.f;

	/** Investigando ou caçando, ela anda com os braços à frente. */
	UPROPERTY(EditAnywhere, Category = "Toque", meta = (ClampMin = "0", Units = "cm"))
	float ArmsReach = 68.f;

	/** Folga para fugir depois do primeiro encontrão. */
	UPROPERTY(EditAnywhere, Category = "Toque", meta = (ClampMin = "0", Units = "s"))
	float GraceSeconds = 1.2f;

	/** Entre o aviso e o golpe. Menos que 0,5 s é injusto. */
	UPROPERTY(EditAnywhere, Category = "Ataque", meta = (ClampMin = "0.5", Units = "s"))
	float WarningSeconds = 0.6f;

	/** Quem ainda estiver a esta distância quando o golpe sai é agarrado. */
	UPROPERTY(EditAnywhere, Category = "Ataque", meta = (ClampMin = "0", Units = "cm"))
	float StrikeReach = 88.f;

	UPROPERTY(EditAnywhere, Category = "Portas", meta = (ClampMin = "0.05", Units = "s"))
	float DoorSeconds = 1.f;

	/** Sem sair do lugar por este tempo, ela refaz a rota. Na segunda vez, desiste. */
	UPROPERTY(EditAnywhere, Category = "Portas", meta = (ClampMin = "0.5", Units = "s"))
	float StuckSeconds = 3.f;
};
