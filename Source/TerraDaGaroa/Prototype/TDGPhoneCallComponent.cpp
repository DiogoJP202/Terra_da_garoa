// Terra da Garoa

#include "Prototype/TDGPhoneCallComponent.h"

#include "Engine/World.h"
#include "Prototype/TDGPrototypeRoomPhone.h"
#include "Sound/TDGPortalComponent.h"
#include "Sound/TDGSoundSubsystem.h"

namespace
{
	TOptional<ETDGNoiseKind> GetTone(ETDGCallState State)
	{
		switch (State)
		{
		case ETDGCallState::Ready:
			return ETDGNoiseKind::DialTone;
		case ETDGCallState::Ringing:
			return ETDGNoiseKind::RingbackTone;
		case ETDGCallState::Busy:
			return ETDGNoiseKind::BusyTone;
		default:
			return {};
		}
	}
}

void UTDGPhoneCallComponent::BeginPlay()
{
	Super::BeginPlay();
	for (ATDGPrototypeRoomPhone* Phone : Phones)
	{
		Phone->OnChanged.AddUObject(this, &UTDGPhoneCallComponent::HandlePhoneChanged, Phone);
	}
}

void UTDGPhoneCallComponent::PickUp()
{
	bHeld = true;
	SetState(State == ETDGCallState::HungUp ? ETDGCallState::Ready : State);
}

void UTDGPhoneCallComponent::PutDown()
{
	bHeld = false;
	const bool bGoesOn = State == ETDGCallState::Ringing || State == ETDGCallState::Open;
	SetState(bGoesOn ? State : ETDGCallState::HungUp);
}

void UTDGPhoneCallComponent::StartNumber()
{
	Drop();
	SetState(ETDGCallState::Dialing);
}

void UTDGPhoneCallComponent::Call(const FString& Extension)
{
	const TObjectPtr<ATDGPrototypeRoomPhone>* Phone = Phones.FindByPredicate([&Extension](const ATDGPrototypeRoomPhone* Some) { return Some->GetExtension() == Extension; });
	if (Phone && (*Phone)->StartRinging())
	{
		Called = *Phone;
		SetState(ETDGCallState::Ringing);
	}
	else
	{
		SetState(ETDGCallState::Busy);
	}
}

void UTDGPhoneCallComponent::HandlePhoneChanged(ETDGRoomPhoneState NewState, ATDGPrototypeRoomPhone* Phone)
{
	if (Phone != Called)
	{
		return;
	}
	if (NewState == ETDGRoomPhoneState::OffHook)
	{
		GetHandset().Connect(Phone->GetHandset());
		SetState(ETDGCallState::Open);
	}
	else if (NewState == ETDGRoomPhoneState::OnHook)
	{
		// Cansou de tocar, ou alguém pôs o fone de lá no gancho.
		Drop();
		SetState(ETDGCallState::Busy);
	}
}

void UTDGPhoneCallComponent::Drop()
{
	// Esquece o outro antes de desligar. O aviso de que ele parou de tocar já não interessa.
	ATDGPrototypeRoomPhone* Other = Called.Get();
	Called.Reset();
	GetHandset().Disconnect();
	if (Other)
	{
		Other->StopRinging();
	}
}

void UTDGPhoneCallComponent::SetState(ETDGCallState NewState)
{
	const bool bChanged = State != NewState;
	State = NewState;
	UpdateTone();
	if (bChanged)
	{
		OnChanged.Broadcast(State);
	}
}

void UTDGPhoneCallComponent::UpdateTone()
{
	UTDGSoundSubsystem* Sound = GetWorld()->GetSubsystem<UTDGSoundSubsystem>();
	Sound->StopSource(ToneId);
	const TOptional<ETDGNoiseKind> Tone = bHeld ? GetTone(State) : TOptional<ETDGNoiseKind>();
	ToneId = Tone ? Sound->StartSource(*Tone, GetHandset().GetComponentLocation(), GetOwner()) : 0;
}

UTDGPortalComponent& UTDGPhoneCallComponent::GetHandset() const
{
	return CastChecked<ATDGPrototypePhone>(GetOwner())->GetHandset();
}
