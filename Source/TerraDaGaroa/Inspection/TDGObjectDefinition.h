// Terra da Garoa

#pragma once

#include "Data/TDGDefinition.h"
#include "TDGObjectDefinition.generated.h"

class UStaticMesh;
class UTDGDocumentDefinition;

/**
 * Algo escrito, gravado ou escondido em um objeto, que só se vê do lado certo. A folga é grande de
 * propósito: a descoberta está em lembrar de virar o objeto, e não em acertar um ângulo.
 */
USTRUCT()
struct FTDGInspectionPoint
{
	GENERATED_BODY()

	/** Para onde esta face aponta, no espaço da malha. A frente dos objetos é +X. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	FVector Facing = FVector(-1.0, 0.0, 0.0);

	/** O quanto ela pode estar virada para o lado e ainda ser lida. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "5", ClampMax = "85", Units = "deg"))
	float MaxAngle = 40.f;

	/** De quão perto é preciso olhar. Em 1, o objeto inteiro cabe na tela. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "1", ClampMax = "3"))
	float MinZoom = 1.4f;

	/** O que o jogador lê quando olha do jeito certo. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (MultiLine = "true"))
	FText Finding;

	/** A anotação que ele pode fazer. Sem ela, há só o que ler. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	TObjectPtr<UTDGDocumentDefinition> Reveals;
};

/** Um objeto que dá para olhar de perto. Serve ao que o jogador leva e ao que fica no cenário. */
UCLASS()
class UTDGObjectDefinition : public UTDGDefinition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TDG")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TDG", meta = (MultiLine = "true"))
	FText Description;

	/** O objeto no mundo e na inspeção. Vazio, não pode ser examinado. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TDG")
	TObjectPtr<UStaticMesh> Mesh;

	/** Como ele aparece ao ser examinado. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG|Inspection")
	FRotator StartRotation = FRotator::ZeroRotator;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Inspection")
	TArray<FTDGInspectionPoint> Points;
};
