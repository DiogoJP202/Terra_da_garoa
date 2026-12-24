// Terra da Garoa

#include "Combat/TDGCombatComponent.h"

#include "Character/TDGLocomotionComponent.h"
#include "Combat/TDGAimRules.h"
#include "Combat/TDGCombatTarget.h"
#include "Combat/TDGWeaponConfig.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Targeting/TDGTargetRules.h"
#include "TerraDaGaroa.h"

UTDGCombatComponent::UTDGCombatComponent()
{
	// O Tick só fica ligado com a arma erguida ou um golpe em andamento.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UTDGCombatComponent::BeginPlay()
{
	Super::BeginPlay();

	// O corpo vira no mesmo quadro em que o combate decide para onde.
	Locomotion = GetOwner()->FindComponentByClass<UTDGLocomotionComponent>();
	check(Locomotion);
	Locomotion->AddTickPrerequisiteComponent(this);
}

void UTDGCombatComponent::SetWeapons(const UTDGWeaponConfig* InRanged, const UTDGWeaponConfig* InMelee)
{
	RangedWeapon = InRanged;
	MeleeWeapon = InMelee;
}

void UTDGCombatComponent::SetAimMode(ETDGAimMode InAimMode)
{
	if (AimMode != InAimMode)
	{
		SetAiming(false);
		AimMode = InAimMode;
	}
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

		// Uma tecla que já vinha pressionada é de andar, não um pedido de troca.
		LastMoveInput = Locomotion->GetMoveInput();
		LockedTarget = AimMode == ETDGAimMode::LockOn ? FindTargetAhead() : nullptr;
		AimPoint = GetWeaponLocation() + GetOwner()->GetActorForwardVector() * 1000.0;
	}
	else
	{
		State.Lower();
		LockedTarget = nullptr;
	}
	Locomotion->SetAimStance(bInAiming);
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

	if (State.IsAiming())
	{
		UpdateAim();
	}
	if (State.Advance(DeltaTime))
	{
		Strike();
	}
	if (State.IsIdle())
	{
		SetComponentTickEnabled(false);
	}
}

void UTDGCombatComponent::UpdateAim()
{
	if (AimMode == ETDGAimMode::LockOn)
	{
		UpdateLock();
	}

	const AActor* Target = LockedTarget.Get();
	if (AimMode == ETDGAimMode::LockOn && !Target)
	{
		Locomotion->SetFacingYaw({});
		return;
	}
	const FVector Point = Target ? Target->GetTargetLocation(GetOwner()) : AimPoint;
	Locomotion->SetFacingYaw(static_cast<float>((Point - GetWeaponLocation()).Rotation().Yaw));
}

void UTDGCombatComponent::UpdateLock()
{
	const ITDGCombatTarget* Current = Cast<ITDGCombatTarget>(LockedTarget.Get());
	if (!Current || !Current->CanBeTargeted() || !HasLineOfFire(*LockedTarget))
	{
		LockedTarget = nullptr;
	}

	const FVector2D Input = Locomotion->GetMoveInput();
	if (TDGAimRules::IsNewPress(LastMoveInput, Input))
	{
		if (AActor* Next = FindTargetOnSide(Locomotion->GetWantedDirection()))
		{
			LockedTarget = Next;
			State.Raise(SwitchTime);
		}
	}
	else if (!LockedTarget.IsValid() && Input.IsNearlyZero() && !LastMoveInput.IsNearlyZero())
	{
		// Sem alvo, o jogador virou o corpo e soltou a tecla: é para lá que ele quer mirar.
		LockedTarget = FindTargetAhead();
	}
	LastMoveInput = Input;
}

AActor* UTDGCombatComponent::FindTargetAhead() const
{
	const FVector Origin = GetWeaponLocation();
	const FVector Forward = GetOwner()->GetActorForwardVector();
	const float Range = RangedWeapon ? RangedWeapon->Range : 0.f;
	return FindBestTarget([&](const FVector& Location)
	{
		return TDGTargetRules::Score(Origin, Forward, Location, Range, LockAngle);
	});
}

AActor* UTDGCombatComponent::FindTargetOnSide(const FVector& WantedDirection) const
{
	const FVector Origin = GetWeaponLocation();
	const AActor* Current = LockedTarget.Get();
	const FVector CurrentDirection = Current ? Current->GetTargetLocation(GetOwner()) - Origin : GetOwner()->GetActorForwardVector();
	return FindBestTarget([&](const FVector& Location)
	{
		return TDGAimRules::SideScore(CurrentDirection, Location - Origin, WantedDirection);
	});
}

AActor* UTDGCombatComponent::FindBestTarget(TFunctionRef<float(const FVector&)> Score) const
{
	if (!RangedWeapon)
	{
		return nullptr;
	}

	// Uma busca pontual, ao erguer a arma ou pedir outro alvo. Não roda a cada quadro.
	TArray<FOverlapResult> Nearby;
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(TDGFindTarget), false, GetOwner());
	GetWorld()->OverlapMultiByObjectType(Nearby, GetWeaponLocation(), FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldDynamic), FCollisionShape::MakeSphere(RangedWeapon->Range), Query);

	AActor* Best = nullptr;
	float BestScore = 0.f;
	for (const FOverlapResult& Overlap : Nearby)
	{
		AActor* Actor = Overlap.GetActor();
		const ITDGCombatTarget* Target = Cast<ITDGCombatTarget>(Actor);
		if (!Target || !Target->CanBeTargeted())
		{
			continue;
		}

		// A busca encontra o ator por qualquer parte dele. O que vale é o ponto a mirar.
		const FVector Location = Actor->GetTargetLocation(GetOwner());
		if (FVector::Dist2D(Location, GetWeaponLocation()) > RangedWeapon->Range)
		{
			continue;
		}

		// O traçado é a parte cara, então só acontece para quem já venceria.
		const float Value = Score(Location);
		if (Value > BestScore && HasLineOfFire(*Actor))
		{
			Best = Actor;
			BestScore = Value;
		}
	}
	return Best;
}

bool UTDGCombatComponent::HasLineOfFire(const AActor& Target) const
{
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(TDGLineOfFire), false, GetOwner());
	FHitResult Hit;
	const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, GetWeaponLocation(), Target.GetTargetLocation(GetOwner()), ECC_Visibility, Query);
	return !bHit || Hit.GetActor() == &Target;
}

void UTDGCombatComponent::Strike()
{
	FTDGAttackResult Result;
	Result.bAimed = ActiveWeapon == RangedWeapon;
	Result.LockedTarget = LockedTarget;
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
	const FVector Forward = GetOwner()->GetActorForwardVector();
	if (ActiveWeapon != RangedWeapon)
	{
		return Forward; // A facada sai para onde o corpo está virado, em qualquer câmera.
	}

	const AActor* Target = LockedTarget.Get();
	if (AimMode == ETDGAimMode::LockOn && !Target)
	{
		return Forward;
	}
	const FVector Point = Target ? Target->GetTargetLocation(GetOwner()) : AimPoint;
	return (Point - GetWeaponLocation()).GetSafeNormal(UE_SMALL_NUMBER, Forward);
}
