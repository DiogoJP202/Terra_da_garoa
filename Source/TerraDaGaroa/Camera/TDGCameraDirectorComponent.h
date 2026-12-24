// Terra da Garoa

#pragma once

#include "Camera/TDGZoneSelector.h"
#include "Components/ActorComponent.h"
#include "TDGCameraDirectorComponent.generated.h"

class APlayerController;
class ATDGCameraZone;
class ATDGFollowCamera;

/** De onde o jogador vê o jogo. Independe de como o personagem se move. */
UENUM(BlueprintType)
enum class ETDGCameraMode : uint8
{
	/** Câmeras do mapa, trocadas pelas zonas. */
	FixedZones,
	/** Câmera atrás do personagem, girada pelo jogador. */
	ThirdPerson
};

/** PreviousYaw e NewYaw são as direções das câmeras antes e depois do corte. */
DECLARE_MULTICAST_DELEGATE_TwoParams(FTDGOnCameraCut, float /*PreviousYaw*/, float /*NewYaw*/);

/**
 * Decide o que o jogador vê. Vive no PlayerController, porque a visão pertence ao
 * jogador e sobrevive à troca de corpo.
 *
 * Não lê input e não move o personagem. Quem se importa com um corte escuta OnCameraCut.
 */
UCLASS(ClassGroup = (TDG))
class UTDGCameraDirectorComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTDGCameraDirectorComponent();

	/** Troca de modo. As zonas continuam sendo acompanhadas em terceira pessoa, então voltar é imediato. */
	void SetMode(ETDGCameraMode InMode);
	ETDGCameraMode GetMode() const { return Mode; }

	void EnterZone(ATDGCameraZone* Zone);
	void ExitZone(ATDGCameraZone* Zone);

	/** Direção horizontal da visão atual. É a referência do movimento relativo à câmera. */
	float GetViewYaw() const;

	/** Aproxima a câmera de terceira pessoa. As fixas não mudam ao mirar. */
	void SetAiming(bool bAiming);

	/**
	 * O ponto do mundo sob o centro da tela. Só faz sentido em terceira pessoa: em uma
	 * câmera fixa, o centro da tela não é para onde o jogador aponta.
	 */
	FVector GetAimPoint() const;

	FTDGOnCameraCut OnCameraCut;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandlePawnChanged(APawn* OldPawn, APawn* NewPawn);

	/** Aplica a zona escolhida, se ela mudou. */
	void UpdateActiveZone();

	void StartFollowing();

	/** Troca a visão sem transição. */
	void CutTo(AActor* ViewTarget);

	APlayerController* GetPlayer() const;

	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	TSubclassOf<ATDGFollowCamera> FollowCameraClass;

	/** Criada na primeira vez em que a terceira pessoa é usada. */
	UPROPERTY(Transient)
	TObjectPtr<ATDGFollowCamera> FollowCamera;

	ETDGCameraMode Mode = ETDGCameraMode::FixedZones;

	FTDGZoneSelector Selector;

	/** Zonas em que o jogador está, pelo id usado no Selector. */
	TMap<int32, TWeakObjectPtr<ATDGCameraZone>> KnownZones;

	/** Zona cuja câmera está na tela. Continua valendo se o jogador sair de todas. */
	TWeakObjectPtr<ATDGCameraZone> ActiveZone;
};
