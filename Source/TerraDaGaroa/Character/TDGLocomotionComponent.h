// Terra da Garoa

#pragma once

#include "Character/TDGMovementRules.h"
#include "Components/ActorComponent.h"
#include "TDGLocomotionComponent.generated.h"

class ACharacter;
class UTDGLocomotionConfig;

/** Como o input vira movimento. Independe do tipo de câmera. */
UENUM(BlueprintType)
enum class ETDGMovementScheme : uint8
{
	/** Esquerda e direita giram o corpo; frente e trás seguem a frente do personagem. */
	Tank,
	/** O input segue o enquadramento, e o corpo vira para onde anda. */
	CameraRelative
};

/**
 * Transforma a intenção do jogador em movimento do personagem.
 *
 * Recebe input e um ângulo de visão. Não sabe se o ângulo veio de uma câmera fixa
 * ou de terceira pessoa. A colisão e a física continuam no CharacterMovement.
 */
UCLASS(ClassGroup = (TDG), meta = (BlueprintSpawnableComponent))
class UTDGLocomotionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTDGLocomotionComponent();

	/** Intenção atual. Chamado a cada quadro com tecla pressionada e uma vez, com zero, ao soltar. */
	void SetMoveInput(const FVector2D& Input, float InViewYaw);

	void SetRunning(bool bInRunning) { bRunning = bInRunning; }

	void SetScheme(ETDGMovementScheme InScheme);
	ETDGMovementScheme GetScheme() const { return Scheme; }

	/** Avisa que a câmera cortou, para o personagem não inverter a direção. */
	void HandleCameraCut(float PreviousYaw);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;

private:
	const UTDGLocomotionConfig& GetConfig() const;
	void ApplyConfig();

	/** Vazio usa os valores padrão da classe, para o personagem nunca ficar parado por falta de asset. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	TObjectPtr<const UTDGLocomotionConfig> Config;

	UPROPERTY(EditAnywhere, Category = "TDG")
	ETDGMovementScheme Scheme = ETDGMovementScheme::CameraRelative;

	UPROPERTY(Transient)
	TObjectPtr<ACharacter> Character;

	FTDGCutLatch CutLatch;
	FVector2D MoveInput = FVector2D::ZeroVector;
	float ViewYaw = 0.f;
	bool bRunning = false;
};
