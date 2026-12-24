// Terra da Garoa

#include "Prototype/TDGPrototypeCreature.h"

#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"

ATDGPrototypeCreature::ATDGPrototypeCreature()
{
	// Medidas em cm, a partir do centro da cápsula, que fica a 88 do chão.
	Waist = CreateJoint(TEXT("Waist"), GetCapsuleComponent(), FVector(0, 0, 0));
	Neck = CreateJoint(TEXT("Neck"), Waist, FVector(0, 0, 58));
	Shoulders = CreateJoint(TEXT("Shoulders"), Waist, FVector(0, 0, 50));

	Legs = CreateBox(TEXT("Legs"), GetCapsuleComponent(), FVector(0, 0, -44), FVector(16, 26, 88));
	Torso = CreateBox(TEXT("Torso"), Waist, FVector(0, 0, 28), FVector(20, 40, 58));
	Head = CreateBox(TEXT("Head"), Neck, FVector(2, 0, 13), FVector(20, 16, 26));
	LeftArm = CreateBox(TEXT("LeftArm"), Shoulders, FVector(0, -25, -36), FVector(9, 9, 78));
	RightArm = CreateBox(TEXT("RightArm"), Shoulders, FVector(0, 25, -36), FVector(9, 9, 78));
}

void ATDGPrototypeCreature::ShowState(ETDGEnemyState State)
{
	Super::ShowState(State);

	// Graus. O tronco e os braços giram para a frente; a cabeça tomba de lado.
	float Lean = 0.f;
	float Tilt = 0.f;
	float Reach = 0.f;
	switch (State)
	{
	case ETDGEnemyState::Patrol:
		Lean = 8.f;
		break;
	case ETDGEnemyState::Listen:
		Tilt = 40.f; // Vira o ouvido.
		break;
	case ETDGEnemyState::Investigate:
		Lean = 12.f;
		Reach = 45.f; // Tateia à frente.
		break;
	case ETDGEnemyState::Hunt:
		Lean = 25.f;
		Reach = 85.f;
		break;
	case ETDGEnemyState::Attack:
		Lean = -12.f;
		Reach = 165.f; // Braços para o alto: é o aviso do golpe.
		break;
	}
	Waist->SetRelativeRotation(FRotator(-Lean, 0.0, 0.0));
	Neck->SetRelativeRotation(FRotator(0.0, 0.0, Tilt));
	Shoulders->SetRelativeRotation(FRotator(Reach, 0.0, 0.0));
}

USceneComponent* ATDGPrototypeCreature::CreateJoint(FName Name, USceneComponent* Parent, const FVector& Location)
{
	USceneComponent* Joint = CreateDefaultSubobject<USceneComponent>(Name);
	Joint->SetupAttachment(Parent);
	Joint->SetRelativeLocation(Location);
	return Joint;
}

UStaticMeshComponent* ATDGPrototypeCreature::CreateBox(FName Name, USceneComponent* Parent, const FVector& Center, const FVector& Size)
{
	UStaticMeshComponent* Box = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Box->SetupAttachment(Parent);
	Box->SetRelativeLocation(Center);
	Box->SetRelativeScale3D(Size / 100.0);
	Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	return Box;
}
