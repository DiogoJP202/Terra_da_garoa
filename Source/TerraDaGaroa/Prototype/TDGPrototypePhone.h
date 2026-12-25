// Terra da Garoa

#pragma once

#include "Prototype/TDGPrototypeInteractable.h"
#include "TDGPrototypePhone.generated.h"

class UTDGPortalComponent;
enum class ETDGNoiseKind : uint8;

enum class ETDGPhoneState : uint8
{
	OnHook,
	Ringing,

	/** Com o fone pendurado. Quem ligar para cá encontra ocupado. */
	OffHook
};

DECLARE_MULTICAST_DELEGATE_OneParam(FTDGOnPhoneChanged, ETDGPhoneState /*State*/);

/**
 * Telefone de um cômodo. Quando ligam para o ramal dele, toca até alguém chegar perto ou até
 * cansar. Quem chega derruba o fone, e daí em diante dá para ouvir aquele cômodo do outro
 * lado da linha, até alguém pôr o fone no gancho.
 *
 * Ele não sabe quem chegou, e a criatura não sabe o que é um telefone: ela só foi conferir um
 * barulho, como faria com qualquer outro. A origem fica na parede, com o eixo X para dentro
 * do cômodo.
 */
UCLASS()
class ATDGPrototypePhone : public ATDGPrototypeInteractable
{
	GENERATED_BODY()

public:
	ATDGPrototypePhone();

	/** Só com o fone pendurado: quem joga o põe de volta no gancho. */
	virtual bool CanInteract() const override { return State == ETDGPhoneState::OffHook; }
	virtual void Interact(AActor* Interactor) override;

	/** Alguém ligou para cá. Falso se está ocupado. */
	bool StartRinging();

	/** Quem ligou desistiu, ou ninguém atendeu. */
	void StopRinging();

	const FString& GetExtension() const { return Extension; }
	ETDGPhoneState GetState() const { return State; }

	/** Por onde a linha entra neste cômodo. */
	UTDGPortalComponent& GetHandset() const { return *Handset; }

	FTDGOnPhoneChanged OnChanged;

protected:
	virtual void BeginPlay() override;

private:
	void Ring();

	/** Procura alguém perto o bastante para derrubar o fone. */
	void NoticeSomeone();

	void SetState(ETDGPhoneState NewState);
	int32 MakeNoise(ETDGNoiseKind Kind, const AActor* Emitter, int32 OriginId = 0) const;

	/** O som entra e sai daqui, esteja o fone no gancho ou pendurado. */
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UTDGPortalComponent> Handset;

	/** A malha é definida no Blueprint, com o fone no gancho. */
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UStaticMeshComponent> HandsetMesh;

	/** Quanto o fone desce ao cair. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG", meta = (Units = "cm"))
	FVector DropOffset = FVector(4.0, 0.0, -45.0);

	/** O número que se disca para tocar aqui. */
	UPROPERTY(EditInstanceOnly, Category = "TDG")
	FString Extension;

	UPROPERTY(EditDefaultsOnly, Category = "TDG", meta = (ClampMin = "1"))
	int32 Rings = 5;

	/** Do começo de um toque ao começo do seguinte. No Brasil, é um segundo de toque e quatro de silêncio. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG", meta = (ClampMin = "0.5", Units = "s"))
	float RingInterval = 5.f;

	/** Ninguém derruba o fone antes disto, para o primeiro toque sempre se ouvir. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG", meta = (ClampMin = "0.1", Units = "s"))
	float FirstRingSeconds = 1.f;

	/** Quem chega a esta distância esbarra no fone. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG", meta = (ClampMin = "10", Units = "cm"))
	float NoticeRadius = 130.f;

	ETDGPhoneState State = ETDGPhoneState::OnHook;
	FVector OnHookPlace = FVector::ZeroVector;
	int32 RingsLeft = 0;

	/** O mesmo em todos os toques de uma ligação: para quem ouve, é um barulho só. */
	int32 RingOriginId = 0;

	FTimerHandle RingTimer;
	FTimerHandle NoticeTimer;
};
