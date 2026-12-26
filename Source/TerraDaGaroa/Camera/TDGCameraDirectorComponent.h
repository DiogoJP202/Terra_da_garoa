// Terra da Garoa

#pragma once

#include "Camera/TDGZoneSelector.h"
#include "Components/ActorComponent.h"
#include "TDGCameraDirectorComponent.generated.h"

class APlayerController;
class ATDGCameraZone;

/** PreviousYaw e NewYaw são as direções das câmeras antes e depois do corte. */
DECLARE_MULTICAST_DELEGATE_TwoParams(FTDGOnCameraCut, float /*PreviousYaw*/, float /*NewYaw*/);

/**
 * Decide qual câmera do mapa o jogador vê, conforme a zona em que está. Vive no
 * PlayerController, porque a visão pertence ao jogador e sobrevive à troca de corpo.
 *
 * Não lê input e não move o personagem. Quem se importa com um corte escuta OnCameraCut.
 */
UCLASS(ClassGroup = (TDG))
class UTDGCameraDirectorComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	void EnterZone(ATDGCameraZone* Zone);
	void ExitZone(ATDGCameraZone* Zone);

	/** Corta para a câmera deste ator, para ver de perto algo que o jogador está usando. As zonas continuam sendo acompanhadas, sem cortar. */
	void EnterCloseUp(AActor& Subject);

	/** Volta à câmera da zona em que o jogador está. */
	void LeaveCloseUp();
	bool IsInCloseUp() const { return CloseUp.IsValid(); }

	/** O que o jogador está usando de perto, ou nulo. */
	AActor* GetCloseUp() const { return CloseUp.Get(); }

	/** Direção horizontal da câmera da zona atual. É a referência do movimento relativo à câmera. */
	float GetViewYaw() const;

	FTDGOnCameraCut OnCameraCut;

	/** Entrou em um close ou saiu dele. */
	FSimpleMulticastDelegate OnCloseUpChanged;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandlePawnChanged(APawn* OldPawn, APawn* NewPawn);

	/** Aplica a zona escolhida, se ela mudou. */
	void UpdateActiveZone();

	/** Troca a visão sem transição. */
	void CutTo(AActor* ViewTarget);

	APlayerController* GetPlayer() const;

	FTDGZoneSelector Selector;

	/** Zonas em que o jogador está, pelo id usado no Selector. */
	TMap<int32, TWeakObjectPtr<ATDGCameraZone>> KnownZones;

	/** Zona cuja câmera está na tela, a não ser em um close. Continua valendo se o jogador sair de todas. */
	TWeakObjectPtr<ATDGCameraZone> ActiveZone;

	/** Ator visto de perto agora, ou nulo. */
	TWeakObjectPtr<AActor> CloseUp;
};
