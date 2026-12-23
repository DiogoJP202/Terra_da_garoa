// Terra da Garoa

#include "Prototype/TDGPrototypeCharacter.h"

#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"

ATDGPrototypeCharacter::ATDGPrototypeCharacter()
{
	GetCapsuleComponent()->InitCapsuleSize(32.f, 88.f);

	// Só a cápsula colide. As malhas são apenas visuais.
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(GetCapsuleComponent());
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	FrontMarker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FrontMarker"));
	FrontMarker->SetupAttachment(GetCapsuleComponent());
	FrontMarker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
