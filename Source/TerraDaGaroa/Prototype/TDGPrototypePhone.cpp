// Terra da Garoa

#include "Prototype/TDGPrototypePhone.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Sound/TDGPortalComponent.h"
#include "Sound/TDGSoundSubsystem.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "TDGPrototype"

namespace
{
	/** Quanto um telefone tira do som, em metros. O bastante para abafar. */
	constexpr float LineLoss = 2.f;

	constexpr float NoticeInterval = 0.1f;
}

ATDGPrototypePhone::ATDGPrototypePhone()
{
	InteractionText = LOCTEXT("HangUp", "Pôr o fone no gancho");

	// Longe da parede. Colado nela, ele contaria como estando também no cômodo de trás.
	Handset = CreateDefaultSubobject<UTDGPortalComponent>(TEXT("Handset"));
	Handset->SetupAttachment(GetRootComponent());
	Handset->SetRelativeLocation(FVector(20.0, 0.0, 0.0));
	Handset->SetupHandset(LineLoss);

	HandsetMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HandsetMesh"));
	HandsetMesh->SetupAttachment(GetRootComponent());
	HandsetMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ATDGPrototypePhone::BeginPlay()
{
	Super::BeginPlay();
	OnHookPlace = HandsetMesh->GetRelativeLocation();
}

bool ATDGPrototypePhone::StartRinging()
{
	if (State != ETDGPhoneState::OnHook)
	{
		return false;
	}
	RingsLeft = Rings;
	RingOriginId = 0;
	SetState(ETDGPhoneState::Ringing);
	GetWorldTimerManager().SetTimer(RingTimer, this, &ATDGPrototypePhone::Ring, RingInterval, true);
	GetWorldTimerManager().SetTimer(NoticeTimer, this, &ATDGPrototypePhone::NoticeSomeone, NoticeInterval, true, FirstRingSeconds);
	Ring();
	return true;
}

void ATDGPrototypePhone::StopRinging()
{
	if (State == ETDGPhoneState::Ringing)
	{
		SetState(ETDGPhoneState::OnHook);
	}
}

void ATDGPrototypePhone::Ring()
{
	if (RingsLeft == 0)
	{
		StopRinging();
		return;
	}
	--RingsLeft;
	RingOriginId = MakeNoise(ETDGNoiseKind::PhoneRing, this, RingOriginId);
}

void ATDGPrototypePhone::NoticeSomeone()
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
			MakeNoise(ETDGNoiseKind::HandsetDrop, Someone);
			SetState(ETDGPhoneState::OffHook);
			return;
		}
	}
}

void ATDGPrototypePhone::Interact(AActor* Interactor)
{
	MakeNoise(ETDGNoiseKind::PhoneHook, Interactor);
	SetState(ETDGPhoneState::OnHook);
}

void ATDGPrototypePhone::SetState(ETDGPhoneState NewState)
{
	State = NewState;
	if (State != ETDGPhoneState::Ringing)
	{
		GetWorldTimerManager().ClearTimer(RingTimer);
		GetWorldTimerManager().ClearTimer(NoticeTimer);
	}
	HandsetMesh->SetRelativeLocation(OnHookPlace + (State == ETDGPhoneState::OffHook ? DropOffset : FVector::ZeroVector));
	OnChanged.Broadcast(State);
}

int32 ATDGPrototypePhone::MakeNoise(ETDGNoiseKind Kind, const AActor* Emitter, int32 OriginId) const
{
	return GetWorld()->GetSubsystem<UTDGSoundSubsystem>()->MakeNoise(Kind, Handset->GetComponentLocation(), Emitter, OriginId);
}

#undef LOCTEXT_NAMESPACE
