// Terra da Garoa

#pragma once

#include "Player/TDGPlayerController.h"
#include "TDGPrototypeController.generated.h"

class UTDGPlaytestRecorder;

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

/** Controller do protótipo: acrescenta a troca entre as opções e o registro de playtest. */
UCLASS()
class ATDGPrototypeController : public ATDGPlayerController
{
	GENERATED_BODY()

public:
	ATDGPrototypeController();

	/** Troca a opção sem reiniciar o mapa. No meio de um percurso, interrompe a medição. */
	void SetSetup(ETDGPrototypeSetup InSetup);
	ETDGPrototypeSetup GetSetup() const { return Setup; }

	/** Volta ao início do percurso, com todos os alvos de pé, e prepara uma medição nova. */
	void RestartRun();

	UTDGPlaytestRecorder* GetRecorder() const { return Recorder; }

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

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> RestartAction;

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UTDGPlaytestRecorder> Recorder;

	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	ETDGPrototypeSetup Setup = ETDGPrototypeSetup::A;

	FTransform StartTransform;
};
