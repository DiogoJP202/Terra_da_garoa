// Terra da Garoa

#pragma once

#include "Player/TDGPlayerController.h"
#include "TDGPrototypeController.generated.h"

/** Combinações de câmera e controle comparadas no protótipo. */
UENUM(BlueprintType)
enum class ETDGPrototypeSetup : uint8
{
	/** Câmera fixa e controle de tanque. */
	A,
	/** Câmera fixa e movimento relativo ao enquadramento. */
	B,
	/** Terceira pessoa, como referência de comparação. */
	C
};

/** Controller do protótipo: acrescenta a troca entre as opções sem reiniciar o mapa. */
UCLASS()
class ATDGPrototypeController : public ATDGPlayerController
{
	GENERATED_BODY()

public:
	void SetSetup(ETDGPrototypeSetup InSetup);
	ETDGPrototypeSetup GetSetup() const { return Setup; }

protected:
	virtual void SetupInputComponent() override;
	virtual void OnPossess(APawn* InPawn) override;

private:
	void ApplySetup();

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> SetupAAction;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> SetupBAction;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> SetupCAction;

	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	ETDGPrototypeSetup Setup = ETDGPrototypeSetup::A;
};
