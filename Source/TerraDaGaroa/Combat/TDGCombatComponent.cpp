// Terra da Garoa

#include "Combat/TDGCombatComponent.h"

#include "Combat/TDGCombatTarget.h"
#include "Combat/TDGWeaponConfig.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "TerraDaGaroa.h"

UTDGCombatComponent::UTDGCombatComponent()
{
	// O Tick só fica ligado com a arma erguida ou um golpe em andamento.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UTDGCombatComponent::SetWeapons(const UTDGWeaponConfig* InRanged, const UTDGWeaponConfig* InMelee)
{
	RangedWeapon = InRanged;
	MeleeWeapon = InMelee;
}

void UTDGCombatComponent::SetAiming(bool bInAiming)
{
	if (State.IsAiming() == bInAiming)
	{
		return;
	}

	if (bInAiming)
	{
		State.Raise(RaiseTime);
		SetComponentTickEnabled(true);
	}
	else
	{
		State.Lower();
	}
	OnAimChanged.Broadcast(bInAiming);
}

void UTDGCombatComponent::Attack()
{
	const UTDGWeaponConfig* Weapon = State.IsAiming() ? RangedWeapon : MeleeWeapon;
	if (!Weapon)
	{
		UE_LOG(LogTDG, Error, TEXT("%s está sem os assets de arma. Use o Blueprint derivado, não a classe C++."), *GetOwner()->GetName());
		return;
	}
	if (State.Request(Weapon->WindUp, Weapon->Recovery))
	{
		ActiveWeapon = Weapon;
		SetComponentTickEnabled(true);
	}
}

void UTDGCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (State.Advance(DeltaTime))
	{
		Strike();
	}
	if (State.IsIdle())
	{
		SetComponentTickEnabled(false);
	}
}

void UTDGCombatComponent::Strike()
{
	FTDGAttackResult Result;
	Result.bAimed = ActiveWeapon == RangedWeapon;
	Result.Start = GetWeaponLocation();

	// O raio faz parte do alcance: a ponta da lâmina não passa dele.
	const FVector Direction = GetAttackDirection();
	const float Radius = ActiveWeapon->Radius;
	Result.End = Result.Start + Direction * FMath::Max(1.f, ActiveWeapon->Range - Radius);

	// Mesmo canal da interação: o que esconde um objeto também para um golpe.
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(TDGAttack), false, GetOwner());
	FHitResult Hit;
	const bool bHit = Radius > 0.f
		? GetWorld()->SweepSingleByChannel(Hit, Result.Start, Result.End, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(Radius), Query)
		: GetWorld()->LineTraceSingleByChannel(Hit, Result.Start, Result.End, ECC_Visibility, Query);

	if (AActor* HitActor = bHit ? Hit.GetActor() : nullptr)
	{
		// Antes do dano, porque ele pode derrubar o alvo.
		const ITDGCombatTarget* Target = Cast<ITDGCombatTarget>(HitActor);
		Result.bHitTarget = Target && Target->CanBeTargeted();
		Result.End = Hit.ImpactPoint;

		UGameplayStatics::ApplyPointDamage(HitActor, ActiveWeapon->Damage, Direction, Hit, GetOwner()->GetInstigatorController(), GetOwner(), nullptr);
	}
	OnAttack.Broadcast(Result);
}

FVector UTDGCombatComponent::GetWeaponLocation() const
{
	// No eixo do corpo e não na ponta da arma: encostado na parede, a ponta já
	// estaria do outro lado, e o tiro a atravessaria.
	return GetOwner()->GetActorLocation() + FVector(0.0, 0.0, WeaponHeight);
}

FVector UTDGCombatComponent::GetAttackDirection() const
{
	return GetOwner()->GetActorForwardVector();
}
