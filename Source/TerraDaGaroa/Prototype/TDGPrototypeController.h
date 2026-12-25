// Terra da Garoa

#pragma once

#include "Player/TDGPlayerController.h"
#include "TDGPrototypeController.generated.h"

class ATDGVisualStyleActor;
class UTDGPlaytestRecorder;
class UTDGVisualStyle;

/** Esquemas de controle comparados no protótipo. A câmera é a mesma: fixa, por zonas (D-010). */
UENUM(BlueprintType)
enum class ETDGPrototypeSetup : uint8
{
	/** Controle de tanque. */
	A,
	/** Movimento relativo ao enquadramento. */
	B
};

/** Controller do protótipo: acrescenta a troca entre opções, miras, corpos, estilos visuais e mapas, e o registro de playtest. */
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

	/** Passa ao próximo estilo visual. Não interrompe a medição: o estilo não muda as regras. */
	void NextVisualStyle();

	/** Passa ao próximo corpo do boneco de teste. Também não muda as regras. */
	void NextBody();

	/** Abre o próximo mapa da lista, com tudo no estado inicial. */
	void NextMap();

	/** Estilo em uso, ou nulo se o mapa não tiver um. */
	const UTDGVisualStyle* GetVisualStyle() const;

	UTDGPlaytestRecorder* GetRecorder() const { return Recorder; }

protected:
	virtual void BeginPlay() override;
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

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> NextStyleAction;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> NextBodyAction;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Input")
	TObjectPtr<UInputAction> NextMapAction;

	/** Mapas que a tecla percorre, na ordem. Referência leve: citar um mapa não o carrega. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	TArray<TSoftObjectPtr<UWorld>> Maps;

	/** Estilos que a tecla percorre, na ordem. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	TArray<TObjectPtr<const UTDGVisualStyle>> VisualStyles;

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UTDGPlaytestRecorder> Recorder;

	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	ETDGPrototypeSetup Setup = ETDGPrototypeSetup::A;

	TWeakObjectPtr<ATDGVisualStyleActor> StyleActor;
	bool bLockOn = false;
	FTransform StartTransform;
};
