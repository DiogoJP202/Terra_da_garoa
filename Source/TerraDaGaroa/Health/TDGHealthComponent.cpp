// Terra da Garoa

#include "Health/TDGHealthComponent.h"

void UTDGHealthComponent::OnRegister()
{
	Super::OnRegister();
	if (!HasBegunPlay())
	{
		Health = MaxHealth;
	}
}

bool UTDGHealthComponent::Damage(float Amount)
{
	return Amount > 0.f && !IsDead() && SetHealth(Health - Amount);
}

bool UTDGHealthComponent::Heal(float Amount)
{
	return Amount > 0.f && !IsDead() && SetHealth(Health + Amount);
}

void UTDGHealthComponent::Restore(float InHealth)
{
	// Não existe save de quem morreu. Se um arquivo disser que existe, ele volta por um fio.
	bHeld = false;
	SetHealth(FMath::Max(1.f, InHealth));
	UpdateIncapacity();
}

bool UTDGHealthComponent::SetHealth(float NewHealth)
{
	const float Previous = Health;
	const ETDGCondition Before = GetCondition();
	Health = FMath::Clamp(NewHealth, 0.f, MaxHealth);
	if (Health == Previous)
	{
		return false;
	}
	OnHealthChanged.Broadcast(Previous, Health);
	if (GetCondition() != Before)
	{
		OnConditionChanged.Broadcast(Before, GetCondition());
	}
	UpdateIncapacity();
	return true;
}

void UTDGHealthComponent::SetHeld(bool bInHeld)
{
	bHeld = bInHeld;
	UpdateIncapacity();
}

void UTDGHealthComponent::UpdateIncapacity()
{
	const bool bNow = bHeld || IsDead();
	if (bIncapacitated != bNow)
	{
		bIncapacitated = bNow;
		OnIncapacitated.Broadcast(bNow);
	}
}
