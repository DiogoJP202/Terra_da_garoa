// Terra da Garoa

#pragma once

#include "Tests/TDGTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Sound/TDGPortalComponent.h"
#include "Sound/TDGRoomVolume.h"
#include "Sound/TDGSoundSubsystem.h"
#include "Tests/TDGSoundTestTypes.h"

/**
 * A planta de Docs/AI/PROTOTYPE.md em um mundo de teste, só com o que o som usa, e um ouvinte
 * parado escutando. Tudo começa fechado.
 */
struct FTDGTestBuilding : public FTDGTestWorld
{
	UTDGSoundSubsystem* Sound = nullptr;
	UTDGPortalComponent* StreetDoor = nullptr;
	UTDGPortalComponent* OfficeDoor = nullptr;
	UTDGPortalComponent* Window = nullptr;
	UTDGTestListener* Listener = nullptr;

	/** A última conta feita para o ouvinte, tenha ele ouvido ou não. */
	FTDGSoundSum LastSum;

	/** Um ponto da planta em metros, na altura do ouvido. */
	static FVector At(double X, double Y)
	{
		return FVector(X, Y, 1.0) * 100.0;
	}

	explicit FTDGTestBuilding(const FVector& Ear = At(9, 2))
	{
		Sound = GetTestWorld()->GetSubsystem<UTDGSoundSubsystem>();
		SpawnRoom(0, 16, -6, 0, true);	// rua
		SpawnRoom(0, 6, 0, 6);			// recepção
		SpawnRoom(6, 16, 0, 3);			// corredor
		SpawnRoom(9, 16, 3, 10);		// escritório
		SpawnRoom(0, 9, 6, 10);			// área de serviço
		StreetDoor = SpawnPortal(3, 0, 90.f, false);
		SpawnPortal(6, 2, 0.f, true);
		OfficeDoor = SpawnPortal(11, 3, 90.f, false);
		SpawnPortal(9, 8, 0.f, false);
		SpawnPortal(3, 6, 90.f, false);
		Window = SpawnPortal(13, 0, 90.f, false);
		Window->Setup(false, 8.f, false);

		Listener = NewObject<UTDGTestListener>(GetTestWorld());
		Listener->Ear = SpawnBlock(Ear, FVector(1));
		Sound->AddListener(Listener);
		Sound->OnJudged.AddLambda([this](const FTDGNoise&, const FTDGSoundSum& Sum) { LastSum = Sum; });
	}

	ATDGRoomVolume* SpawnRoom(double X0, double X1, double Y0, double Y1, bool bOutdoors = false)
	{
		ATDGRoomVolume* Room = GetTestWorld()->SpawnActor<ATDGRoomVolume>(FVector((X0 + X1) * 50.0, (Y0 + Y1) * 50.0, 150.0), FRotator::ZeroRotator);
		Room->Setup(FVector((X1 - X0) * 50.0, (Y1 - Y0) * 50.0, 150.0), bOutdoors);
		return Room;
	}

	UTDGPortalComponent* SpawnPortal(double X, double Y, float Yaw, bool bOpen)
	{
		AActor* Owner = GetTestWorld()->SpawnActor<AActor>();
		UTDGPortalComponent* Portal = NewObject<UTDGPortalComponent>(Owner);
		Portal->Setup(true, 6.f, bOpen);
		Owner->SetRootComponent(Portal);
		Portal->SetWorldLocationAndRotation(At(X, Y), FRotator(0, Yaw, 0));
		Portal->RegisterComponent();
		return Portal;
	}

	/** O fone de um telefone, virado para +X. */
	UTDGPortalComponent* SpawnHandset(double X, double Y)
	{
		UTDGPortalComponent* Handset = SpawnPortal(X, Y, 0.f, false);
		Handset->SetupHandset(2.f);
		return Handset;
	}

	/** Faz um ruído e devolve a margem com que o ouvinte o ouviu, ou zero. */
	float Hear(ETDGNoiseKind Kind, const FVector& Location)
	{
		Listener->Heard.Reset();
		Sound->MakeNoise(Kind, Location, nullptr);
		return Listener->Heard.IsEmpty() ? 0.f : Listener->Heard.Last().Sum.GetMargin();
	}

	/** Faz um ruído e devolve a margem da conta, mesmo que ele não tenha chegado. */
	float Judge(ETDGNoiseKind Kind, const FVector& Location)
	{
		Sound->MakeNoise(Kind, Location, nullptr);
		return LastSum.GetMargin();
	}
};

#endif // WITH_DEV_AUTOMATION_TESTS
