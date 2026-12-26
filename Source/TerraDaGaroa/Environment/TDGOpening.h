// Terra da Garoa

#pragma once

#include "Interaction/TDGInteractableActor.h"
#include "Persistence/TDGPersistent.h"
#include "Sound/TDGNoise.h"
#include "TDGOpening.generated.h"

class UBoxComponent;
class UTDGLockComponent;
class UTDGPersistentComponent;
class UTDGPortalComponent;

/**
 * Porta ou janela que o jogador abre e fecha, e que fica como foi deixada, a não ser que
 * tenha mola. O jeito de andar define a força: no passo leve ela é lenta e quase muda;
 * correndo, bate.
 *
 * A origem fica no centro do vão, no chão, e a folha abre para trás dela (-X). Uma
 * criatura a abre pelo UTDGPortalComponent, sem conhecer esta classe.
 *
 * Trancada, ela não abre para ninguém: o jogador ouve por quê, e a criatura escuta diante dela
 * e procura outro caminho. O som passa como sempre.
 */
UCLASS()
class ATDGOpening : public ATDGInteractableActor, public ITDGPersistent
{
	GENERATED_BODY()

public:
	ATDGOpening();

	/** Falso enquanto a folha gira e enquanto há alguém no vão, para a porta não fechar em cima dele. */
	virtual bool CanInteract() const override;
	virtual FText GetInteractionText() const override;

	/** O vão, e não a folha: aberta ou fechada, ela é usada do mesmo lugar. */
	virtual FVector GetInteractionLocation() const override;

	UTDGPortalComponent* GetPortal() const { return Portal; }
	UTDGLockComponent* GetLock() const { return Lock; }

	/** Põe uma mola, como em SpringSeconds. Usado por quem monta a porta em código. */
	void SetSpring(float Seconds) { SpringSeconds = Seconds; }

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	virtual void SaveState(FTDGObjectState& State) const override;
	virtual void LoadState(const FTDGObjectState& State) override;

protected:
	virtual FTDGInteractionResult HandleInteraction(AActor* Interactor) override;
	virtual TOptional<FTDGInteractionResult> HandleItem(AActor* Interactor, FName ItemId) override;
	virtual void BeginPlay() override;

private:
	void HandleOpenRequested(AActor* By, float Seconds);
	void HandleLockChanged();

	/** Passa para o vão o que a tranca decide: se alguém pode contar com ele no caminho. */
	void ApplyLock();

	/** Gira a folha neste tempo. O ruído sai quando o trinco mexe: no começo ao abrir, no fim ao fechar. */
	void Swing(bool bOpen, float Seconds, ETDGNoiseKind Kind, AActor* By);

	void TurnLeaf();
	void StartSpring();
	void CloseBySpring();

	void MakeNoise();

	bool IsDoorwayClear() const;

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UTDGPortalComponent> Portal;

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UTDGLockComponent> Lock;

	/** Tira o vão das rotas enquanto a porta está trancada. Não bate em nada. */
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UBoxComponent> RouteBlock;

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UTDGPersistentComponent> Persistent;

	/** Eixo da dobradiça. A malha é filha dele, precisa ter 1 m de lado, e a maçaneta dela fica em +Y. */
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<USceneComponent> Hinge;

	UPROPERTY(EditAnywhere, Category = "TDG")
	FText CloseText;

	/** Texto depois que o jogador descobre que ela não abre. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	FText ExamineText;

	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "10", Units = "cm"))
	float Width = 90.f;

	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "10", Units = "cm"))
	float Height = 210.f;

	/** Altura em que o vão começa. Uma janela tem peitoril. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0", Units = "cm"))
	float Sill = 0.f;

	/** De que lado do vão fica a dobradiça. Escolha o que não esconde o vão da câmera. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	bool bHingeOnRight = false;

	UPROPERTY(EditAnywhere, Category = "TDG", meta = (Units = "deg"))
	float OpenAngle = 95.f;

	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0.05", Units = "s"))
	float SoftSeconds = 1.f;

	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0.05", Units = "s"))
	float NormalSeconds = 0.6f;

	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0.05", Units = "s"))
	float SlamSeconds = 0.25f;

	/** Mola: quanto tempo ela fica aberta antes de se fechar sozinha. Zero é sem mola. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0", Units = "s"))
	float SpringSeconds = 0.f;

	FTimerHandle SpringTimer;

	float Angle = 0.f;
	float TargetAngle = 0.f;
	float DegreesPerSecond = 0.f;

	/** Ruído do movimento em andamento e quem o causou. */
	ETDGNoiseKind NoiseKind = ETDGNoiseKind::Door;
	TWeakObjectPtr<AActor> MovedBy;
};
