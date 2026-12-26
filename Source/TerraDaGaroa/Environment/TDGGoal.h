// Terra da Garoa

#pragma once

#include "GameFramework/Actor.h"
#include "TDGGoal.generated.h"

class UBoxComponent;
class UTDGDocumentDefinition;

/**
 * O que o jogador veio buscar neste mapa e para onde precisa levar. No máximo um por mapa.
 *
 * Não guarda em que ponto a busca está: quem sabe se o papel já foi achado é a coleção do jogador,
 * e por isso não há nada aqui para salvar. Mostrar o objetivo e o final é com a interface.
 */
UCLASS()
class ATDGGoal : public AActor
{
	GENERATED_BODY()

public:
	ATDGGoal();

	/** O que falta fazer, conforme ele já tenha o papel ou não. */
	const FText& GetObjective(const AActor& Player) const;

	/** O que contar a quem termina. */
	const FText& GetEnding() const { return Ending; }

	/** Usado por quem monta o mapa em código. */
	void Setup(const UTDGDocumentDefinition& InDocument, const FVector& Extent);

	/** O jogador chegou aqui com o papel. */
	FSimpleMulticastDelegate OnReached;

protected:
	virtual void PostInitializeComponents() override;

private:
	bool IsCarriedBy(const AActor& Player) const;

	UFUNCTION()
	void HandleArrival(UPrimitiveComponent* Component, AActor* Other, UPrimitiveComponent* OtherComponent, int32 OtherBody, bool bFromSweep, const FHitResult& Hit);

	/** Onde a busca termina. */
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UBoxComponent> Area;

	UPROPERTY(EditAnywhere, Category = "TDG")
	TObjectPtr<const UTDGDocumentDefinition> Document;

	/** Objetivo de quem ainda não tem o papel. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (MultiLine = "true"))
	FText SearchObjective;

	/** Objetivo de quem já tem. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (MultiLine = "true"))
	FText ReturnObjective;

	UPROPERTY(EditAnywhere, Category = "TDG", meta = (MultiLine = "true"))
	FText Ending;
};
