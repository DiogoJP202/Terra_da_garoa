// Terra da Garoa

#pragma once

#include "Components/ActorComponent.h"
#include "TDGDocumentsComponent.generated.h"

class UTDGDocumentDefinition;

/** Um documento que o jogador tem. */
USTRUCT()
struct FTDGOwnedDocument
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UTDGDocumentDefinition> Document;

	UPROPERTY()
	bool bRead = false;
};

/**
 * O que o jogador sabe: papéis que pegou e anotações do que descobriu, na ordem em que vieram.
 *
 * É a única fonte dessa resposta. Uma partida, uma porta ou um puzzle que dependa de um documento
 * pergunta aqui, em vez de guardar a própria cópia.
 */
UCLASS(ClassGroup = (TDG), meta = (BlueprintSpawnableComponent))
class UTDGDocumentsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Falso se ele já estava aqui. */
	bool Add(UTDGDocumentDefinition& Document);

	bool Has(const UTDGDocumentDefinition* Document) const { return Find(Document) != nullptr; }
	bool IsRead(const UTDGDocumentDefinition* Document) const;
	void MarkRead(const UTDGDocumentDefinition* Document);

	int32 CountUnread() const;
	const TArray<FTDGOwnedDocument>& GetDocuments() const { return Documents; }

	/** Troca tudo de uma vez, ao carregar um save. Repetidos entram uma vez só. */
	void Restore(const TArray<FTDGOwnedDocument>& Saved);

	FSimpleMulticastDelegate OnChanged;

private:
	const FTDGOwnedDocument* Find(const UTDGDocumentDefinition* Document) const;

	UPROPERTY()
	TArray<FTDGOwnedDocument> Documents;
};
