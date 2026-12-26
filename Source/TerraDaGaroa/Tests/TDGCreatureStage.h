// Terra da Garoa

#pragma once

#include "Tests/TDGTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemy/TDGEnemy.h"
#include "Enemy/TDGEnemyController.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Environment/TDGOpening.h"
#include "Sound/TDGPortalComponent.h"
#include "Sound/TDGRoomVolume.h"
#include "Sound/TDGSoundSubsystem.h"

inline const TCHAR* const TDGCreatureMapPackage = TEXT("/Game/TDG/Prototypes/Creature/L_Prototype_Creature");

/** O mesmo prédio, com o orelhão na rua, dois telefones e o bilhete dos ramais. */
inline const TCHAR* const TDGPhoneMapPackage = TEXT("/Game/TDG/Prototypes/Phone/L_Prototype_Phone");

/** Porta ou janela pelo nome no mapa. */
inline ATDGOpening* TDGFindOpening(const UWorld& World, const FString& Label)
{
	for (TActorIterator<ATDGOpening> It(&World); It; ++It)
	{
		if (It->GetActorNameOrLabel() == Label)
		{
			return *It;
		}
	}
	return nullptr;
}

/** O mapa da criatura aberto, com o que os testes usam à mão. */
struct FTDGCreatureStage
{
	UWorld* World = nullptr;

	/** O mesmo mundo. O próximo pode nascer no mesmo endereço, e só esta referência sabe que é outro. */
	TWeakObjectPtr<UWorld> Opened;
	UTDGSoundSubsystem* Sound = nullptr;
	ATDGPlayerController* Player = nullptr;
	ATDGEnemy* Creature = nullptr;
	ATDGEnemyController* Mind = nullptr;

	/** Falso se o mapa não abriu como devia. */
	bool Find()
	{
		World = AutomationCommon::GetAnyGameWorld();
		Opened = World;
		Creature = nullptr;
		if (!World)
		{
			return false;
		}
		Sound = World->GetSubsystem<UTDGSoundSubsystem>();
		Player = Cast<ATDGPlayerController>(World->GetFirstPlayerController());
		for (TActorIterator<ATDGEnemy> It(World); It; ++It)
		{
			Creature = *It;
		}
		Mind = Creature ? Cast<ATDGEnemyController>(Creature->GetController()) : nullptr;
		return Sound && Player && Player->GetPawn() && Mind;
	}

	/** Uma criatura nova, sem memória, neste ponto do chão. O sorteio dela e o do som recomeçam. */
	void Respawn(const FVector2D& Place, int32 Seed)
	{
		UClass* Class = Creature->GetClass();
		Creature->Destroy();
		Creature = World->SpawnActor<ATDGEnemy>(Class, FVector(Place, 90.0), FRotator::ZeroRotator);
		Mind = CastChecked<ATDGEnemyController>(Creature->GetController());
		Mind->SetSeed(Seed);
		Sound->SetSeed(Seed);
	}

	/** Põe o jogador neste ponto do chão, sem fazer ruído. */
	void MovePlayer(const FVector2D& Place)
	{
		Player->GetPawn()->SetActorLocation(FVector(Place, 90.0), false, nullptr, ETeleportType::TeleportPhysics);
	}

	void MakeNoise(ETDGNoiseKind Kind, const FVector2D& Place)
	{
		Sound->MakeNoise(Kind, FVector(Place, 90.0), nullptr);
	}

	/** Fecha tudo na hora. */
	void CloseDoors()
	{
		for (TActorIterator<ATDGOpening> It(World); It; ++It)
		{
			if (It->GetPortal()->IsOpen() && It->CanInteract())
			{
				It->Interact(nullptr);
				It->Tick(10.f);
			}
		}
	}

	const ATDGRoomVolume* GetRoom(const FVector& Place) const
	{
		return Sound->GetRoomAt(Place);
	}
};

/** Salva uma imagem em Saved/Shots, para conferir a olho. Só com -TDGShots. As telas só aparecem se pedidas. */
inline void TDGTakeShot(const FString& Name, bool bWithInterface = false)
{
	if (FParse::Param(FCommandLine::Get(), TEXT("TDGShots")))
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Shots") / Name + TEXT(".png")), bWithInterface, false);
	}
}

/** Um teste que acontece quadro a quadro no mapa aberto. Devolva verdadeiro para terminar. */
struct FTDGCreatureScene
{
	virtual ~FTDGCreatureScene() = default;
	virtual void Start(FAutomationTestBase& Test) {}
	virtual bool Tick(FAutomationTestBase& Test) = 0;

	/** O mapa foi trocado ou reaberto, e Stage já é o novo. Falso, como em uma partida, é um erro. */
	virtual bool ArriveInNewWorld() { return false; }

	FTDGCreatureStage Stage;
	float Elapsed = 0.f;
};

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FTDGPlaySceneCommand, FAutomationTestBase*, Test, TSharedRef<FTDGCreatureScene>, Scene);

inline bool FTDGPlaySceneCommand::Update()
{
	if (Scene->Elapsed == 0.f)
	{
		if (!Scene->Stage.Find())
		{
			Test->AddError(TEXT("O mapa abriu sem o jogador ou sem a criatura."));
			return true;
		}
		Scene->Start(*Test);
	}
	if (Scene->Stage.Opened != AutomationCommon::GetAnyGameWorld())
	{
		if (!Scene->Stage.Find() || !Scene->ArriveInNewWorld())
		{
			Test->AddError(TEXT("A partida recomeçou no meio da cena."));
			return true;
		}
	}
	Scene->Elapsed += Scene->Stage.World->GetDeltaSeconds();
	return Scene->Tick(*Test);
}

/** Clima da próxima partida, como na tecla C. */
inline void TDGSetNextWeather(bool bRaining)
{
	IConsoleManager::Get().FindConsoleVariable(TEXT("TDG.Weather"))->Set(bRaining ? 1 : 0, ECVF_SetByConsole);
}

/** Abre o mapa do zero. Sem isto, a Unreal reaproveitaria o que o teste anterior deixou, com portas abertas e tudo. */
inline void TDGOpenCreatureMap(bool bRaining = false, const TCHAR* Package = TDGCreatureMapPackage)
{
	TDGSetNextWeather(bRaining);
	AutomationOpenMap(Package, true);
}

/** Abre o mapa da criatura, ou outro com ela, e roda uma cena nele. */
template <typename TScene>
void TDGPlayScene(FAutomationTestBase& Test, const TCHAR* Package = TDGCreatureMapPackage)
{
	TDGOpenCreatureMap(false, Package);
	ADD_LATENT_AUTOMATION_COMMAND(FTDGPlaySceneCommand(&Test, MakeShared<TScene>()));
}

#endif // WITH_DEV_AUTOMATION_TESTS
