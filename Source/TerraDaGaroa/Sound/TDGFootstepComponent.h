// Terra da Garoa

#pragma once

#include "Components/ActorComponent.h"
#include "Sound/TDGNoise.h"
#include "TDGFootstepComponent.generated.h"

/** Um jeito de pisar, escolhido pela velocidade. */
USTRUCT(BlueprintType)
struct FTDGStride
{
	GENERATED_BODY()

	/** Vale até esta velocidade. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0", Units = "cm/s"))
	float MaxSpeed = 0.f;

	/** Distância entre um passo e o seguinte. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "1", Units = "cm"))
	float Length = 75.f;

	UPROPERTY(EditAnywhere, Category = "TDG")
	ETDGNoiseKind Kind = ETDGNoiseKind::Step;
};

/**
 * Faz ruído conforme o dono anda e, parado, respira. Mede a distância percorrida de
 * verdade, então andar contra uma parede não faz barulho.
 *
 * Serve ao jogador e à criatura. Quando houver animação, o passo passa a sair dela.
 */
UCLASS(ClassGroup = (TDG), meta = (BlueprintSpawnableComponent))
class UTDGFootstepComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTDGFootstepComponent();

	/** Troca os passos padrão, que são os do jogador. */
	void Setup(const TArray<FTDGStride>& InStrides, float InBreathSeconds);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void MakeNoise(ETDGNoiseKind Kind);

	/** Do mais lento ao mais rápido. O último vale para qualquer velocidade acima dele. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	TArray<FTDGStride> Strides;

	/** Parado, respira a cada tanto. Zero não respira. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0", Units = "s"))
	float BreathSeconds = 3.f;

	/** Distância desde o último passo. Não zera ao parar: andar aos pedacinhos não pode ser silencioso. */
	float Walked = 0.f;
	float SinceNoise = 0.f;
	int32 OriginId = 0;
};
