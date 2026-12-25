// Terra da Garoa

#pragma once

#include "Prototype/TDGDialMotion.h"
#include "Prototype/TDGPrototypePhone.h"
#include "TDGPrototypePayphone.generated.h"

class APawn;
class UCameraComponent;
class UPointLightComponent;

/**
 * O orelhão da rua. Quem o usa vê o disco de perto e a própria mão discando.
 *
 * O corpo some durante o close, porque a câmera fica onde está a cabeça dele. A mão é uma malha
 * só, com o pivô na ponta do dedo: quem decide onde o dedo está é FTDGDialMotion.
 */
UCLASS()
class ATDGPrototypePayphone : public ATDGPrototypePhone
{
	GENERATED_BODY()

public:
	ATDGPrototypePayphone();

	virtual bool CanInteract() const override { return !IsInUse(); }

	/** Pega o fone e chega perto do disco. */
	virtual void Interact(AActor* Interactor) override;

	/** Larga o telefone e devolve a câmera. */
	void Leave();

	/** Manda a mão discar um número. Os seguintes esperam a vez. */
	void Press(int32 Digit);

	bool IsInUse() const { return User.IsValid(); }
	const FTDGDialMotion& GetMotion() const { return Motion; }

	virtual void Tick(float DeltaSeconds) override;

private:
	/** Leva o disco e a mão para onde a regra diz. */
	void ShowDial();

	/** A casca e o poste. A malha principal é a frente do aparelho. */
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UStaticMeshComponent> Shell;

	/** O disco que gira, com o pivô no centro. */
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UStaticMeshComponent> Dial;

	/** A mão, com o pivô na ponta do dedo e o antebraço em +X. A rotação definida aqui é a pose. */
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UStaticMeshComponent> Hand;

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UCameraComponent> CloseUp;

	/** Ilumina o disco à noite. Sem sombra, para custar pouco. */
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UPointLightComponent> Lamp;

	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	FTDGDialPace Pace;

	/** Do centro do disco ao centro dos furos. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG", meta = (ClampMin = "1", Units = "cm"))
	float HoleRadius = 5.8f;

	/** Quanto a mão em repouso fica longe do disco. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG", meta = (ClampMin = "0", Units = "cm"))
	float HandLift = 5.f;

	/** Quanto o dedo entra no furo. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG", meta = (ClampMin = "0", Units = "cm"))
	float FingerDepth = 0.4f;

	/** Quanto o punho gira quando a mão vai do centro do disco à borda. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG", meta = (Units = "deg"))
	float HandLean = 10.f;

	FTDGDialMotion Motion;
	FQuat HandPose = FQuat::Identity;
	TWeakObjectPtr<APawn> User;

protected:
	virtual void BeginPlay() override;
};
