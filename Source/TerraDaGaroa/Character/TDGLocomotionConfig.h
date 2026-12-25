// Terra da Garoa

#pragma once

#include "Engine/DataAsset.h"
#include "TDGLocomotionConfig.generated.h"

/** Valores de movimento. Ficam em um Data Asset para serem ajustados sem recompilar. */
UCLASS(BlueprintType)
class UTDGLocomotionConfig : public UDataAsset
{
	GENERATED_BODY()

public:
	/** cm/s. Uma pessoa caminha a cerca de 140 e corre leve a cerca de 350. */
	UPROPERTY(EditAnywhere, Category = "Velocidade", meta = (ClampMin = "0", Units = "cm/s"))
	float WalkSpeed = 170.f;

	UPROPERTY(EditAnywhere, Category = "Velocidade", meta = (ClampMin = "0", Units = "cm/s"))
	float RunSpeed = 360.f;

	/** Passo leve: menos da metade da caminhada, em troca de quase nenhum ruído. */
	UPROPERTY(EditAnywhere, Category = "Velocidade", meta = (ClampMin = "0", Units = "cm/s"))
	float SoftSpeed = 80.f;

	UPROPERTY(EditAnywhere, Category = "Velocidade", meta = (ClampMin = "0"))
	float Acceleration = 1400.f;

	UPROPERTY(EditAnywhere, Category = "Velocidade", meta = (ClampMin = "0"))
	float BrakingDeceleration = 1800.f;

	/** Movimento relativo à câmera: graus por segundo até o corpo alinhar com a direção pedida. */
	UPROPERTY(EditAnywhere, Category = "Relativo à câmera", meta = (ClampMin = "0"))
	float TurnRate = 600.f;

	/** Depois de um corte, a direção antiga vale até o input mudar mais que este ângulo. */
	UPROPERTY(EditAnywhere, Category = "Relativo à câmera", meta = (ClampMin = "0", ClampMax = "180", Units = "deg"))
	float CutReleaseAngle = 60.f;

	/**
	 * Com a arma erguida, graus por segundo ao virar o corpo pelas teclas, nos dois
	 * esquemas. Lento de propósito: é o que permite parar em um ângulo exato.
	 */
	UPROPERTY(EditAnywhere, Category = "Mira", meta = (ClampMin = "0"))
	float AimTurnRate = 110.f;

	/** Controle de tanque: graus por segundo ao segurar esquerda ou direita. */
	UPROPERTY(EditAnywhere, Category = "Tanque", meta = (ClampMin = "0"))
	float TankTurnRate = 150.f;

	/** Controle de tanque: fração da velocidade de caminhada ao andar para trás. */
	UPROPERTY(EditAnywhere, Category = "Tanque", meta = (ClampMin = "0", ClampMax = "1"))
	float TankBackwardScale = 0.65f;
};
