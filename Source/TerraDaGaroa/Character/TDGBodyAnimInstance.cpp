// Terra da Garoa

#include "Character/TDGBodyAnimInstance.h"

#include "Combat/TDGCombatComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Sound/TDGFootstepComponent.h"

namespace
{
	/** Tempo para sair do lugar ou parar, e para erguer ou baixar a arma. */
	constexpr float MoveBlendSeconds = 0.2f;
	constexpr float AimBlendSeconds = 0.25f;

	/** Quanto a passada pode mudar, em cm por segundo. Da corrida à parada, leva perto de um quarto de segundo. */
	constexpr float StrideChange = 400.f;
}

void UTDGBodyAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	const AActor* Body = GetOwningActor();
	Footsteps = Body ? Body->FindComponentByClass<UTDGFootstepComponent>() : nullptr;
	Combat = Body ? Body->FindComponentByClass<UTDGCombatComponent>() : nullptr;
}

void UTDGBodyAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	if (!Footsteps)
	{
		return; // Na prévia do editor, ninguém anda.
	}

	StepPhase = Footsteps->GetPhase();

	// Ao frear ou bater na parede, a velocidade muda de um quadro para outro. O corpo não
	// pode mudar junto: braços e pernas pulariam de uma pose para outra.
	Stride = FMath::FInterpConstantTo(Stride, Footsteps->GetStride(), DeltaSeconds, StrideChange);
	Moving = FMath::FInterpConstantTo(Moving, Footsteps->IsStepping() ? 1.f : 0.f, DeltaSeconds, 1.f / MoveBlendSeconds);

	const bool bAiming = Combat && Combat->IsAiming();
	if (bAiming)
	{
		// A malha é montada de lado, porque a frente dela é +Y e a do personagem é +X. O osso
		// precisa do mesmo giro, visto pelos eixos dela.
		const FQuat Mount = GetSkelMeshComponent()->GetRelativeRotation().Quaternion();
		const FVector ToAim = GetOwningActor()->GetActorTransform().InverseTransformVectorNoScale(Combat->GetAimPoint() - Combat->GetWeaponLocation());
		AimRotation = Mount.Inverse() * ToAim.ToOrientationQuat() * Mount;
	}
	Aiming = FMath::FInterpConstantTo(Aiming, bAiming ? 1.f : 0.f, DeltaSeconds, 1.f / AimBlendSeconds);
	AimTurn = FQuat::Slerp(FQuat::Identity, AimRotation, Aiming).Rotator();
}
