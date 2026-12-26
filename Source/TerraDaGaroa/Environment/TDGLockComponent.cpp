// Terra da Garoa

#include "Environment/TDGLockComponent.h"

#include "Data/TDGCatalog.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Inventory/TDGInventoryComponent.h"
#include "Inventory/TDGItemDefinition.h"
#include "Persistence/TDGSaveSubsystem.h"
#include "Sound/TDGSoundSubsystem.h"

#define LOCTEXT_NAMESPACE "TDGEnvironment"

namespace
{
	const FName LockName(TEXT("Lock"));
	const FName ForcedName(TEXT("Forced"));
}

UTDGLockComponent::UTDGLockComponent()
{
	LockedText = LOCTEXT("DoorLocked", "A porta está trancada.");
	UnlockedText = LOCTEXT("DoorUnlocked", "Você destrancou a porta.");
	WrongKeyText = LOCTEXT("WrongKey", "Essa chave não serve aqui.");
	BoltedText = LOCTEXT("Bolted", "Está fechada por dentro.");
	UnboltedText = LOCTEXT("Unbolted", "Você puxou o trinco.");
	BlockedText = LOCTEXT("Blocked", "Há alguma coisa bloqueando o outro lado.");
	InoperableText = LOCTEXT("Inoperable", "A fechadura está quebrada. Não abre.");
}

FTDGInteractionResult UTDGLockComponent::Try(AActor& By)
{
	switch (State)
	{
	case ETDGLockState::Free:
		return FTDGInteractionResult::Done();
	case ETDGLockState::Locked:
	{
		const UTDGSaveSubsystem* Saves = UTDGSaveSubsystem::Find(*GetWorld());
		if (!FreeAfter.IsNone() && Saves && Saves->GetProgress(FreeAfter) > 0)
		{
			SetState(ETDGLockState::Free);
			return FTDGInteractionResult::Done();
		}
		const UTDGInventoryComponent* Inventory = By.FindComponentByClass<UTDGInventoryComponent>();
		return Key && Inventory && Inventory->Has(*Key) ? TurnKey(By) : Hold(By, LockedText);
	}
	case ETDGLockState::Bolted:
		return IsOnBoltSide(By) ? Open(By, UnboltedText) : Hold(By, BoltedText);
	case ETDGLockState::Blocked:
		return Hold(By, BlockedText);
	default:
		return Hold(By, InoperableText);
	}
}

TOptional<FTDGInteractionResult> UTDGLockComponent::UseItem(AActor& By, FName ItemId)
{
	if (State == ETDGLockState::Locked && Key && Key->Id == ItemId)
	{
		return TurnKey(By);
	}
	const UTDGItemDefinition* Item = TDGCatalog::Find<UTDGItemDefinition>(ItemId);
	return !IsFree() && Item && Item->Category == ETDGItemCategory::Key ? Hold(By, WrongKeyText) : TOptional<FTDGInteractionResult>();
}

FTDGInteractionResult UTDGLockComponent::TurnKey(AActor& By)
{
	UTDGInventoryComponent* Inventory = By.FindComponentByClass<UTDGInventoryComponent>();
	if (bConsumesKey && Inventory)
	{
		Inventory->Remove(*Key);
	}
	return Open(By, UnlockedText);
}

FTDGInteractionResult UTDGLockComponent::Open(AActor& By, const FText& Text)
{
	SetState(ETDGLockState::Free);
	GetWorld()->GetSubsystem<UTDGSoundSubsystem>()->MakeNoise(ETDGNoiseKind::LockTurn, GetOwner()->GetActorLocation(), &By);
	return FTDGInteractionResult::Done(Text);
}

FTDGInteractionResult UTDGLockComponent::Hold(AActor& By, const FText& Text)
{
	bForced = true;
	GetWorld()->GetSubsystem<UTDGSoundSubsystem>()->MakeNoise(ETDGNoiseKind::LockRattle, GetOwner()->GetActorLocation(), &By);
	return FTDGInteractionResult::Refused(Text);
}

bool UTDGLockComponent::IsOnBoltSide(const AActor& By) const
{
	const double Ahead = GetOwner()->GetActorTransform().InverseTransformPositionNoScale(By.GetActorLocation()).X;
	return (Ahead > 0.0) == bBoltInFront;
}

void UTDGLockComponent::Release()
{
	if (State != ETDGLockState::Inoperable)
	{
		SetState(ETDGLockState::Free);
	}
}

void UTDGLockComponent::SetState(ETDGLockState NewState)
{
	if (State != NewState)
	{
		State = NewState;
		OnChanged.Broadcast();
	}
}

void UTDGLockComponent::SaveState(FTDGObjectState& Saved) const
{
	Saved.Set(LockName, static_cast<int32>(State));
	Saved.Set(ForcedName, bForced ? 1 : 0);
}

void UTDGLockComponent::LoadState(const FTDGObjectState& Saved)
{
	bForced = Saved.Get(ForcedName) != 0;
	const int32 Value = Saved.Get(LockName, static_cast<int32>(State));
	if (Value >= 0 && Value <= static_cast<int32>(ETDGLockState::Inoperable))
	{
		SetState(static_cast<ETDGLockState>(Value));
	}
}

void UTDGLockComponent::Setup(ETDGLockState InState, UTDGItemDefinition* InKey, bool bInConsumesKey)
{
	Key = InKey;
	bConsumesKey = bInConsumesKey;
	SetState(InState);
}

void UTDGLockComponent::SetTexts(const FText& InLocked, const FText& InUnlocked)
{
	LockedText = InLocked;
	UnlockedText = InUnlocked;
}

#undef LOCTEXT_NAMESPACE
