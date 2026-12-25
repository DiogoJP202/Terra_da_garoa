// Terra da Garoa

#pragma once

#include "Prototype/TDGPrototypeInteractable.h"
#include "TDGPrototypePhone.generated.h"

class UTDGPortalComponent;
enum class ETDGNoiseKind : uint8;

enum class ETDGHandsetPlace : uint8
{
	OnHook,

	/** No ouvido de alguém, fora do gancho e fora da vista. */
	InHand,
	Hanging
};

/**
 * O que os telefones do protótipo têm em comum: o aparelho, o fone que sai do gancho e o lugar
 * por onde o som entra e sai.
 */
UCLASS(Abstract)
class ATDGPrototypePhone : public ATDGPrototypeInteractable
{
	GENERATED_BODY()

public:
	ATDGPrototypePhone();

	virtual void SetFocused(bool bFocused) override;

	/** Por onde a linha entra neste cômodo. */
	UTDGPortalComponent& GetHandset() const { return *Handset; }

protected:
	void MoveHandset(ETDGHandsetPlace Place);

	/** Todo som de um telefone sai do fone. */
	int32 MakeNoise(ETDGNoiseKind Kind, const AActor* Emitter, int32 OriginId = 0) const;

	/** O som entra e sai daqui, esteja o fone onde estiver. O eixo X aponta para dentro do cômodo. */
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UTDGPortalComponent> Handset;

	/** As malhas do fone no gancho e do fone pendurado pelo fio são definidas no Blueprint. */
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UStaticMeshComponent> HookedMesh;

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UStaticMeshComponent> HangingMesh;
};
