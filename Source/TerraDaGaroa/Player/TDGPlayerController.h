// Terra da Garoa

#pragma once

#include "GameFramework/PlayerController.h"
#include "TDGPlayerController.generated.h"

class ATDGCharacter;
class UInputAction;
class UInputMappingContext;
class UTDGCameraDirectorComponent;
class UTDGInterfaceComponent;
struct FInputActionValue;
struct FTDGFrameView;

/**
 * Traduz teclas em intenção: "andar para a direita da tela", "correr". Não move o
 * personagem nem sabe como ele se move. Também é dono do diretor de câmera e avisa
 * o personagem quando a câmera corta.
 *
 * É quem conhece a tela: converte o cursor da mira em um ponto do mundo para o combate.
 */
UCLASS()
class ATDGPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ATDGPlayerController();

	UTDGCameraDirectorComponent* GetCameraDirector() const { return CameraDirector; }
	UTDGInterfaceComponent* GetInterface() const { return Interface; }

	/** Ergue ou abaixa a arma do personagem. */
	void SetAiming(bool bAiming);

	/** Move o cursor da mira, na unidade do quadro: 1 é meia tela. Y cresce para baixo. */
	void MoveAimCursor(const FVector2D& Move) { CursorMove += Move; }

	/** O quadro que o jogador vê agora. */
	FTDGFrameView GetFrameView() const;

	virtual void PlayerTick(float DeltaTime) override;

	/** Quem escuta é o personagem, mas a esquerda e a direita são as da tela. */
	virtual void GetAudioListenerPosition(FVector& OutLocation, FVector& OutFrontDir, FVector& OutRightDir) const override;

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

private:
	/** O corpo que obedece às teclas. Nulo se não há nenhum ou se ele está preso ou caído. */
	ATDGCharacter* GetActingBody() const;

	void HandleMove(const FInputActionValue& Value);
	void HandleRun(const FInputActionValue& Value);
	void HandleSoftStep(const FInputActionValue& Value);
	void HandleInteract();
	void HandleInventory();
	void HandlePause();
	void HandleAim(const FInputActionValue& Value);
	void HandleAimCursor(const FInputActionValue& Value);
	void HandleAttack(const FInputActionValue& Value);

	/** Leva o movimento do cursor à mira do personagem. */
	void UpdateAimCursor();

	/** O que está nesta posição do quadro: um alvo, ou o plano horizontal na altura da arma. */
	FVector FindPointInFrame(const FTDGFrameView& View, const FVector2D& Position, double WeaponHeight) const;

	void HandleCameraCut(float PreviousYaw, float NewYaw);

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UTDGCameraDirectorComponent> CameraDirector;

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UTDGInterfaceComponent> Interface;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputMappingContext> InputMapping;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> RunAction;

	/** Opcional. Onde fica vazia, não há passo leve. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> SoftStepAction;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> InteractAction;

	/** Opcional. Onde fica vazia, o inventário não abre. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> InventoryAction;

	/** Opcional. Onde fica vazia, não há menu de pausa. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> PauseAction;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> AimAction;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> AttackAction;

	/** Movimento do mouse. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> AimCursorAction;

	/** Quanto do quadro o cursor anda por unidade do mouse. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input", meta = (ClampMin = "0"))
	float AimCursorSpeed = 0.015f;

	/** Movimento do cursor ainda não aplicado. */
	FVector2D CursorMove = FVector2D::ZeroVector;
};
