// Terra da Garoa

#include "Camera/CameraActor.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Prototype/TDGPrototypeController.h"
#include "Tests/TDGTestWorld.h"
#include "UnrealClient.h"
#include "Visual/TDGVisualStyle.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TDGStreetTest
{
	/** Anda pela calçada, troca o estilo e dá a volta pelos outros mapas, tudo por teclas simuladas. */
	struct FWalk
	{
		TArray<FName> Cameras;
		TArray<FName> Styles;
		float Elapsed = 0.f;
		float NextTap = 1.f;
		int32 Shots = 0;
		FKey Tapped;
		bool bWalking = false;
		bool bLeaving = false;

		/** Os mapas por onde a tecla M passa depois da rua. */
		TArray<FName> MapsAfter;
	};
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FTDGWalkStreetCommand, FAutomationTestBase*, Test, TDGStreetTest::FWalk, Walk);

bool FTDGWalkStreetCommand::Update()
{
	UWorld* World = AutomationCommon::GetAnyGameWorld();
	ATDGPrototypeController* Player = World ? Cast<ATDGPrototypeController>(World->GetFirstPlayerController()) : nullptr;
	const APawn* Body = Player ? Player->GetPawn() : nullptr;
	Walk.Elapsed += World ? World->GetDeltaSeconds() : 0.f;
	if (Walk.Elapsed > 40.f)
	{
		Test->AddError(FString::Printf(TEXT("A caminhada travou em %s."), Body ? *Body->GetActorLocation().ToCompactString() : TEXT("um mapa sem personagem")));
		return true;
	}
	if (!Body)
	{
		return false; // Entre um mapa e outro.
	}

	if (Walk.bLeaving && World->GetMapName().EndsWith(TEXT("L_Prototype_Camera")))
	{
		Test->TestEqual(TEXT("As três câmeras aparecem uma vez cada, na ordem"), Walk.Cameras, TArray<FName>{ TEXT("R1"), TEXT("R2"), TEXT("R3") });
		Test->TestEqual(TEXT("V percorre os três estilos e volta ao primeiro"), Walk.Styles,
			TArray<FName>{ TEXT("DA_Style_PS1"), TEXT("DA_Style_Soft"), TEXT("DA_Style_Clean"), TEXT("DA_Style_PS1") });
		Test->TestEqual(TEXT("M passa pelos dois mapas da criatura antes de voltar ao primeiro"), Walk.MapsAfter, TArray<FName>{ TEXT("L_Prototype_Creature"), TEXT("L_Prototype_Phone") });
		Test->TestEqual(TEXT("O mapa do playtest continua no estilo limpo"), GetFNameSafe(Player->GetVisualStyle()), FName(TEXT("DA_Style_Clean")));
		return true;
	}

	if (Walk.Tapped.IsValid())
	{
		TDGSendKey(*Player, Walk.Tapped, IE_Released);
		Walk.Tapped = FKey();
		return false;
	}
	if (Walk.bLeaving)
	{
		const FName Map(*UWorld::RemovePIEPrefix(World->GetMapName()));
		if (Map != TEXT("L_Prototype_Street") && !Walk.MapsAfter.Contains(Map))
		{
			Walk.MapsAfter.Add(Map);
			Walk.Tapped = EKeys::M;
			TDGSendKey(*Player, Walk.Tapped, IE_Pressed);
		}
		return false;
	}
	if (!Walk.bWalking)
	{
		Walk.bWalking = true;
		TDGSendKey(*Player, EKeys::LeftShift, IE_Pressed);
		TDGSendKey(*Player, EKeys::W, IE_Pressed);
	}

	const AActor* View = Player->GetViewTarget();
	const FName Camera = View && View->Tags.Num() > 1 ? View->Tags[1] : NAME_None;
	if (Walk.Cameras.IsEmpty() || Walk.Cameras.Last() != Camera)
	{
		Walk.Cameras.Add(Camera);
	}
	const FName Style = GetFNameSafe(Player->GetVisualStyle());
	if (Walk.Styles.IsEmpty() || Walk.Styles.Last() != Style)
	{
		Walk.Styles.Add(Style);
	}

	// Quadros próximos, com o personagem andando, para olhar o tremor e as sombras. Só com -TDGShots.
	static const bool bTakeShots = FParse::Param(FCommandLine::Get(), TEXT("TDGShots"));
	if (bTakeShots && Walk.Elapsed > 0.5f + 0.1f * Walk.Shots)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Shots") /
			FString::Printf(TEXT("rua_%02d_%s_%s.png"), Walk.Shots, *Camera.ToString(), *Style.ToString())), false, false);
		++Walk.Shots;
	}

	const bool bArrived = Body->GetActorLocation().X > 2300.0;
	if (bArrived || (Walk.Elapsed > Walk.NextTap && Walk.Styles.Num() < 4))
	{
		Walk.NextTap = Walk.Elapsed + 1.f;
		Walk.Tapped = bArrived ? EKeys::M : EKeys::V;
		Walk.bLeaving = bArrived;
		TDGSendKey(*Player, Walk.Tapped, IE_Pressed);
	}
	return false;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGStreetTest, "TerraDaGaroa.Prototype.WalkTheStreet", TDGTestFlags)

bool FTDGStreetTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(TEXT("/Game/TDG/Prototypes/Street/L_Prototype_Street"));
	ADD_LATENT_AUTOMATION_COMMAND(FTDGWalkStreetCommand(this, TDGStreetTest::FWalk()));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
