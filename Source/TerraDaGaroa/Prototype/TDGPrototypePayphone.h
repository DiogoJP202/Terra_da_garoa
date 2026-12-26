// Terra da Garoa

#pragma once

#include "Prototype/TDGDialMotion.h"
#include "Prototype/TDGPrototypePhone.h"
#include "TDGPrototypePayphone.generated.h"

class APawn;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class UPointLightComponent;
class UTDGPhoneCallComponent;

/**
 * O orelhão da rua. Quem o usa vê o disco de perto e a própria mão discando.
 *
 * O corpo some durante o close, porque a câmera fica onde está a cabeça dele. A mão é uma malha
 * só, com o pivô na ponta do dedo: quem decide onde o dedo está é FTDGDialMotion. Quem cuida do
 * outro lado da linha é UTDGPhoneCallComponent.
 */
UCLASS()
class ATDGPrototypePayphone : public ATDGPrototypePhone
{
	GENERATED_BODY()

public:
	ATDGPrototypePayphone();

	/** Quantos números tem um ramal. */
	static constexpr int32 ExtensionDigits = 4;

	virtual bool CanInteract() const override { return !IsInUse(); }
	virtual FText GetInteractionText() const override;

	/** Larga o fone e devolve a câmera. Uma ligação em andamento continua, com o fone pendurado. */
	void Leave();

	/** Manda a mão discar um número. Os seguintes esperam a vez. No meio de uma ligação, desliga e começa outra. */
	void Press(int32 Digit);

	bool IsInUse() const { return User.IsValid(); }
	const FTDGDialMotion& GetMotion() const { return Motion; }
	UTDGPhoneCallComponent& GetCall() const { return *Call; }

	/** O que já foi digitado, mesmo que a mão ainda não tenha chegado lá. */
	const FString& GetTyped() const { return Typed; }

	virtual void Tick(float DeltaSeconds) override;

private:
	/** Liga ou desliga tudo o que só vale com o fone na mão: câmera, mão, teclas e ouvido. */
	void SetInUse(APawn& Body, bool bInUse);

	void BindInput();

	/** As teclas do telefone cobrem as de andar e interagir enquanto valem. */
	void SetKeys(bool bEnabled) const;

	/** Leva o disco e a mão para onde a regra diz. */
	void ShowDial();

	/** Com um UTDGPuzzleComponent no Blueprint, o número discado também é uma resposta. A ligação segue igual. */
	void TryAsAnswer();

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UTDGPhoneCallComponent> Call;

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

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputMappingContext> PhoneMapping;

	/** Do 0 ao 9. São dez ações porque, com uma só, apertar um número antes de soltar o anterior perderia o segundo. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TArray<TObjectPtr<UInputAction>> DigitActions;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> LeaveAction;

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
	FString Typed;

	/** O que o disco já completou. É este número que a central recebe. */
	FString Dialled;

	/** Todos os estalos de um uso são o mesmo barulho para quem ouve. */
	int32 DialOriginId = 0;

	FQuat HandPose = FQuat::Identity;
	TWeakObjectPtr<APawn> User;

protected:
	/** Pega o fone e chega perto do disco. */
	virtual FTDGInteractionResult HandleInteraction(AActor* Interactor) override;
	virtual void BeginPlay() override;
};
