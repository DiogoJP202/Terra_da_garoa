// Terra da Garoa

#include "Interaction/TDGInteractionComponent.h"

#include "Engine/World.h"
#include "Interaction/TDGInteractable.h"
#include "Interaction/TDGInteractionChannel.h"
#include "Targeting/TDGTargetRules.h"
#include "TimerManager.h"

UTDGInteractionComponent::UTDGInteractionComponent()
{
	// Um pouco maior que MaxDistance: o centro de um objeto largo, como uma porta,
	// fica mais longe que a borda que toca a esfera.
	InitSphereRadius(180.f);
	SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SetCollisionResponseToAllChannels(ECR_Ignore);
	SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
	SetGenerateOverlapEvents(true);
}

void UTDGInteractionComponent::BeginPlay()
{
	Super::BeginPlay();

	OnComponentBeginOverlap.AddDynamic(this, &UTDGInteractionComponent::OnSphereBegin);
	OnComponentEndOverlap.AddDynamic(this, &UTDGInteractionComponent::OnSphereEnd);

	// Objetos que já estavam ao alcance antes da inscrição acima.
	TArray<AActor*> Nearby;
	GetOverlappingActors(Nearby);
	for (AActor* Actor : Nearby)
	{
		AddCandidate(Actor);
	}
}

void UTDGInteractionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorld()->GetTimerManager().ClearTimer(UpdateTimer);
	SetFocus(nullptr);
	Super::EndPlay(EndPlayReason);
}

bool UTDGInteractionComponent::TryInteract()
{
	// O timer pode ter até UpdateInterval de atraso. Reavaliar aqui evita interagir
	// com um alvo que acabou de sair do alcance.
	UpdateFocus();

	AActor* Target = Focus.Get();
	if (!Target)
	{
		return false;
	}
	const FTDGInteractionResult Result = CastChecked<ITDGInteractable>(Target)->Interact(GetOwner());

	// Interagir pode mudar o estado do objeto, e ele deixar de aceitar interação.
	UpdateFocus();
	OnFocusChanged.Broadcast();
	OnInteracted.Broadcast(*Target, Result); // Por último: quem ouve pode abrir uma tela e parar o jogo.
	return true;
}

TOptional<FTDGInteractionResult> UTDGInteractionComponent::TryUseItem(FName ItemId)
{
	UpdateFocus();
	AActor* Target = Focus.Get();
	TOptional<FTDGInteractionResult> Result;
	if (Target)
	{
		Result = CastChecked<ITDGInteractable>(Target)->UseItem(GetOwner(), ItemId);
		UpdateFocus();
		OnFocusChanged.Broadcast();
	}
	return Result;
}

void UTDGInteractionComponent::OnSphereBegin(UPrimitiveComponent*, AActor* OtherActor, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
	AddCandidate(OtherActor);
}

void UTDGInteractionComponent::AddCandidate(AActor* Actor)
{
	if (!Actor || !Actor->Implements<UTDGInteractable>())
	{
		return;
	}
	Candidates.AddUnique(Actor);

	FTimerManager& Timers = GetWorld()->GetTimerManager();
	if (!Timers.IsTimerActive(UpdateTimer))
	{
		Timers.SetTimer(UpdateTimer, this, &UTDGInteractionComponent::UpdateFocus, UpdateInterval, true, 0.f);
	}
}

void UTDGInteractionComponent::OnSphereEnd(UPrimitiveComponent*, AActor* OtherActor, UPrimitiveComponent*, int32)
{
	// Um objeto pode ter várias malhas. Ele só deixa de ser candidato quando a
	// última sai da esfera.
	if (IsOverlappingActor(OtherActor))
	{
		return;
	}
	Candidates.Remove(OtherActor);

	if (Candidates.IsEmpty())
	{
		GetWorld()->GetTimerManager().ClearTimer(UpdateTimer);
		SetFocus(nullptr);
	}
}

void UTDGInteractionComponent::UpdateFocus()
{
	const FVector Origin = GetComponentLocation();
	const FVector Forward = GetOwner()->GetActorForwardVector();

	AActor* Best = nullptr;
	float BestScore = TDGTargetRules::NotSelectable;
	for (const TWeakObjectPtr<AActor>& Candidate : Candidates)
	{
		AActor* Actor = Candidate.Get();
		const ITDGInteractable* Interactable = Cast<ITDGInteractable>(Actor);
		if (!Interactable || !Interactable->CanInteract())
		{
			continue;
		}

		const FVector Location = Interactable->GetInteractionLocation();
		const float Slack = Actor == Focus ? FocusSlack : 0.f;
		float Score = TDGTargetRules::Score(Origin, Forward, Location, MaxDistance * (1.f + Slack), MaxAngle * (1.f + Slack));
		if (Score == TDGTargetRules::NotSelectable || FMath::Abs(Location.Z - Origin.Z) > MaxHeight)
		{
			continue;
		}
		Score += Slack + Interactable->GetInteractionPriority();

		// O traçado é a parte cara, então só acontece para quem já venceria.
		if (Score > BestScore && IsReachable(*Actor, Location))
		{
			Best = Actor;
			BestScore = Score;
		}
	}
	SetFocus(Best);
}

void UTDGInteractionComponent::SetFocus(AActor* NewFocus)
{
	AActor* Previous = Focus.Get();
	if (Previous == NewFocus)
	{
		return;
	}
	Focus = NewFocus;

	if (ITDGInteractable* Interactable = Cast<ITDGInteractable>(Previous))
	{
		Interactable->SetFocused(false);
	}
	if (ITDGInteractable* Interactable = Cast<ITDGInteractable>(NewFocus))
	{
		Interactable->SetFocused(true);
	}
	OnFocusChanged.Broadcast();
}

bool UTDGInteractionComponent::IsReachable(const AActor& Target, const FVector& TargetLocation) const
{
	FCollisionQueryParams Query(SCENE_QUERY_STAT(TDGInteraction), false, GetOwner());
	FHitResult Hit;
	const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, GetComponentLocation(), TargetLocation, TDGInteractionChannel, Query);
	return !bHit || Hit.GetActor() == &Target;
}
