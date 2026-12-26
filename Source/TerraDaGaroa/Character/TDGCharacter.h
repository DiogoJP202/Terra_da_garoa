// Terra da Garoa

#pragma once

#include "GameFramework/Character.h"
#include "TDGCharacter.generated.h"

class UTDGCombatComponent;
class UTDGDocumentsComponent;
class UTDGHealthComponent;
class UTDGInteractionComponent;
class UTDGInventoryComponent;
class UTDGLocomotionComponent;

/**
 * Corpo do jogador. Só reúne componentes: cada comportamento vive no seu.
 * Não tem câmera, porque a visão pertence ao jogador e não ao corpo.
 */
UCLASS()
class ATDGCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ATDGCharacter();

	UTDGLocomotionComponent* GetLocomotion() const { return Locomotion; }
	UTDGInteractionComponent* GetInteraction() const { return Interaction; }
	UTDGCombatComponent* GetCombat() const { return Combat; }
	UTDGInventoryComponent* GetInventory() const { return Inventory; }
	UTDGDocumentsComponent* GetDocuments() const { return Documents; }
	UTDGHealthComponent* GetHealth() const { return Health; }

	/**
	 * Larga todas as teclas: para, deixa de correr, abaixa a arma e desiste da facada. Quem tira o
	 * controle do jogador chama isto, porque o aviso de que ele soltou a tecla não vai chegar.
	 */
	void ReleaseControls();

	virtual void PossessedBy(AController* NewController) override;
	virtual void UnPossessed() override;

protected:
	virtual void BeginPlay() override;

private:
	/** Quem está preso ou caído larga tudo e não sai do lugar. */
	UFUNCTION()
	void HandleIncapacitated(bool bIncapacitated);

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UTDGLocomotionComponent> Locomotion;

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UTDGInteractionComponent> Interaction;

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UTDGCombatComponent> Combat;

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UTDGInventoryComponent> Inventory;

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UTDGDocumentsComponent> Documents;

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UTDGHealthComponent> Health;
};
