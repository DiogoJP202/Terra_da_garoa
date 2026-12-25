// Terra da Garoa

#include "Prototype/TDGPrototypePhone.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/TDGPortalComponent.h"
#include "Sound/TDGSoundSubsystem.h"

namespace
{
	/** Quanto um telefone tira do som, em metros. O bastante para abafar. */
	constexpr float LineLoss = 2.f;
}

ATDGPrototypePhone::ATDGPrototypePhone()
{
	// Longe da parede. Colado nela, ele contaria como estando também no cômodo de trás.
	Handset = CreateDefaultSubobject<UTDGPortalComponent>(TEXT("Handset"));
	Handset->SetupAttachment(GetRootComponent());
	Handset->SetRelativeLocation(FVector(20.0, 0.0, 0.0));
	Handset->SetupHandset(LineLoss);

	HookedMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HookedMesh"));
	HangingMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HangingMesh"));
	for (UStaticMeshComponent* Part : { HookedMesh.Get(), HangingMesh.Get() })
	{
		Part->SetupAttachment(GetRootComponent());
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	HangingMesh->SetVisibility(false);
}

void ATDGPrototypePhone::SetFocused(bool bFocused)
{
	// O material do estilo PS1 não tem o destaque das caixas cinza, mas sabe brilhar.
	if (UMaterialInstanceDynamic* Material = Mesh->CreateDynamicMaterialInstance(0))
	{
		Material->SetScalarParameterValue(TEXT("Glow"), bFocused ? 0.5f : 0.f);
	}
}

void ATDGPrototypePhone::MoveHandset(ETDGHandsetPlace Place)
{
	HookedMesh->SetVisibility(Place == ETDGHandsetPlace::OnHook);
	HangingMesh->SetVisibility(Place == ETDGHandsetPlace::Hanging);
}

int32 ATDGPrototypePhone::MakeNoise(ETDGNoiseKind Kind, const AActor* Emitter, int32 OriginId) const
{
	return GetWorld()->GetSubsystem<UTDGSoundSubsystem>()->MakeNoise(Kind, Handset->GetComponentLocation(), Emitter, OriginId);
}
