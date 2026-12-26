// Terra da Garoa

#pragma once

#include "Engine/DataAsset.h"
#include "TDGCapturePolicy.generated.h"

/** O que acontece com quem foi pego e ainda tem vida. */
UENUM(BlueprintType)
enum class ETDGCaptureOutcome : uint8
{
	/** Ela solta e fica parada por um tempo. */
	LetGo UMETA(DisplayName = "Solta"),

	/** Não há escapatória: volta ao último ponto de registro. */
	ReturnToCheckpoint UMETA(DisplayName = "Volta ao último registro")
};

/**
 * Quanto custa ser pego neste cenário. A criatura não conhece isto: ela só agarra.
 *
 * O mapa que não usa um ATDGEncounter tem outra consequência. Nos protótipos da criatura e do
 * telefone, ser pego termina a partida (ATDGPrototypeMatch).
 */
UCLASS(BlueprintType)
class UTDGCapturePolicy : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Vida perdida cada vez. De uma vida de 100, zero só segura e assusta. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0"))
	float Damage = 40.f;

	UPROPERTY(EditAnywhere, Category = "TDG")
	ETDGCaptureOutcome Outcome = ETDGCaptureOutcome::LetGo;

	/** Por quanto tempo ela segura quem vai soltar. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0.1", Units = "s"))
	float HoldSeconds = 1.2f;

	/** Quanto ela fica parada depois de soltar. É a folga para fugir, e ela não pega ninguém antes disso. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0.5", Units = "s"))
	float GraceSeconds = 3.f;

	/** Entre ser pego pela última vez e voltar ao registro. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0.1", Units = "s"))
	float ReturnSeconds = 2.5f;
};
