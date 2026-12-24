// Terra da Garoa

#pragma once

#include "Engine/DataAsset.h"
#include "TDGWeaponConfig.generated.h"

/**
 * Números de uma arma. Disparo e facada são o mesmo ataque com valores diferentes:
 * algo sai do corpo, percorre uma distância e atinge a primeira coisa no caminho.
 */
UCLASS(BlueprintType)
class UTDGWeaponConfig : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Ataque", meta = (ClampMin = "0"))
	float Damage = 1.f;

	/** Distância máxima, a partir do centro do corpo. */
	UPROPERTY(EditAnywhere, Category = "Ataque", meta = (ClampMin = "0", Units = "cm"))
	float Range = 1500.f;

	/** Folga lateral. Zero é uma linha, como uma bala. Uma lâmina precisa de alguns centímetros. */
	UPROPERTY(EditAnywhere, Category = "Ataque", meta = (ClampMin = "0", Units = "cm"))
	float Radius = 0.f;

	/** Quanto o golpe empurra o alvo. Cada alvo decide se cede. */
	UPROPERTY(EditAnywhere, Category = "Ataque", meta = (ClampMin = "0", Units = "cm"))
	float PushDistance = 0.f;

	/** Quanto tempo segurar o botão para este golpe sair ao soltar. Zero é um golpe sem carga. */
	UPROPERTY(EditAnywhere, Category = "Tempo", meta = (ClampMin = "0", Units = "s"))
	float ChargeTime = 0.f;

	/** Entre o comando e o golpe. */
	UPROPERTY(EditAnywhere, Category = "Tempo", meta = (ClampMin = "0", Units = "s"))
	float WindUp = 0.f;

	/** Entre o golpe e o próximo ataque, de qualquer arma. */
	UPROPERTY(EditAnywhere, Category = "Tempo", meta = (ClampMin = "0", Units = "s"))
	float Recovery = 0.6f;
};
