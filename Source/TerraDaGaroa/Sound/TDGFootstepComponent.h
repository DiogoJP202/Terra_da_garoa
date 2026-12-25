// Terra da Garoa

#pragma once

#include "Components/ActorComponent.h"
#include "Sound/TDGNoise.h"
#include "Sound/TDGStepCycle.h"
#include "TDGFootstepComponent.generated.h"

/** Um jeito de pisar, escolhido pela velocidade. */
USTRUCT(BlueprintType)
struct FTDGStride
{
	GENERATED_BODY()

	/** Velocidade em que o passo tem exatamente o comprimento abaixo. Entre dois jeitos de pisar, o comprimento é intermediário. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "1", Units = "cm/s"))
	float Speed = 170.f;

	/** Distância entre um passo e o seguinte. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "1", Units = "cm"))
	float Length = 75.f;

	/** O ruído abaixo vale até esta velocidade. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0", Units = "cm/s"))
	float MaxSpeed = 250.f;

	UPROPERTY(EditAnywhere, Category = "TDG")
	ETDGNoiseKind Kind = ETDGNoiseKind::Step;
};

/**
 * Conta os passos do dono e faz o ruído deles; parado, respira. Mede a distância percorrida
 * de verdade, então andar contra uma parede não faz barulho.
 *
 * Serve ao jogador e à criatura. A animação lê daqui em que ponto do passo o corpo está. O
 * ruído não sai dela: se saísse, trocar uma animação mudaria o que a criatura ouve.
 */
UCLASS(ClassGroup = (TDG), meta = (BlueprintSpawnableComponent))
class UTDGFootstepComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTDGFootstepComponent();

	/** Troca os passos padrão, que são os do jogador. */
	void Setup(const TArray<FTDGStride>& InStrides, float InBreathSeconds);

	/** De 0 a 1, dois passos. Ver FTDGStepCycle. */
	float GetPhase() const { return Cycle.GetPhase(); }

	/** Comprimento do passo na velocidade de agora, em cm. Zero parado. */
	float GetStride() const { return StepLength; }

	/** Andando ou girando no lugar. */
	bool IsStepping() const { return bStepping; }

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;

private:
	float FindLength(float Speed) const;
	ETDGNoiseKind FindKind(float Speed) const;
	void MakeNoise(ETDGNoiseKind Kind);

	/** Do mais lento ao mais rápido. O último vale para qualquer velocidade acima dele. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	TArray<FTDGStride> Strides;

	/** Parado, respira a cada tanto. Zero não respira. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0", Units = "s"))
	float BreathSeconds = 3.f;

	FTDGStepCycle Cycle;
	float StepLength = 0.f;
	bool bStepping = false;
	float LastYaw = 0.f;

	/** Segundos desde o último ruído. */
	float SinceNoise = 0.f;
	int32 OriginId = 0;
};
