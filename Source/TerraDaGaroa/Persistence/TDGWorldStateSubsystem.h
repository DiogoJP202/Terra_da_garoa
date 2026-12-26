// Terra da Garoa

#pragma once

#include "Persistence/TDGPersistent.h"
#include "Subsystems/WorldSubsystem.h"
#include "TDGWorldStateSubsystem.generated.h"

class UTDGPersistentComponent;

/** O que o save lembra deste mapa e se agora é uma boa hora para guardar. Nasce e morre com o mapa. */
UCLASS()
class UTDGWorldStateSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Sem ID ou com o ID de outro objeto, ele não é lembrado. */
	void Add(UTDGPersistentComponent& Object);
	void Remove(UTDGPersistentComponent& Object);
	int32 Num() const { return Objects.Num(); }

	FTDGMapState Capture() const;

	/** O que está no save e não existe mais no mapa é ignorado. O que é novo no mapa fica como nasceu. */
	void Apply(const FTDGMapState& State);

	/** Impede de registrar o progresso até quem pediu voltar atrás ou deixar de existir. A frase é a que o jogador lê. */
	void BlockSaving(const UObject& Reason, const FText& Message) { Blockers.Add(&Reason, Message); }
	void AllowSaving(const UObject& Reason) { Blockers.Remove(&Reason); }
	bool IsSavingBlocked(FText& OutMessage) const;

	/**
	 * Tudo nasceu e, se havia um save ou uma viagem em andamento, o jogador e os objetos já estão
	 * como deviam. Só depois disto dá para saber onde o jogador começa.
	 */
	bool IsReady() const { return bReady; }
	FSimpleMulticastDelegate OnReady;

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void HandleEverythingBegan();

	TMap<FGuid, TWeakObjectPtr<UTDGPersistentComponent>> Objects;
	TMap<TWeakObjectPtr<const UObject>, FText> Blockers;
	bool bReady = false;
};
