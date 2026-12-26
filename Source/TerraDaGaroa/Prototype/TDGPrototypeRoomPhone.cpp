// Terra da Garoa

#include "Prototype/TDGPrototypeRoomPhone.h"

#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Sound/TDGPortalComponent.h"
#include "Sound/TDGSoundSubsystem.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "TDGPrototype"

namespace
{
	constexpr float NoticeInterval = 0.1f;
}

ATDGPrototypeRoomPhone::ATDGPrototypeRoomPhone()
{
	InteractionText = LOCTEXT("HangUp", "Pôr o fone no gancho");
}

bool ATDGPrototypeRoomPhone::StartRinging()
{
	if (State != ETDGRoomPhoneState::OnHook)
	{
		return false;
	}
	RingsLeft = Rings;
	RingOriginId = 0;
	SetState(ETDGRoomPhoneState::Ringing);
	GetWorldTimerManager().SetTimer(RingTimer, this, &ATDGPrototypeRoomPhone::Ring, RingInterval, true);
	GetWorldTimerManager().SetTimer(NoticeTimer, this, &ATDGPrototypeRoomPhone::NoticeSomeone, NoticeInterval, true, FirstRingSeconds);
	Ring();
	return true;
}

void ATDGPrototypeRoomPhone::StopRinging()
{
	if (State == ETDGRoomPhoneState::Ringing)
	{
		SetState(ETDGRoomPhoneState::OnHook);
	}
}

void ATDGPrototypeRoomPhone::Ring()
{
	if (RingsLeft == 0)
	{
		StopRinging();
		return;
	}
	--RingsLeft;
	RingOriginId = MakeNoise(ETDGNoiseKind::PhoneRing, this, RingOriginId);
}

void ATDGPrototypeRoomPhone::NoticeSomeone()
{
	const UTDGSoundSubsystem* Sound = GetWorld()->GetSubsystem<UTDGSoundSubsystem>();
	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(Overlaps, Handset->GetComponentLocation(), FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(NoticeRadius));
	for (const FOverlapResult& Overlap : Overlaps)
	{
		// Quem joga não esbarra nele. E do outro lado da parede ninguém alcança.
		const APawn* Someone = Cast<APawn>(Overlap.GetActor());
		if (Someone && !Someone->IsPlayerControlled() && Sound->GetRoomAt(Someone->GetActorLocation()) == Sound->GetRoomAt(Handset->GetComponentLocation()))
		{
			// Nesta ordem: fora do gancho, a linha já está aberta, e quem ligou ouve o fone cair.
			SetState(ETDGRoomPhoneState::OffHook);
			MakeNoise(ETDGNoiseKind::HandsetDrop, Someone);
			return;
		}
	}
}

FTDGInteractionResult ATDGPrototypeRoomPhone::HandleInteraction(AActor* Interactor)
{
	MakeNoise(ETDGNoiseKind::PhoneHook, Interactor);
	SetState(ETDGRoomPhoneState::OnHook);
	return FTDGInteractionResult::Done();
}

void ATDGPrototypeRoomPhone::SetState(ETDGRoomPhoneState NewState)
{
	State = NewState;
	if (State != ETDGRoomPhoneState::Ringing)
	{
		GetWorldTimerManager().ClearTimer(RingTimer);
		GetWorldTimerManager().ClearTimer(NoticeTimer);
	}
	MoveHandset(State == ETDGRoomPhoneState::OffHook ? ETDGHandsetPlace::Hanging : ETDGHandsetPlace::OnHook);
	OnChanged.Broadcast(State);
}

#undef LOCTEXT_NAMESPACE
