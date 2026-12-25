// Terra da Garoa

#pragma once

#include "Components/ActorComponent.h"
#include "TDGPhoneCallComponent.generated.h"

class ATDGPrototypeRoomPhone;
class UTDGPortalComponent;
enum class ETDGRoomPhoneState : uint8;

enum class ETDGCallState : uint8
{
	/** Fone no gancho. */
	HungUp,

	/** Linha livre, à espera do primeiro número. */
	Ready,

	/** Entre o primeiro número e o último. */
	Dialing,

	/** O outro telefone está tocando. */
	Ringing,

	/** O outro fone saiu do gancho: ouve-se aquele cômodo daqui, e daqui, aquele cômodo. */
	Open,

	/** Ramal ocupado ou que não existe, ninguém atendeu, ou a ligação caiu. */
	Busy
};

DECLARE_MULTICAST_DELEGATE_OneParam(FTDGOnCallChanged, ETDGCallState /*State*/);

/**
 * A ligação feita de um orelhão: com quem é, em que pé está e que tom se ouve no fone. Não
 * sabe de disco, de mão nem de teclas: recebe o número pronto.
 *
 * Com a ligação aberta, os dois fones são as duas pontas de uma abertura, e quem decide o que
 * passa por ela é a conta do som, como em uma porta.
 */
UCLASS(ClassGroup = (TDG))
class UTDGPhoneCallComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Os telefones que dá para chamar daqui. Só antes de o jogo começar. */
	void SetPhones(const TArray<ATDGPrototypeRoomPhone*>& InPhones) { Phones = InPhones; }

	/** Leva o fone ao ouvido. Se ele estava no gancho, abre uma linha. */
	void PickUp();

	/** Larga o fone. O que tocava continua tocando, e a linha aberta continua aberta. Fora isso, desliga. */
	void PutDown();

	/** Começa outro número. Desliga a ligação que houver. */
	void StartNumber();

	/** Com o número completo, toca o telefone desse ramal ou dá ocupado. */
	void Call(const FString& Extension);

	ETDGCallState GetState() const { return State; }

	FTDGOnCallChanged OnChanged;

protected:
	virtual void BeginPlay() override;

private:
	void HandlePhoneChanged(ETDGRoomPhoneState NewState, ATDGPrototypeRoomPhone* Phone);

	/** Desfaz a ligação com o outro telefone. */
	void Drop();

	void SetState(ETDGCallState NewState);

	/** Põe no fone o tom que combina com o estado. Fora do ouvido, nenhum. */
	void UpdateTone();

	UTDGPortalComponent& GetHandset() const;

	UPROPERTY(EditInstanceOnly, Category = "TDG")
	TArray<TObjectPtr<ATDGPrototypeRoomPhone>> Phones;

	TWeakObjectPtr<ATDGPrototypeRoomPhone> Called;
	ETDGCallState State = ETDGCallState::HungUp;
	bool bHeld = false;

	/** Número do tom no sistema de som. Zero se nenhum está soando. */
	int32 ToneId = 0;
};
