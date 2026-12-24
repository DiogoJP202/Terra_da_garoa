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

/** O jeito de andar que o jogador pediu. Define a velocidade e a força com que ele mexe nas coisas. */
UENUM(BlueprintType)
enum class ETDGGait : uint8
{
	Soft,
	Walk,
	Run
};

/**
 * Transforma a intenção do jogador em movimento do personagem.
 *
 * Recebe input e um ângulo de visão. Não sabe de que câmera o ângulo veio. A colisão
 * e a física continuam no CharacterMovement.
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
	void SetSoftStep(bool bInSoftStep) { bSoftStep = bInSoftStep; }

	/** Com as duas teclas apertadas vale o passo leve: errar para o silêncio custa menos. */
	ETDGGait GetGait() const { return bSoftStep ? ETDGGait::Soft : (bRunning ? ETDGGait::Run : ETDGGait::Walk); }

	void SetScheme(ETDGMovementScheme InScheme);
	ETDGMovementScheme GetScheme() const { return Scheme; }

	/** Avisa que a câmera cortou, para o personagem não inverter a direção. */
	void HandleCameraCut(float PreviousYaw);

	/** Postura de mira: os pés ficam parados e o input só vira o corpo. */
	void SetAimStance(bool bInAimStance);

	/** Na postura de mira, vira o corpo para este ângulo em vez de seguir o input. Vazio devolve o controle ao input. */
	void SetFacingYaw(const TOptional<float>& InFacingYaw) { FacingYaw = InFacingYaw; }

	const FVector2D& GetMoveInput() const { return MoveInput; }

	/**
	 * Para que lado do mundo o input aponta agora. No tanque só há esquerda e direita
	 * do corpo; no relativo, é o lado da tela. Zero se não houver input.
	 */
	FVector GetWantedDirection() const;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;

private:
	const UTDGLocomotionConfig& GetConfig() const;
	void ApplyConfig();

	/** Só vira o corpo. MoveYaw é a direção de referência do input. */
	void TickAimStance(float MoveYaw, float DeltaTime);

	void TurnTowards(float Yaw, float DegreesPerSecond, float DeltaTime);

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
	bool bSoftStep = false;
	bool bAimStance = false;
	TOptional<float> FacingYaw;
};
