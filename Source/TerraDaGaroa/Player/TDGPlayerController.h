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
 */
UCLASS()
class ATDGPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ATDGPlayerController();

	UTDGCameraDirectorComponent* GetCameraDirector() const { return CameraDirector; }

	/** Ergue ou abaixa a arma do personagem. */
	void SetAiming(bool bAiming);

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

private:
	void HandleMove(const FInputActionValue& Value);
	void HandleRun(const FInputActionValue& Value);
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
	TObjectPtr<UInputAction> InteractAction;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> AimAction;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> AttackAction;
};
