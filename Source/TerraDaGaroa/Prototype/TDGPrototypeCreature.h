// Terra da Garoa

#pragma once

#include "Enemy/TDGEnemy.h"
#include "TDGPrototypeCreature.generated.h"

class UStaticMeshComponent;

/**
 * A criatura em caixas: tronco, cabeça e braços que mudam de pose conforme o estado.
 * A pose troca de uma vez, sem animação, para o jogador ler de longe o que ela vai fazer.
 */
UCLASS()
class ATDGPrototypeCreature : public ATDGEnemy
{
	GENERATED_BODY()

public:
	ATDGPrototypeCreature();

	virtual void ShowState(ETDGEnemyState State) override;

private:
	USceneComponent* CreateJoint(FName Name, USceneComponent* Parent, const FVector& Location);

	/** Malha de 1 m de lado, que o Blueprint define. Só visual: quem colide é a cápsula. */
	UStaticMeshComponent* CreateBox(FName Name, USceneComponent* Parent, const FVector& Center, const FVector& Size);

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<USceneComponent> Waist;

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<USceneComponent> Neck;

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<USceneComponent> Shoulders;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TDG", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> Legs;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TDG", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> Torso;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TDG", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> Head;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TDG", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> LeftArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TDG", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> RightArm;
};
