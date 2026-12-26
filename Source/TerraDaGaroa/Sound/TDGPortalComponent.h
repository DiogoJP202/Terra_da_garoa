// Terra da Garoa

#pragma once

#include "Components/SceneComponent.h"
#include "TDGPortalComponent.generated.h"

class UTDGPortalComponent;

DECLARE_MULTICAST_DELEGATE_OneParam(FTDGOnPortalChanged, UTDGPortalComponent& /*Portal*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FTDGOnOpenRequested, AActor* /*By*/, float /*Seconds*/);

/**
 * Abertura entre dois cômodos: porta, janela ou vão. Fica no centro dela, com o eixo X
 * apontando de um cômodo para o outro. Os dois são descobertos pelas caixas.
 *
 * Guarda só o estado e quanto ele cobra do som. Quem gira a folha e bloqueia a passagem
 * é o dono do componente.
 *
 * O fone de um telefone também é uma, com a diferença de que o outro lado fica longe: o que
 * soa perto de um fone sai pelo outro enquanto a linha está aberta. O eixo X dele aponta
 * para dentro do cômodo.
 */
UCLASS(ClassGroup = (TDG), meta = (BlueprintSpawnableComponent))
class UTDGPortalComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	const FText& GetDisplayName() const { return DisplayName; }

	bool IsOpen() const { return bOpen; }
	void SetOpen(bool bInOpen);

	/** Uma janela deixa o som passar, mas não uma pessoa. Uma porta trancada também. */
	bool IsWalkable() const { return bWalkable && !bLocked; }

	/** Quem a tranca e destranca avisa aqui. O som passa igual: ele nunca dependeu da fechadura. */
	void SetLocked(bool bInLocked) { bLocked = bInLocked; }

	/** Quanto ela tira de um som agora, em metros. */
	float GetLoss() const { return bOpen ? 0.f : ClosedLoss; }

	/** Usado por quem monta a abertura em código. */
	void Setup(bool bInWalkable, float InClosedLoss, bool bInOpen);

	/** Faz dela o fone de um telefone, que tira isto do som. */
	void SetupHandset(float InLoss);
	bool IsHandset() const { return bHandset; }

	/** Abre a linha entre dois fones. Quem estava ligado a um deles fica sem ninguém. */
	void Connect(UTDGPortalComponent& Other);
	void Disconnect();

	/** O fone do outro lado. Nulo sem ligação. */
	const UTDGPortalComponent* GetFarEnd() const { return FarEnd.Get(); }

	/** Pede ao dono que abra, neste tempo. É como uma criatura usa a porta sem conhecê-la. */
	void RequestOpen(AActor* By, float Seconds) { OnOpenRequested.Broadcast(By, Seconds); }

	FTDGOnPortalChanged OnChanged;
	FTDGOnOpenRequested OnOpenRequested;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(EditAnywhere, Category = "TDG")
	FText DisplayName;

	UPROPERTY(EditAnywhere, Category = "TDG")
	bool bWalkable = true;

	/** Uma porta tira 6 m do som; uma janela, 8 m. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0", Units = "m"))
	float ClosedLoss = 6.f;

	/** Um vão sem porta fica sempre aberto. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	bool bOpen = true;

	bool bLocked = false;
	bool bHandset = false;
	TWeakObjectPtr<UTDGPortalComponent> FarEnd;
};
