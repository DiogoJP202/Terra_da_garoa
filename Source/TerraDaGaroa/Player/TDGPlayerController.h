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

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

private:
	void HandleMove(const FInputActionValue& Value);
	void HandleRun(const FInputActionValue& Value);
	void HandleLook(const FInputActionValue& Value);
	void HandleInteract();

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

	/** Multiplica o movimento do mouse na câmera de terceira pessoa. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input", meta = (ClampMin = "0"))
	float LookSensitivity = 0.5f;
};
