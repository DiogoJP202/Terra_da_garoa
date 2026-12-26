// Terra da Garoa

#pragma once

#include "Enemy/TDGEnemyRules.h"
#include "GameFramework/Character.h"
#include "TDGEnemy.generated.h"

class UTDGEnemyProfile;
class UTDGFootstepComponent;
class UTDGPortalComponent;
enum class ETDGNoiseKind : uint8;

DECLARE_MULTICAST_DELEGATE_OneParam(FTDGOnDoorFound, UTDGPortalComponent& /*Door*/);

/**
 * Corpo de uma criatura: anda, faz som e sente o que toca. Não decide nada. Quem manda
 * nele é o ATDGEnemyController.
 *
 * Aparência é assunto de classes derivadas, que reagem a ShowState.
 */
UCLASS()
class ATDGEnemy : public ACharacter
{
	GENERATED_BODY()

public:
	ATDGEnemy();

	const UTDGEnemyProfile& GetProfile() const;

	void SetSpeed(float Speed);

	/** Faz um som dela, de onde está. */
	void Cry(ETDGNoiseKind Kind);

	/**
	 * Alguém a esta distância, do centro dela à borda do corpo dele. Paredes e portas no meio
	 * protegem, e a rua também: a criatura não sai do prédio nem alcança quem saiu.
	 */
	APawn* FindSomeoneWithin(float Reach) const;

	/** Deixa os outros corpos passarem por ela, em vez de barrá-los. */
	void SetPassable(bool bPassable);

	/** Muda a pose para combinar com o estado. O corpo base não tem aparência. */
	virtual void ShowState(ETDGEnemyState State) {}

	/** Esbarrou em uma porta fechada. */
	FTDGOnDoorFound OnDoorFound;

	virtual void NotifyHit(UPrimitiveComponent* MyComp, AActor* Other, UPrimitiveComponent* OtherComp, bool bSelfMoved, FVector HitLocation, FVector HitNormal, FVector NormalImpulse, const FHitResult& Hit) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UTDGFootstepComponent> Footsteps;

	/** Sem ele, valem os números padrão. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	TObjectPtr<const UTDGEnemyProfile> Profile;
};
