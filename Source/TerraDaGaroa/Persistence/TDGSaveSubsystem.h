// Terra da Garoa

#pragma once

#include "Persistence/TDGPersistent.h"
#include "Persistence/TDGSaveFile.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "TDGSaveSubsystem.generated.h"

class UTDGSaveGame;

/**
 * O progresso do jogador, do primeiro mapa ao último.
 *
 * Há um caminho só para voltar a um estado guardado: reabrir o mapa e aplicar o save quando tudo
 * nasceu. Vale para continuar, para voltar depois de morrer e para mudar de mapa. A criatura, os
 * relógios e os ouvintes nascem de novo, e nada precisa saber desfazer o que fez.
 *
 * - Novo jogo: abre o mapa do zero. O save no disco continua lá até o próximo registro.
 * - Voltar ao registro: o último desta partida. Sem nenhum, a partida recomeça.
 * - Continuar: o último do disco.
 * - Viajar: o jogador leva o que tem, e o mapa que ele deixou fica como estava para quando voltar.
 */
UCLASS()
class UTDGSaveSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Nulo em um mundo sem partida, como os dos testes. */
	static UTDGSaveSubsystem* Find(const UWorld& World);

	/**
	 * Registra o progresso neste ponto. Falso, com a frase para o jogador, se agora não dá ou se a
	 * gravação falhou. Nesse caso nada muda: o registro anterior continua valendo.
	 */
	bool SaveAt(FName Checkpoint, const FTransform& ReturnPoint, FText& OutWhyNot);

	/** O que há no disco, sem carregar o mapa. */
	TDGSaveFile::FFound FindSave() const;

	/** Falso se não há save que sirva. */
	bool Continue();

	/** O jogador quis começar do zero no mapa que acabou de abrir. */
	void StartHere();

	/** A partida acabou. O próximo mapa que abrir pergunta de novo como começar. O disco fica como está. */
	void Forget();

	/** Volta ao começo da partida, sem apagar nada do disco. */
	void StartOver();

	/** A partida acabou. O primeiro mapa dela abre de novo e pergunta como começar. */
	void ReturnToTitle();

	void ReturnToRecord();

	/** O jogador já escolheu entre continuar e começar. */
	bool HasStarted() const { return !FirstMap.IsEmpty(); }

	/** Há um registro feito ou carregado nesta partida. */
	bool HasRecord() const { return Record != nullptr; }

	/** Muda de mapa, como /Game/TDG/Maps/L_Mapa. O jogador chega no APlayerStart com esta etiqueta. */
	UFUNCTION(BlueprintCallable, Category = "TDG")
	void Travel(const FString& Map, FName Entrance);

	/** O mapa está para ser trocado. */
	bool IsLeaving() const { return bLeaving; }

	/** Chamado uma vez por mapa, quando todos os atores já nasceram. */
	void Arrive(UWorld& World);

	/** O que já aconteceu na história. Zero para o que não aconteceu. */
	void SetProgress(FName Name, int32 Value = 1) { Progress.Add(Name, Value); }
	int32 GetProgress(FName Name) const { return Progress.FindRef(Name); }

	/** Cabe um corpo de pé aqui, com chão embaixo. O ponto é o do chão. */
	static bool IsSafePlace(const UWorld& World, const APawn& Body, const FVector& Floor);

	/** Como o mapa se chama no save. */
	static FString GetMapName(const UWorld& World);

	/** Os testes automáticos nunca usam o arquivo de quem joga. */
	FString GetFileName() const;
	void SetFileName(const FString& Name) { FileName = Name; }

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

private:
	/** Copia para um save novo o jogador e o mapa em que ele está. */
	UTDGSaveGame* Capture(const UWorld& World, const APawn& Body) const;

	/** Abre o mapa deste save e o aplica na chegada. */
	void Load(UTDGSaveGame& Save);
	void Open(const FString& Map);

	/** O último registro desta partida. É para onde se volta depois de morrer. */
	UPROPERTY()
	TObjectPtr<UTDGSaveGame> Record;

	/** O que aplicar no mapa que está abrindo. */
	UPROPERTY()
	TObjectPtr<UTDGSaveGame> Arriving;

	/** Os outros mapas por onde esta partida passou. */
	UPROPERTY()
	TMap<FString, FTDGMapState> Visited;

	TMap<FName, int32> Progress;

	/** Onde a partida começou. Vazio até o jogador escolher como começar. */
	FString FirstMap;

	/** Etiqueta da entrada em uma viagem. Vazia ao carregar um registro. */
	FName Entrance;

	FString FileName;
	bool bLeaving = false;
};
