// Terra da Garoa

#pragma once

#include "GameFramework/PlayerController.h"
#include "TDGPlayerController.generated.h"

class ATDGCharacter;
class UInputAction;
class UInputMappingContext;
class UTDGCameraDirectorComponent;
struct FInputActionValue;

/**
 * Traduz teclas em intenção: "andar para a direita da tela", "correr". Não move o
 * personagem nem sabe como ele se move. Também é dono do diretor de câmera e avisa
 * o personagem quando a câmera corta.
 *
 * É o único que conhece os dois lados da mira: em terceira pessoa, leva ao combate o
 * ponto que a câmera mostra no centro da tela.
 */
UCLASS()
class ATDGPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ATDGPlayerController();

	UTDGCameraDirectorComponent* GetCameraDirector() const { return CameraDirector; }

	/** Ergue ou abaixa a arma do personagem, com o modo de mira que combina com a câmera atual. */
	void SetAiming(bool bAiming);

	virtual void PlayerTick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

private:
	void HandleMove(const FInputActionValue& Value);
	void HandleRun(const FInputActionValue& Value);
	void HandleLook(const FInputActionValue& Value);
	void HandleInteract();
	void HandleAim(const FInputActionValue& Value);
	void HandleAttack();

	void HandleCameraCut(float PreviousYaw, float NewYaw);

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UTDGCameraDirectorComponent> CameraDirector;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputMappingContext> InputMapping;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> RunAction;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> InteractAction;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> AimAction;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> AttackAction;

	/** Multiplica o movimento do mouse na câmera de terceira pessoa. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input", meta = (ClampMin = "0"))
	float LookSensitivity = 0.5f;

	/** Mirando, a câmera gira mais devagar para dar precisão. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input", meta = (ClampMin = "0", ClampMax = "1"))
	float AimLookScale = 0.5f;
};
