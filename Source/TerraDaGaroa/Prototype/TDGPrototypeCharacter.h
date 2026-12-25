// Terra da Garoa

#pragma once

#include "Character/TDGCharacter.h"
#include "TDGPrototypeCharacter.generated.h"

class USkeletalMesh;
class UStaticMeshComponent;
class UTDGFootstepComponent;
struct FTDGAttackResult;

/** Um dos corpos que o boneco de teste pode usar. */
USTRUCT(BlueprintType)
struct FTDGPrototypeBody
{
	GENERATED_BODY()

	/** Completa a frase "Corpo:" na tela. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	FText DisplayName;

	/** Todos usam o mesmo esqueleto, e por isso as mesmas animações. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	TObjectPtr<USkeletalMesh> Mesh;
};

/**
 * Personagem provisório: um boneco que respira, anda, corre, agacha e mira. A malha e o
 * Animation Blueprint são definidos no Blueprint. A arma fica na mão dele; a lâmina e o
 * rastro do tiro aparecem e somem no lugar das animações que ainda não existem.
 */
UCLASS()
class ATDGPrototypeCharacter : public ATDGCharacter
{
	GENERATED_BODY()

public:
	ATDGPrototypeCharacter();

	/** Passa ao próximo corpo da lista, para comparar os dois. A animação continua de onde estava. */
	void NextBody();

	/** Nome do corpo em uso. Vazio se ele não estiver na lista. */
	FText GetBodyName() const;

protected:
	virtual void BeginPlay() override;

private:
	void HandleAimChanged(bool bAiming);
	void HandleAttack(const FTDGAttackResult& Result);

	/** Só visual: não colide, não faz sombra e começa escondida. */
	UStaticMeshComponent* CreateEffectMesh(FName Name);

	/** Posição do corpo em uso na lista, ou INDEX_NONE. */
	int32 FindBody() const;

	/** Corpos que a tecla percorre, na ordem. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	TArray<FTDGPrototypeBody> Bodies;

	/** Dá o ponto do passo à animação. Só faz ruído nos mapas que têm a criatura. */
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UTDGFootstepComponent> Footsteps;

	/** Visível com a arma erguida, na mão direita. O tiro continua saindo do eixo do corpo. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TDG", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> Weapon;

	/** Visível por um instante na facada. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TDG", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> Blade;

	/** Linha do disparo, do corpo até onde ele parou. A malha deve ter 1 m de lado. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TDG", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> Tracer;

	FTimerHandle BladeTimer;
	FTimerHandle TracerTimer;
};
