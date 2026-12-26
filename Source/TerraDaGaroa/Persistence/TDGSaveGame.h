// Terra da Garoa

#pragma once

#include "GameFramework/SaveGame.h"
#include "Persistence/TDGPersistent.h"
#include "TDGSaveGame.generated.h"

/** Um espaço do inventário no save. O item vai pelo nome interno, que sobrevive a renomear o arquivo. */
USTRUCT()
struct FTDGSavedItem
{
	GENERATED_BODY()

	UPROPERTY()
	FName Id;

	UPROPERTY()
	int32 Slot = 0;

	UPROPERTY()
	int32 Quantity = 0;

	UPROPERTY()
	bool bEquipped = false;

	UPROPERTY()
	FGuid InstanceId;
};

USTRUCT()
struct FTDGSavedDocument
{
	GENERATED_BODY()

	UPROPERTY()
	FName Id;

	UPROPERTY()
	bool bRead = false;
};

/** O que o jogador leva com ele. */
USTRUCT()
struct FTDGSavedPlayer
{
	GENERATED_BODY()

	UPROPERTY()
	float Health = 0.f;

	UPROPERTY()
	TArray<FTDGSavedItem> Items;

	/** Papéis e anotações, na ordem em que vieram. */
	UPROPERTY()
	TArray<FTDGSavedDocument> Documents;

	void Take(const APawn& Body);

	/** O que não existe mais no jogo fica de fora, com um aviso no log. O resto entra. */
	void Give(APawn& Body) const;
};

/**
 * Tudo o que um registro guarda. Só tem nomes, números e IDs: nenhum objeto da Unreal.
 *
 * Mudou o significado de um campo? Aumente CurrentVersion e trate a versão antiga em
 * UTDGSaveSubsystem. Campo novo não precisa: em um save antigo, ele vem com o valor padrão.
 */
UCLASS()
class UTDGSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	static constexpr int32 CurrentVersion = 1;

	/** Caminho do mapa, como /Game/TDG/Maps/L_Mapa. */
	UPROPERTY()
	FString Map;

	/** O mapa em que a partida começou. É para onde vai quem começa de novo. */
	UPROPERTY()
	FString FirstMap;

	/** Nome do ponto de registro. Vazio em uma viagem entre mapas. */
	UPROPERTY()
	FName Checkpoint;

	/** Onde o jogador volta, com os pés no chão. */
	UPROPERTY()
	FVector Location = FVector::ZeroVector;

	UPROPERTY()
	float Yaw = 0.f;

	UPROPERTY()
	FDateTime When;

	UPROPERTY()
	FTDGSavedPlayer Player;

	/** O que já aconteceu na história, pelo nome. */
	UPROPERTY()
	TMap<FName, int32> Progress;

	/** Todos os mapas por onde o jogador passou, inclusive este. */
	UPROPERTY()
	TMap<FString, FTDGMapState> Maps;
};
