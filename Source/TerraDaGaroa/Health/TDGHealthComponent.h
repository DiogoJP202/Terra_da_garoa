// Terra da Garoa

#pragma once

#include "Components/ActorComponent.h"
#include "Health/TDGHealthRules.h"
#include "TDGHealthComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FTDGHealthEvent, float, Previous, float, Now);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FTDGConditionEvent, ETDGCondition, Previous, ETDGCondition, Now);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FTDGIncapacityEvent, bool, bIncapacitated);

/**
 * Quanto alguém aguenta. Não sabe quem machuca nem o que acontece com quem morre: avisa, e quem
 * criou a situação decide.
 */
UCLASS(ClassGroup = (TDG), meta = (BlueprintSpawnableComponent))
class UTDGHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "TDG")
	float GetHealth() const { return Health; }

	UFUNCTION(BlueprintPure, Category = "TDG")
	float GetMaxHealth() const { return MaxHealth; }

	UFUNCTION(BlueprintPure, Category = "TDG")
	ETDGCondition GetCondition() const { return TDGHealthRules::GetCondition(Health / MaxHealth, Limits); }

	UFUNCTION(BlueprintPure, Category = "TDG")
	bool IsDead() const { return Health <= 0.f; }

	/** Falso, sem mudar nada, em quem já morreu. Por isso ninguém morre duas vezes. */
	bool Damage(float Amount);

	/** Falso, sem mudar nada, em quem está inteiro ou já morreu. Quem gasta um curativo confere antes. */
	bool Heal(float Amount);

	/** Ao carregar um save. É o único caminho de volta da morte. */
	void Restore(float InHealth);

	/** Alguém o segura: está no mundo, mas não age. */
	void SetHeld(bool bInHeld);

	/** Não age porque o seguram ou porque morreu. */
	UFUNCTION(BlueprintPure, Category = "TDG")
	bool IsIncapacitated() const { return bIncapacitated; }

	UPROPERTY(BlueprintAssignable, Category = "TDG")
	FTDGHealthEvent OnHealthChanged;

	UPROPERTY(BlueprintAssignable, Category = "TDG")
	FTDGConditionEvent OnConditionChanged;

	UPROPERTY(BlueprintAssignable, Category = "TDG")
	FTDGIncapacityEvent OnIncapacitated;

	virtual void OnRegister() override;

private:
	bool SetHealth(float NewHealth);
	void UpdateIncapacity();

	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "1"))
	float MaxHealth = 100.f;

	UPROPERTY(EditAnywhere, Category = "TDG")
	FTDGConditionLimits Limits;

	float Health = 100.f;
	bool bHeld = false;
	bool bIncapacitated = false;
};
