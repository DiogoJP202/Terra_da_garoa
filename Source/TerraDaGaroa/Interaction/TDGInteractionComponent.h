// Terra da Garoa

#pragma once

#include "Components/SphereComponent.h"
#include "TDGInteractionComponent.generated.h"

struct FTDGInteractionResult;

DECLARE_MULTICAST_DELEGATE_TwoParams(FTDGOnInteracted, AActor& /*Target*/, const FTDGInteractionResult&);

/**
 * Descobre com o que o personagem pode interagir e escolhe um único alvo.
 *
 * A esfera só junta candidatos, por eventos de overlap. A escolha entre eles roda
 * em um timer que existe apenas enquanto há candidatos por perto.
 */
UCLASS(ClassGroup = (TDG), meta = (BlueprintSpawnableComponent))
class UTDGInteractionComponent : public USphereComponent
{
	GENERATED_BODY()

public:
	UTDGInteractionComponent();

	/** Interage com o alvo selecionado. Falso se não houver alvo. */
	bool TryInteract();

	/** Usa um item no alvo selecionado. Vazio se não houver alvo ou se ele não tiver o que fazer com o item. */
	TOptional<FTDGInteractionResult> TryUseItem(FName ItemId);

	/** Alvo selecionado agora, ou nulo. */
	AActor* GetFocus() const { return Focus.Get(); }

	/** Uma interação aconteceu ou foi recusada. É por aqui que a interface sabe o que mostrar. */
	FTDGOnInteracted OnInteracted;

	/** Mudou o alvo, ou o que se pode fazer com ele. */
	FSimpleMulticastDelegate OnFocusChanged;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void OnSphereBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnSphereEnd(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	void AddCandidate(AActor* Actor);
	void UpdateFocus();
	void SetFocus(AActor* NewFocus);

	/** Falso se houver uma parede ou outro objeto entre o personagem e o alvo. */
	bool IsReachable(const AActor& Target, const FVector& TargetLocation) const;

	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0", Units = "cm"))
	float MaxDistance = 150.f;

	/** Meia abertura do cone à frente do corpo. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0", ClampMax = "180", Units = "deg"))
	float MaxAngle = 65.f;

	/** Diferença de altura entre o peito e o objeto. Impede que se alcance o andar de cima por um vão. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0", Units = "cm"))
	float MaxHeight = 140.f;

	/**
	 * Vantagem do alvo atual, na nota, no alcance e no ângulo. Sem ela, entre dois objetos
	 * vizinhos o destaque pularia de um para o outro a cada passo.
	 */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0", ClampMax = "0.5"))
	float FocusSlack = 0.1f;

	/** Dez vezes por segundo é imperceptível para quem joga e barato para a CPU. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0.02", Units = "s"))
	float UpdateInterval = 0.1f;

	TArray<TWeakObjectPtr<AActor>> Candidates;
	TWeakObjectPtr<AActor> Focus;
	FTimerHandle UpdateTimer;
};
