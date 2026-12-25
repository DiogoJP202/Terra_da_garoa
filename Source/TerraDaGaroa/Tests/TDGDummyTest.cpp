// Terra da Garoa

#include "Tests/TDGTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Character/TDGBodyAnimInstance.h"
#include "Character/TDGLocomotionComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/AutomationTest.h"
#include "Prototype/TDGPrototypeCharacter.h"
#include "Sound/TDGFootstepComponent.h"

namespace TDGDummyTest
{
	/** Do osso do pé até as duas pontas da sola. */
	constexpr double HeelToAnkle = 7.0;
	constexpr double AnkleToToe = 18.0;

	/** Quanto cada pé fica para o lado, na pose de repouso. */
	constexpr double FootSide = 9.0;

	/** Onde está agora um ponto do corpo, dado como ele é na pose de repouso. */
	FVector FindPoint(const USkeletalMeshComponent& Skin, FName Bone, const FVector& AtRest)
	{
		const USkeletalMesh& Mesh = *Skin.GetSkeletalMeshAsset();
		const FTransform Rest(Mesh.GetComposedRefPoseMatrix(Mesh.GetRefSkeleton().FindBoneIndex(Bone)));
		return Skin.GetBoneTransform(Bone).TransformPosition(Rest.InverseTransformPosition(AtRest));
	}

	/** Mundo com o boneco animado. Os ossos são atualizados mesmo sem ninguém olhando. */
	struct FDummyWorld : public FTDGTestWorld
	{
		ATDGCharacter* Body = nullptr;
		USkeletalMeshComponent* Skin = nullptr;
		const UTDGFootstepComponent* Footsteps = nullptr;

		FDummyWorld()
		{
			Body = SpawnPlayer<ATDGPlayerController, ATDGPrototypeCharacter>();
			Footsteps = Body->FindComponentByClass<UTDGFootstepComponent>();
			Skin = Body->GetMesh();
			Skin->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
			Skin->SetSkeletalMesh(LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/TDG/Prototypes/Dummy/SK_Dummy.SK_Dummy")));
			Skin->SetAnimInstanceClass(LoadClass<UTDGBodyAnimInstance>(nullptr, TEXT("/Game/TDG/Prototypes/Dummy/ABP_Dummy.ABP_Dummy_C")));
		}

		bool IsReady() const { return Footsteps && Skin->GetSkeletalMeshAsset() && Skin->GetAnimInstance(); }

		void Walk(ETDGGait Gait, const FVector2D& Input)
		{
			Body->GetLocomotion()->SetRunning(Gait == ETDGGait::Run);
			Body->GetLocomotion()->SetSoftStep(Gait == ETDGGait::Soft);
			Body->GetLocomotion()->SetMoveInput(Input, 0.f);
		}
	};

	/** Um pé, e quanto a marca dele andou no chão a cada passo. */
	struct FFoot
	{
		FName Bone;
		double Side;
		float Shift;
		bool bDown = false;
		double Low = 0.0;
		double High = 0.0;
		double WorstSlip = 0.0;
		int32 Prints = 0;

		void Update(const FDummyWorld& World, bool bInStance)
		{
			// O sapato apoia no calcanhar ou na ponta, no que estiver mais baixo. Daí se deduz
			// onde o pé inteiro ficaria: é a marca, que não pode sair do lugar.
			const FVector Heel = FindPoint(*World.Skin, Bone, FVector(Side, -HeelToAnkle, 0.0));
			const FVector Toe = FindPoint(*World.Skin, Bone, FVector(Side, AnkleToToe, 0.0));
			const double Print = Heel.Z < Toe.Z ? Heel.X + HeelToAnkle : Toe.X - AnkleToToe;
			if (bInStance)
			{
				Low = bDown ? FMath::Min(Low, Print) : Print;
				High = bDown ? FMath::Max(High, Print) : Print;
			}
			else if (bDown)
			{
				WorstSlip = FMath::Max(WorstSlip, High - Low);
				++Prints;
			}
			bDown = bInStance;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGDummyFeetTest, "TerraDaGaroa.Body.FeetHoldTheGround", TDGTestFlags)

bool FTDGDummyFeetTest::RunTest(const FString& Parameters)
{
	using namespace TDGDummyTest;
	TDGExpectMissingInputAssets(*this);

	struct FCase
	{
		const TCHAR* Name;
		ETDGGait Gait;
		double Input;

		/** Parte do ciclo em que cada pé fica no chão, como foi animado. */
		float Stance;
	};
	for (const FCase& Case : {
		FCase{ TEXT("Passo leve"), ETDGGait::Soft, 1.0, 0.68f },
		FCase{ TEXT("Andar"), ETDGGait::Walk, 1.0, 0.6f },
		FCase{ TEXT("Correr"), ETDGGait::Run, 1.0, 0.36f },
		FCase{ TEXT("Andar de costas"), ETDGGait::Walk, -1.0, 0.6f } })
	{
		for (const int32 FramesPerSecond : { 60, 30 })
		{
			FDummyWorld World;
			if (!TestTrue(TEXT("O boneco e as animações existem"), World.IsReady()))
			{
				return false;
			}
			World.Body->GetLocomotion()->SetScheme(ETDGMovementScheme::Tank);
			World.Walk(Case.Gait, FVector2D(0.0, Case.Input));

			FFoot Feet[] = { { TEXT("foot_l"), FootSide, 0.f }, { TEXT("foot_r"), -FootSide, 0.5f } };
			for (int32 Frame = 0; Frame < FramesPerSecond * 6; ++Frame)
			{
				World.TickTestWorld(1.f / FramesPerSecond);
				if (Frame < FramesPerSecond)
				{
					continue; // Arrancando. Só interessa a velocidade constante.
				}
				for (FFoot& Foot : Feet)
				{
					const float Moment = FMath::Frac(World.Footsteps->GetPhase() + Foot.Shift);
					constexpr float Edge = 0.015f;
					Foot.Update(World, Moment > Edge && Moment < Case.Stance - Edge);
				}
			}

			const double Slip = FMath::Max(Feet[0].WorstSlip, Feet[1].WorstSlip);
			TestTrue(FString::Printf(TEXT("%s a %d quadros por segundo: o pé apoiado fica parado (escorregou %.2f cm)"), Case.Name, FramesPerSecond, Slip), Slip < 0.5);
			TestTrue(FString::Printf(TEXT("%s: os dois pés pisaram (%d e %d vezes)"), Case.Name, Feet[0].Prints, Feet[1].Prints), Feet[0].Prints >= 3 && Feet[1].Prints >= 3);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGDummyJumpTest, "TerraDaGaroa.Body.MovesWithoutJumps", TDGTestFlags)

bool FTDGDummyJumpTest::RunTest(const FString& Parameters)
{
	using namespace TDGDummyTest;
	TDGExpectMissingInputAssets(*this);

	FDummyWorld World;
	if (!TestTrue(TEXT("O boneco e as animações existem"), World.IsReady()))
	{
		return false;
	}
	World.Body->GetLocomotion()->SetScheme(ETDGMovementScheme::Tank);
	World.SpawnBlock(FVector(900, 0, 100), FVector(20, 400, 100)); // Para bater de frente, correndo.

	// O corpo passa de um movimento a outro, e nenhuma parte dele pode mudar de lugar de repente.
	const TArray<FName> Bones = { TEXT("foot_l"), TEXT("foot_r"), TEXT("hand_l"), TEXT("hand_r"), TEXT("head") };
	TArray<FVector> Last;
	const auto Play = [&](const TCHAR* Name, float Seconds)
	{
		double Longest = 0.0;
		FName Which;
		for (int32 Frame = FMath::RoundToInt32(Seconds / FTDGTestWorld::FrameTime); Frame > 0; --Frame)
		{
			World.TickTestWorld(FTDGTestWorld::FrameTime);
			TArray<FVector> Now;
			for (const FName Bone : Bones)
			{
				Now.Add(World.Skin->GetSocketTransform(Bone, RTS_Component).GetLocation());
			}
			for (int32 Index = 0; Index < Last.Num(); ++Index)
			{
				if (const double Moved = FVector::Dist(Now[Index], Last[Index]); Moved > Longest)
				{
					Longest = Moved;
					Which = Bones[Index];
				}
			}
			Last = Now;
		}
		// Na corrida, o pé que volta chega a 8 cm por quadro, e bater na parede chega a 11. Um corte entre duas poses passa de 18.
		AddInfo(FString::Printf(TEXT("%s: %.1f cm por quadro, em %s"), Name, Longest, *Which.ToString()));
		TestTrue(FString::Printf(TEXT("%s: sem salto (%s andou %.1f cm em um quadro)"), Name, *Which.ToString(), Longest), Longest < 12.0);
	};

	UTDGCombatComponent& Combat = *World.Body->GetCombat();
	const FVector2D Still = FVector2D::ZeroVector;
	Play(TEXT("Parado"), 1.f);
	Last.Reset();
	World.Walk(ETDGGait::Walk, FVector2D(0, 1));
	Play(TEXT("Arrancar"), 1.2f);
	World.Walk(ETDGGait::Run, FVector2D(0, 1));
	Play(TEXT("Correr"), 0.8f);
	World.Walk(ETDGGait::Soft, FVector2D(0, 1));
	Play(TEXT("Da corrida ao passo leve"), 0.6f);
	World.Walk(ETDGGait::Walk, Still);
	Play(TEXT("Parar"), 0.5f);
	World.Walk(ETDGGait::Walk, FVector2D(1, 0));
	Play(TEXT("Girar no lugar"), 0.3f);
	World.Walk(ETDGGait::Walk, FVector2D(0, -1));
	Play(TEXT("De costas"), 0.7f);
	World.Walk(ETDGGait::Walk, Still);
	Combat.SetAiming(true);
	Combat.SetAimPoint(Combat.GetWeaponLocation() + World.Body->GetActorForwardVector() * 300.0 + FVector(0, 0, 200));
	Play(TEXT("Erguer a arma para o alto"), 0.6f);
	Combat.SetAiming(false);
	Play(TEXT("Baixar a arma"), 0.5f);

	World.Body->SetActorLocationAndRotation(FVector(300, 0, 90), FRotator::ZeroRotator);
	World.Walk(ETDGGait::Run, FVector2D(0, 1));
	Play(TEXT("Correr até a parede e bater"), 2.f);
	TestTrue(TEXT("Contra a parede, o corpo fica parado"), !World.Footsteps->IsStepping());
	return true;
}

namespace TDGDummyTest
{
	/** Uma volta pelos quatro mapas com o boneco, por teclas simuladas. */
	struct FTour
	{
		TArray<FName> Maps;
		int32 Step = 0;
		float Elapsed = 0.f;
		float SinceStep = 0.f;
		FKey Held;
		const USkeletalMesh* FirstBody = nullptr;
	};

	/** Confere o que vale para qualquer mapa: o corpo existe, só enfeita e pisa no chão. */
	void CheckBody(FAutomationTestBase& Test, const FString& Map, const ATDGCharacter& Body)
	{
		const USkeletalMeshComponent& Skin = *Body.GetMesh();
		if (!Test.TestTrue(Map + TEXT(": o personagem tem corpo e animação"), Skin.GetSkeletalMeshAsset() && Skin.GetAnimInstance() && Skin.GetAnimInstance()->IsA<UTDGBodyAnimInstance>()))
		{
			return;
		}
		Test.TestEqual(Map + TEXT(": quem colide é a cápsula, não o corpo"), Skin.GetCollisionEnabled(), ECollisionEnabled::NoCollision);

		double Sole = UE_BIG_NUMBER;
		for (const TPair<FName, double>& Foot : { TPair<FName, double>(TEXT("foot_l"), FootSide), TPair<FName, double>(TEXT("foot_r"), -FootSide) })
		{
			Sole = FMath::Min(Sole, FindPoint(Skin, Foot.Key, FVector(Foot.Value, -HeelToAnkle, 0.0)).Z);
			Sole = FMath::Min(Sole, FindPoint(Skin, Foot.Key, FVector(Foot.Value, AnkleToToe, 0.0)).Z);
		}
		const double Gap = Sole - Body.GetCharacterMovement()->CurrentFloor.HitResult.ImpactPoint.Z;
		Test.TestTrue(FString::Printf(TEXT("%s: os pés tocam o chão (sola a %.1f cm)"), *Map, Gap), FMath::Abs(Gap) < 3.0);
	}

	/** A arma erguida fica na mão e aponta para onde o tiro vai. */
	void CheckGun(FAutomationTestBase& Test, const FString& What, ATDGCharacter& Body, double LeastTurn)
	{
		const UStaticMeshComponent* Gun = Cast<UStaticMeshComponent>(Body.GetDefaultSubobjectByName(TEXT("Weapon")));
		if (!Test.TestTrue(What + TEXT(": a arma aparece"), Gun && Gun->IsVisible()))
		{
			return;
		}
		const FVector Hand = Body.GetMesh()->GetBoneLocation(TEXT("hand_r"));
		Test.TestTrue(What + TEXT(": a arma está na mão direita"), FVector::Dist(Gun->GetComponentLocation(), Hand) < 25.0);

		const auto AngleTo = [](const FVector& From, const FVector& To) { return FMath::RadiansToDegrees(FMath::Acos(From.GetSafeNormal() | To.GetSafeNormal())); };
		const FVector Aim = Body.GetCombat()->GetAimPoint() - Body.GetCombat()->GetWeaponLocation();
		const double Off = AngleTo(Gun->GetForwardVector(), Aim);
		Test.TestTrue(FString::Printf(TEXT("%s: a arma aponta para a mira (%.1f graus de diferença)"), *What, Off), Off < 5.0);
		const double Turn = AngleTo(Body.GetActorForwardVector(), Aim);
		Test.TestTrue(FString::Printf(TEXT("%s: a mira está a %.1f graus da frente do corpo"), *What, Turn), Turn >= LeastTurn);
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FTDGDummyTourCommand, FAutomationTestBase*, Test, TDGDummyTest::FTour, Tour);

bool FTDGDummyTourCommand::Update()
{
	using namespace TDGDummyTest;

	UWorld* World = AutomationCommon::GetAnyGameWorld();
	ATDGPlayerController* Player = World ? Cast<ATDGPlayerController>(World->GetFirstPlayerController()) : nullptr;
	ATDGCharacter* Body = Player ? Player->GetPawn<ATDGCharacter>() : nullptr;
	Tour.Elapsed += FApp::GetDeltaTime();
	if (Tour.Elapsed > 60.f)
	{
		Test->AddError(FString::Printf(TEXT("A volta pelos mapas travou no passo %d."), Tour.Step));
		return true;
	}
	if (!Body)
	{
		return false; // Entre um mapa e outro.
	}

	const FName Map(*UWorld::RemovePIEPrefix(World->GetMapName()));
	if (Tour.Maps.IsEmpty() || (Tour.Maps.Last() != Map && Tour.Step < 0))
	{
		if (Tour.Maps.Contains(Map))
		{
			Test->TestEqual(TEXT("O boneco passou pelos quatro mapas"), Tour.Maps,
				TArray<FName>{ TEXT("L_Prototype_Camera"), TEXT("L_Prototype_Street"), TEXT("L_Prototype_Creature"), TEXT("L_Prototype_Phone") });
			return true;
		}
		Tour.Maps.Add(Map);
		Body->GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones; // Os testes rodam sem imagem.
		Tour.Step = 0;
		Tour.SinceStep = 0.f;
		Tour.Held = FKey();
	}

	// Cada passo solta a tecla do anterior e espera o corpo responder.
	const auto Press = [this, Player](const FKey& Key)
	{
		Tour.Held = Key;
		TDGSendKey(*Player, Key, IE_Pressed);
	};
	Tour.SinceStep += World->GetDeltaSeconds();
	if (Tour.Held.IsValid() && Tour.Held != EKeys::RightMouseButton && Tour.SinceStep > 0.1f)
	{
		TDGSendKey(*Player, Tour.Held, IE_Released);
		Tour.Held = FKey();
	}
	if (Tour.Step < 0 || Tour.SinceStep < 0.8f)
	{
		return false;
	}

	const FString Name = Map.ToString();
	const USkeletalMesh* Mesh = Body->GetMesh()->GetSkeletalMeshAsset();
	Tour.SinceStep = 0.f;
	switch (Tour.Step++)
	{
	case 0:
		CheckBody(*Test, Name, *Body);
		Tour.FirstBody = Mesh;
		Press(EKeys::B);
		return false;
	case 1:
		Test->TestTrue(Name + TEXT(": B troca o corpo"), Mesh != Tour.FirstBody);
		CheckBody(*Test, Name + TEXT(", com o outro corpo"), *Body);
		Press(EKeys::B);
		return false;
	case 2:
		Test->TestTrue(Name + TEXT(": B volta ao primeiro corpo"), Mesh == Tour.FirstBody);
		if (Tour.Maps.Num() <= 2) // No prédio da criatura não há arma.
		{
			Press(EKeys::RightMouseButton);
			return false;
		}
		break;
	case 3:
		CheckGun(*Test, Name, *Body, 0.0);
		Player->MoveAimCursor(FVector2D(0.5, -0.5));
		return false;
	case 4:
		CheckGun(*Test, Name + TEXT(", com o mouse para o lado"), *Body, 8.0);
		TDGSendKey(*Player, EKeys::RightMouseButton, IE_Released);
		break;
	}
	Tour.Step = -1; // Saindo do mapa.
	Press(EKeys::M);
	return false;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGDummyMapsTest, "TerraDaGaroa.Body.DummyInEveryMap", TDGTestFlags)

bool FTDGDummyMapsTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(TEXT("/Game/TDG/Prototypes/Camera/L_Prototype_Camera"));
	ADD_LATENT_AUTOMATION_COMMAND(FTDGDummyTourCommand(this, TDGDummyTest::FTour()));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
