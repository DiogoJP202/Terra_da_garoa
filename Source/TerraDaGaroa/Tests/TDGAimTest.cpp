// Terra da Garoa

#include "Camera/CameraComponent.h"
#include "Camera/TDGCameraDirectorComponent.h"
#include "Character/TDGLocomotionComponent.h"
#include "Combat/TDGAimRules.h"
#include "Combat/TDGCombatComponent.h"
#include "Combat/TDGWeaponConfig.h"
#include "Misc/AutomationTest.h"
#include "Prototype/TDGPrototypeController.h"
#include "Prototype/TDGPrototypeTarget.h"
#include "Tests/TDGTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TDGAimTest
{
	const FVector2D Right(1, 0);
	const FVector2D Forward(0, 1);

	ATDGPrototypeTarget* SpawnTarget(FTDGTestWorld& World, double X, double Y)
	{
		return World.GetTestWorld()->SpawnActor<ATDGPrototypeTarget>(FVector(X, Y, 87), FRotator::ZeroRotator);
	}

	/** Personagem armado, já na opção pedida. */
	ATDGCharacter* SpawnShooter(FTDGTestWorld& World, ETDGPrototypeSetup Setup)
	{
		ATDGCharacter* Character = World.SpawnPlayer<ATDGPrototypeController>();
		Character->GetCombat()->SetWeapons(NewObject<UTDGWeaponConfig>(), NewObject<UTDGWeaponConfig>());
		CastChecked<ATDGPrototypeController>(Character->GetController())->SetSetup(Setup);
		World.Advance(0.2f);
		return Character;
	}

	/** Em terceira pessoa, gira a visão até o ponto ficar no centro da tela. */
	void LookAt(FTDGTestWorld& World, ATDGPrototypeController& Player, const FVector& Point)
	{
		// A câmera orbita o corpo, então cada giro muda um pouco o ângulo necessário.
		for (int32 Step = 0; Step < 30; ++Step)
		{
			const UCameraComponent* Camera = Player.GetViewTarget()->FindComponentByClass<UCameraComponent>();
			Player.SetControlRotation((Point - Camera->GetComponentLocation()).Rotation());
			World.Advance(FTDGTestWorld::FrameTime);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGAimRulesTest, "TerraDaGaroa.Aim.SideRules", TDGTestFlags)

bool FTDGAimRulesTest::RunTest(const FString& Parameters)
{
	const FVector Ahead(500, 0, 0);
	const FVector Right(0, 1, 0);
	const auto Score = [&](const FVector& Candidate) { return TDGAimRules::SideScore(Ahead, Candidate, Right); };

	TestTrue(TEXT("Um alvo à direita serve"), Score(FVector(500, 200, 0)) > 0.f);
	TestEqual(TEXT("Um à esquerda não"), Score(FVector(500, -200, 0)), TDGAimRules::NotOnSide);
	TestEqual(TEXT("Um quase alinhado não está ao lado"), Score(FVector(900, 10, 0)), TDGAimRules::NotOnSide);
	TestTrue(TEXT("Entre dois à direita vence o vizinho"), Score(FVector(500, 200, 0)) > Score(FVector(100, 500, 0)));

	TestTrue(TEXT("Apertar D é um pedido"), TDGAimRules::IsNewPress(FVector2D::ZeroVector, FVector2D(1, 0)));
	TestFalse(TEXT("Continuar segurando não é outro"), TDGAimRules::IsNewPress(FVector2D(1, 0), FVector2D(1, 0)));
	TestTrue(TEXT("Somar D ao W é"), TDGAimRules::IsNewPress(FVector2D(0, 1), FVector2D(1, 1)));
	TestFalse(TEXT("Soltar não é"), TDGAimRules::IsNewPress(FVector2D(1, 0), FVector2D::ZeroVector));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGAimLockTest, "TerraDaGaroa.Aim.LocksNearestAhead", TDGTestFlags)

bool FTDGAimLockTest::RunTest(const FString& Parameters)
{
	TDGExpectMissingInputAssets(*this);
	FTDGTestWorld World;
	const ATDGCharacter* Character = TDGAimTest::SpawnShooter(World, ETDGPrototypeSetup::A);
	UTDGCombatComponent* Combat = Character->GetCombat();

	const auto LockNow = [&World, Combat]()
	{
		Combat->SetAiming(true);
		World.Advance(0.1f);
		AActor* Locked = Combat->GetLockedTarget();
		Combat->SetAiming(false);
		return Locked;
	};

	ATDGPrototypeTarget* Behind = TDGAimTest::SpawnTarget(World, -200, 0);
	TestNull(TEXT("Quem está atrás do corpo não é travado"), LockNow());

	ATDGPrototypeTarget* Far = TDGAimTest::SpawnTarget(World, 1100, 100);
	ATDGPrototypeTarget* Near = TDGAimTest::SpawnTarget(World, 450, -100);
	TestTrue(TEXT("Entre dois à frente vence o mais próximo"), LockNow() == Near);

	AActor* Wall = World.SpawnBlock(FVector(250, -70, 150), FVector(10, 60, 150));
	TestTrue(TEXT("Com uma parede na frente dele, vence o outro"), LockNow() == Far);
	Wall->Destroy();

	Combat->SetAiming(true);
	World.Advance(0.4f);
	TestTrue(TEXT("O corpo vira para o alvo"), TDGAngleBetween(Character->GetActorRotation().Yaw, (Near->GetActorLocation() - Character->GetActorLocation()).Rotation().Yaw) < 1.f);
	Combat->Attack();
	World.Advance(0.2f);
	TestFalse(TEXT("O tiro derruba o alvo travado"), Near->CanBeTargeted());
	TestNull(TEXT("E a trava solta"), Combat->GetLockedTarget());
	Combat->SetAiming(false);
	TestTrue(TEXT("Erguer de novo ignora quem já caiu"), LockNow() == Far);
	TestTrue(TEXT("Quem estava atrás continua de pé"), Behind->CanBeTargeted());

	World.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGAimSwitchTest, "TerraDaGaroa.Aim.SwitchesToTheAskedSide", TDGTestFlags)

bool FTDGAimSwitchTest::RunTest(const FString& Parameters)
{
	TDGExpectMissingInputAssets(*this);

	// Em B a câmera está de frente para o personagem: a direita da tela é a esquerda dele.
	struct FCase { ETDGPrototypeSetup Setup; float ViewYaw; double ExpectedSide; const TCHAR* Name; };
	const FCase Cases[] = {
		{ ETDGPrototypeSetup::A, 180.f, 1.0, TEXT("A: D escolhe a direita do corpo, seja qual for a câmera") },
		{ ETDGPrototypeSetup::B, 180.f, -1.0, TEXT("B: D escolhe a direita da tela, com a câmera de frente") },
		{ ETDGPrototypeSetup::B, 0.f, 1.0, TEXT("B: D escolhe a direita da tela, com a câmera atrás") },
	};
	for (const FCase& Case : Cases)
	{
		FTDGTestWorld World;
		const AActor* Middle = TDGAimTest::SpawnTarget(World, 400, 0);
		const AActor* Sides[] = { TDGAimTest::SpawnTarget(World, 500, -300), TDGAimTest::SpawnTarget(World, 500, 300) };
		const AActor* Expected = Sides[Case.ExpectedSide > 0.0 ? 1 : 0];

		const ATDGCharacter* Character = TDGAimTest::SpawnShooter(World, Case.Setup);
		UTDGCombatComponent* Combat = Character->GetCombat();
		UTDGLocomotionComponent* Locomotion = Character->GetLocomotion();

		// Chega andando para a frente, com a tecla ainda pressionada.
		const FVector2D Walking = Case.ViewYaw == 180.f && Case.Setup == ETDGPrototypeSetup::B ? -TDGAimTest::Forward : TDGAimTest::Forward;
		Locomotion->SetMoveInput(Walking, Case.ViewYaw);
		World.Advance(0.1f);
		Combat->SetAiming(true);
		World.Advance(0.2f);
		TestTrue(FString(Case.Name) + TEXT(" (a tecla de andar não troca o alvo)"), Combat->GetLockedTarget() == Middle);

		Locomotion->SetMoveInput(FVector2D::ZeroVector, Case.ViewYaw);
		World.Advance(0.1f);
		Locomotion->SetMoveInput(TDGAimTest::Right, Case.ViewYaw);
		World.Advance(0.5f);
		TestTrue(Case.Name, Combat->GetLockedTarget() == Expected);
		World.ForwardErrorMessages(this);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGAimStanceTest, "TerraDaGaroa.Aim.FeetStayPlanted", TDGTestFlags)

bool FTDGAimStanceTest::RunTest(const FString& Parameters)
{
	TDGExpectMissingInputAssets(*this);
	for (const ETDGPrototypeSetup Setup : { ETDGPrototypeSetup::A, ETDGPrototypeSetup::B, ETDGPrototypeSetup::C })
	{
		const FString Name = StaticEnum<ETDGPrototypeSetup>()->GetNameStringByValue(static_cast<int64>(Setup));
		FTDGTestWorld World;
		const ATDGCharacter* Character = TDGAimTest::SpawnShooter(World, Setup);
		ATDGPlayerController* Player = CastChecked<ATDGPlayerController>(Character->GetController());

		Character->GetLocomotion()->SetMoveInput(TDGAimTest::Forward, 0.f);
		World.Advance(0.5f);
		TestTrue(Name + TEXT(": andava"), Character->GetVelocity().Size2D() > 100.0);

		Player->SetAiming(true);
		World.Advance(0.3f);
		const FVector Planted = Character->GetActorLocation();
		World.Advance(1.f);
		TestTrue(Name + TEXT(": mirando, não sai do lugar"), FVector::Dist2D(Planted, Character->GetActorLocation()) < 1.0);

		Player->SetAiming(false);
		World.Advance(0.5f);
		TestTrue(Name + TEXT(": ao baixar a arma volta a andar para o mesmo lado"), Character->GetVelocity().X > 100.0);
		World.ForwardErrorMessages(this);
	}

	// Sem alvo, o direcional vira o corpo: no tanque pelo corpo, no relativo pela tela.
	for (const ETDGPrototypeSetup Setup : { ETDGPrototypeSetup::A, ETDGPrototypeSetup::B })
	{
		FTDGTestWorld World;
		const ATDGCharacter* Character = TDGAimTest::SpawnShooter(World, Setup);
		Character->GetCombat()->SetAiming(true);
		Character->GetLocomotion()->SetMoveInput(TDGAimTest::Right, 180.f);
		World.Advance(0.4f);
		const double Yaw = Character->GetActorRotation().Yaw;
		if (Setup == ETDGPrototypeSetup::A)
		{
			TestTrue(TEXT("A: sem alvo, D gira o corpo para a direita dele"), Yaw > 20.0 && Yaw < 90.0);
		}
		else
		{
			TestTrue(TEXT("B: sem alvo, D vira o corpo para a direita da tela"), TDGAngleBetween(Yaw, -90.f) < 1.f);
		}
		World.ForwardErrorMessages(this);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGSameCombatTest, "TerraDaGaroa.Aim.SameDamageInEverySetup", TDGTestFlags)

bool FTDGSameCombatTest::RunTest(const FString& Parameters)
{
	TDGExpectMissingInputAssets(*this);
	for (const ETDGPrototypeSetup Setup : { ETDGPrototypeSetup::A, ETDGPrototypeSetup::B, ETDGPrototypeSetup::C })
	{
		const FString Name = StaticEnum<ETDGPrototypeSetup>()->GetNameStringByValue(static_cast<int64>(Setup));
		FTDGTestWorld World;
		ATDGPrototypeTarget* Target = TDGAimTest::SpawnTarget(World, 700, 150);
		float Damage = 0.f;
		int32 Shots = 0;

		const ATDGCharacter* Character = TDGAimTest::SpawnShooter(World, Setup);
		ATDGPrototypeController* Player = CastChecked<ATDGPrototypeController>(Character->GetController());
		Character->GetCombat()->OnAttack.AddLambda([&](const FTDGAttackResult& Result)
		{
			++Shots;
			Damage += Result.bHitTarget ? 1.f : 0.f;
		});

		Player->SetAiming(true);
		if (Setup == ETDGPrototypeSetup::C)
		{
			TDGAimTest::LookAt(World, *Player, Target->GetActorLocation());
			TestNull(TEXT("C: quem mira é o jogador, não há trava"), Character->GetCombat()->GetLockedTarget());
		}
		World.Advance(0.5f);
		Character->GetCombat()->Attack();
		World.Advance(0.2f);

		TestEqual(Name + TEXT(": um disparo"), Shots, 1);
		TestEqual(Name + TEXT(": acertou"), Damage, 1.f);
		TestFalse(Name + TEXT(": o mesmo alvo cai com o mesmo dano"), Target->CanBeTargeted());
		World.ForwardErrorMessages(this);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGCrosshairCornerTest, "TerraDaGaroa.Aim.CornerBlocksShotUnderCrosshair", TDGTestFlags)

bool FTDGCrosshairCornerTest::RunTest(const FString& Parameters)
{
	TDGExpectMissingInputAssets(*this);
	FTDGTestWorld World;
	ATDGPrototypeTarget* Target = TDGAimTest::SpawnTarget(World, 600, 0);
	const ATDGCharacter* Character = TDGAimTest::SpawnShooter(World, ETDGPrototypeSetup::C);
	ATDGPrototypeController* Player = CastChecked<ATDGPrototypeController>(Character->GetController());

	// A câmera olha por cima do ombro direito. A quina cobre o corpo, mas não a visão.
	AActor* Corner = World.SpawnBlock(FVector(60, -30, 150), FVector(5, 40, 150));
	Player->SetAiming(true);
	TDGAimTest::LookAt(World, *Player, Target->GetActorLocation());
	World.Advance(0.3f);
	const double MissBy = FVector::Dist2D(Player->GetCameraDirector()->GetAimPoint(), Target->GetActorLocation());
	TestTrue(FString::Printf(TEXT("A mira está sobre o alvo (a %.0f cm do centro dele)"), MissBy), MissBy < 40.0);

	Character->GetCombat()->Attack();
	World.Advance(0.8f);
	TestTrue(TEXT("Mas a quina entre a arma e o alvo para o tiro"), Target->CanBeTargeted());

	Corner->Destroy();
	Character->GetCombat()->Attack();
	World.Advance(0.2f);
	TestFalse(TEXT("Sem a quina, o mesmo tiro acerta"), Target->CanBeTargeted());

	World.ForwardErrorMessages(this);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
