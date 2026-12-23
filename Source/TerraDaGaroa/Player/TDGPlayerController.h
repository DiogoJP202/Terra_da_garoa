// Terra da Garoa

#pragma once

#include "GameFramework/PlayerController.h"
#include "TDGPlayerController.generated.h"

class ATDGCharacter;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

/**
 * Traduz teclas em intenção: "andar para a direita da tela", "correr". Não move o
 * personagem nem sabe como ele se move.
 */
UCLASS()
class ATDGPlayerController : public APlayerController
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

private:
	void HandleMove(const FInputActionValue& Value);
	void HandleRun(const FInputActionValue& Value);

	/** Para onde a visão do jogador aponta. É a referência do movimento relativo à câmera. */
	float GetViewYaw() const;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputMappingContext> InputMapping;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> RunAction;
};
