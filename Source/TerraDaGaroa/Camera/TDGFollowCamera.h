// Terra da Garoa

#pragma once

#include "GameFramework/Actor.h"
#include "TDGFollowCamera.generated.h"

class UCameraComponent;
class USpringArmComponent;

/**
 * Câmera de terceira pessoa em um ator próprio, para o personagem não ter câmera.
 *
 * O dono é o PlayerController: a rotação vem dele e a posição vem do corpo seguido.
 */
UCLASS()
class ATDGFollowCamera : public AActor
{
	GENERATED_BODY()

public:
	ATDGFollowCamera();

	/** Passa a seguir o corpo. Nulo desliga a câmera. */
	void Follow(APawn* Target);

	float GetMinPitch() const { return MinPitch; }
	float GetMaxPitch() const { return MaxPitch; }
	float GetInitialPitch() const { return InitialPitch; }

	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<USpringArmComponent> Arm;

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UCameraComponent> Camera;

	/** Altura do ponto seguido, a partir do centro do corpo. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG", meta = (Units = "cm"))
	float TargetHeight = 55.f;

	UPROPERTY(EditDefaultsOnly, Category = "TDG", meta = (Units = "deg"))
	float MinPitch = -55.f;

	UPROPERTY(EditDefaultsOnly, Category = "TDG", meta = (Units = "deg"))
	float MaxPitch = 35.f;

	UPROPERTY(EditDefaultsOnly, Category = "TDG", meta = (Units = "deg"))
	float InitialPitch = -12.f;
};
