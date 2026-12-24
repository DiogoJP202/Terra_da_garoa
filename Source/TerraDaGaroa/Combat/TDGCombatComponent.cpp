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

namespace
{
	/** Onde o ponto da mira começa. Perto, para aparecer no quadro com o corpo. */
	constexpr double AimStartDistance = 300.0;

	/** Mais perto que isto, um movimento mínimo do cursor viraria a mira inteira. */
	constexpr double AimMinDistance = 60.0;
}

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

void UTDGCombatComponent::SetWeapons(const UTDGWeaponConfig* InRanged, const UTDGWeaponConfig* InMelee, const UTDGWeaponConfig* InHeavyMelee)
{
	RangedWeapon = InRanged;
	MeleeWeapon = InMelee;
	HeavyMeleeWeapon = InHeavyMelee;
}

void UTDGCombatComponent::SetAimMode(ETDGAimMode InAimMode)
{
	if (AimMode != InAimMode)
	{
		SetAiming(false);
		AimMode = InAimMode;
	}
}

void UTDGCombatComponent::SetAimPoint(const FVector& Point)
{
	const FVector Path = Point - GetWeaponLocation();
	const double BodyYaw = GetOwner()->GetActorRotation().Yaw;
	AimOffset = TDGAimRules::LimitAim(BodyYaw, Path, AimSideLimit, AimHeightLimit);

	// Fora do limite, vale o ponto da borda mais próximo do pedido: o cursor desliza
	// por ela em vez de saltar.
	const FVector Side = FRotator(0.0, BodyYaw + AimOffset.Yaw, 0.0).Vector();
	AimDistance = FMath::Clamp(FVector::DotProduct(Path, Side), AimMinDistance, RangedWeapon ? FMath::Max<double>(AimMinDistance, RangedWeapon->Range) : AimStartDistance);
}

FVector UTDGCombatComponent::GetAimPoint() const
{
	const FRotator Aim(AimOffset.Pitch, GetOwner()->GetActorRotation().Yaw + AimOffset.Yaw, 0.0);

	// A distância é medida no chão. Com a mira inclinada, o caminho até o ponto é maior.
	return GetWeaponLocation() + Aim.Vector() * (AimDistance / FMath::Cos(FMath::DegreesToRadians(AimOffset.Pitch)));
}

FTDGAttackResult UTDGCombatComponent::PreviewShot() const
{
	FHitResult Hit;
	return RangedWeapon ? TraceAttack(*RangedWeapon, Hit) : FTDGAttackResult();
}

void UTDGCombatComponent::SetAiming(bool bInAiming)
{
	// Erguer a arma desiste da facada. Baixar também, para reiniciar limpar tudo.
	bCharging = false;
	if (State.IsAiming() == bInAiming)
	{
		return;
	}

	if (bInAiming)
	{
		State.Raise(RaiseTime);
		SetComponentTickEnabled(true);

		// A mira começa reta, seja onde for que o cursor tenha parado da última vez.
		AimOffset = FRotator::ZeroRotator;
		AimDistance = AimStartDistance;

		if (AimMode == ETDGAimMode::LockOn)
		{
			// Uma tecla que já vinha pressionada é de andar, não um pedido de troca.
			LastMoveInput = Locomotion->GetMoveInput();
			LockedTarget = FindTargetAhead();
		}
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
	if (State.IsAiming())
	{
		RequestAttack(RangedWeapon);
		return;
	}

	// Só ao soltar dá para saber se foi um toque ou uma carga.
	bCharging = true;
	HeldTime = 0.f;
	SetComponentTickEnabled(true);
}

void UTDGCombatComponent::ReleaseAttack()
{
	if (bCharging)
	{
		bCharging = false;
		RequestAttack(HeavyMeleeWeapon && HeldTime >= HeavyMeleeWeapon->ChargeTime ? HeavyMeleeWeapon : MeleeWeapon);
	}
}

float UTDGCombatComponent::GetCharge() const
{
	return bCharging && HeavyMeleeWeapon ? FMath::Min(1.f, HeldTime / FMath::Max(HeavyMeleeWeapon->ChargeTime, UE_KINDA_SMALL_NUMBER)) : 0.f;
}

void UTDGCombatComponent::RequestAttack(const UTDGWeaponConfig* Weapon)
{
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

	if (State.IsAiming() && AimMode == ETDGAimMode::LockOn)
	{
		UpdateLockOn();
	}
	if (State.Advance(DeltaTime))
	{
		Strike();
	}
	if (bCharging && State.CanRequest())
	{
		// A recuperação do golpe anterior não carrega o próximo. Senão bastaria nunca
		// soltar o botão para a facada forte ser sempre a melhor escolha.
		HeldTime += DeltaTime;
	}
	if (State.IsIdle() && !bCharging)
	{
		SetComponentTickEnabled(false);
	}
}

void UTDGCombatComponent::UpdateLockOn()
{
	UpdateLockedTarget();

	const AActor* Target = LockedTarget.Get();
	if (!Target)
	{
		Locomotion->SetFacingYaw({}); // Sem alvo, quem vira o corpo é o direcional.
		return;
	}
	const FVector ToTarget = Target->GetTargetLocation(GetOwner()) - GetWeaponLocation();
	Locomotion->SetFacingYaw(static_cast<float>(ToTarget.Rotation().Yaw));
}

void UTDGCombatComponent::UpdateLockedTarget()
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
	FHitResult Hit;
	const FTDGAttackResult Result = TraceAttack(*ActiveWeapon, Hit);
	if (AActor* HitActor = Hit.GetActor())
	{
		const FVector Direction = (Hit.TraceEnd - Hit.TraceStart).GetSafeNormal();
		UGameplayStatics::ApplyPointDamage(HitActor, ActiveWeapon->Damage, Direction, Hit, GetOwner()->GetInstigatorController(), GetOwner(), nullptr);

		ITDGCombatTarget* Target = Cast<ITDGCombatTarget>(HitActor);
		if (Target && ActiveWeapon->PushDistance > 0.f)
		{
			Target->Push(ActiveWeapon->PushDistance);
		}
	}
	OnAttack.Broadcast(Result);
}

FTDGAttackResult UTDGCombatComponent::TraceAttack(const UTDGWeaponConfig& Weapon, FHitResult& OutHit) const
{
	FTDGAttackResult Result;
	Result.bAimed = &Weapon == RangedWeapon;
	Result.bHeavy = &Weapon == HeavyMeleeWeapon;
	Result.Start = GetWeaponLocation();

	// O raio faz parte do alcance: a ponta da lâmina não passa dele.
	Result.End = Result.Start + GetAttackDirection(Weapon) * FMath::Max(1.f, Weapon.Range - Weapon.Radius);

	// Mesmo canal da interação: o que esconde um objeto também para um golpe.
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(TDGAttack), false, GetOwner());
	const bool bHit = Weapon.Radius > 0.f
		? GetWorld()->SweepSingleByChannel(OutHit, Result.Start, Result.End, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(Weapon.Radius), Query)
		: GetWorld()->LineTraceSingleByChannel(OutHit, Result.Start, Result.End, ECC_Visibility, Query);
	if (bHit)
	{
		const ITDGCombatTarget* Target = Cast<ITDGCombatTarget>(OutHit.GetActor());
		Result.bHitTarget = Target && Target->CanBeTargeted();
		Result.End = OutHit.ImpactPoint;
	}
	return Result;
}

FVector UTDGCombatComponent::GetWeaponLocation() const
{
	// No eixo do corpo e não na ponta da arma: encostado na parede, a ponta já
	// estaria do outro lado, e o tiro a atravessaria.
	return GetOwner()->GetActorLocation() + FVector(0.0, 0.0, WeaponHeight);
}

FVector UTDGCombatComponent::GetAttackDirection(const UTDGWeaponConfig& Weapon) const
{
	const FVector Forward = GetOwner()->GetActorForwardVector();
	if (&Weapon != RangedWeapon)
	{
		return Forward; // A facada sai para onde o corpo está virado.
	}
	if (AimMode == ETDGAimMode::Body)
	{
		return (GetAimPoint() - GetWeaponLocation()).GetSafeNormal(UE_SMALL_NUMBER, Forward);
	}

	const AActor* Target = LockedTarget.Get();
	if (!Target)
	{
		return Forward;
	}
	return (Target->GetTargetLocation(GetOwner()) - GetWeaponLocation()).GetSafeNormal(UE_SMALL_NUMBER, Forward);
}
