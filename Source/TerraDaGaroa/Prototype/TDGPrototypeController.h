// Terra da Garoa

#pragma once

#include "Player/TDGPlayerController.h"
#include "TDGPrototypeController.generated.h"

class UTDGPlaytestRecorder;

/** Esquemas de controle comparados no protótipo. A câmera é a mesma: fixa, por zonas (D-010). */
UENUM(BlueprintType)
enum class ETDGPrototypeSetup : uint8
{
	/** Controle de tanque. */
	A,
	/** Movimento relativo ao enquadramento. */
	B
};

/** Controller do protótipo: acrescenta a troca entre as opções e entre as miras, e o registro de playtest. */
UCLASS()
class ATDGPrototypeController : public ATDGPlayerController
{
	GENERATED_BODY()

public:
	ATDGPrototypeController();

	/** Troca a opção sem reiniciar o mapa. No meio de um percurso, interrompe a medição. */
	void SetSetup(ETDGPrototypeSetup InSetup);
	ETDGPrototypeSetup GetSetup() const { return Setup; }

	/** Alterna entre a mira pelo corpo e a trava automática, para comparar as duas. Também interrompe a medição. */
	void SetLockOn(bool bInLockOn);
	bool IsLockOn() const { return bLockOn; }

	/** Volta ao início do percurso, com todos os alvos de pé, e prepara uma medição nova. */
	void RestartRun();

	UTDGPlaytestRecorder* GetRecorder() const { return Recorder; }

protected:
	virtual void SetupInputComponent() override;
	virtual void OnPossess(APawn* InPawn) override;

private:
	void ToggleLockOn() { SetLockOn(!bLockOn); }

	/** Leva a opção e a mira escolhidas ao personagem. */
	void ApplySetup();

	/** Aplica uma escolha nova e cuida da medição em andamento. */
	void ChangeSetup();

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> SetupAAction;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> SetupBAction;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> RestartAction;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> ToggleLockAction;

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UTDGPlaytestRecorder> Recorder;

	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	ETDGPrototypeSetup Setup = ETDGPrototypeSetup::A;

	bool bLockOn = false;
	FTransform StartTransform;
};
