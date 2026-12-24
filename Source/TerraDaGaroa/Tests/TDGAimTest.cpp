// Terra da Garoa

#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "Camera/TDGFrame.h"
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

	/** Personagem armado, já na opção e na mira pedidas. */
	ATDGCharacter* SpawnShooter(FTDGTestWorld& World, ETDGPrototypeSetup Setup, bool bLockOn = false)
	{
		ATDGCharacter* Character = World.SpawnPlayer<ATDGPrototypeController>();
		Character->GetCombat()->SetWeapons(NewObject<UTDGWeaponConfig>(), NewObject<UTDGWeaponConfig>());
		ATDGPrototypeController* Player = CastChecked<ATDGPrototypeController>(Character->GetController());
		Player->SetSetup(Setup);
		Player->SetLockOn(bLockOn);
		World.Advance(0.2f);
		return Character;
	}

	/** Alvo que aguenta mais de um tiro. */
	ATDGPrototypeTarget* SpawnToughTarget(FTDGTestWorld& World, double X, double Y, float Health)
	{
		const FTransform Place(FVector(X, Y, 87));
		ATDGPrototypeTarget* Target = World.GetTestWorld()->SpawnActorDeferred<ATDGPrototypeTarget>(ATDGPrototypeTarget::StaticClass(), Place);
		Target->SetMaxHealth(Health);
		Target->FinishSpawning(Place);
		return Target;
	}

	/** Câmera fixa olhando para um ponto, como as das zonas. */
	void LookFrom(FTDGTestWorld& World, ATDGPlayerController& Player, const FVector& Location, const FVector& Focus)
	{
		// Sem um jogador local, a Unreal espera a câmera vir da rede e não a atualiza.
		Player.PlayerCameraManager->bUseClientSideCameraUpdates = false;
		Player.SetViewTarget(World.GetTestWorld()->SpawnActor<ACameraActor>(Location, (Focus - Location).Rotation()));
		World.Advance(0.05f);
	}

	/** Leva o cursor até onde um ponto do mundo aparece na tela. */
	void PointAt(FTDGTestWorld& World, ATDGPlayerController& Player, const UTDGCombatComponent& Combat, const FVector& Point)
	{
		const FTDGFrameView View = Player.GetFrameView();
		Player.MoveAimCursor(View.Project(Point).Position - View.Project(Combat.GetAimPoint()).Position);
		World.Advance(0.05f);
	}

	/** Para onde sairia um disparo, em graus à direita da frente do corpo. */
	float ShotSide(const ATDGCharacter& Character)
	{
		const FTDGAttackResult Shot = Character.GetCombat()->PreviewShot();
		return static_cast<float>(FMath::FindDeltaAngleDegrees(Character.GetActorRotation().Yaw, (Shot.End - Shot.Start).Rotation().Yaw));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGAimLimitTest, "TerraDaGaroa.Aim.CursorOnlyAdjusts", TDGTestFlags)

bool FTDGAimLimitTest::RunTest(const FString& Parameters)
{
	// O corpo olha para 170°, para a conta passar pela virada de 180°.
	const auto Limit = [](double Side, double Height)
	{
		return TDGAimRules::LimitAim(170.0, FRotator(Height, 170.0 + Side, 0.0).Vector() * 500.0, 15.f, 20.f);
	};
	TestTrue(TEXT("Dentro do limite, a mira vai até o cursor"), Limit(12.0, 5.0).Equals(FRotator(5.0, 12.0, 0.0), 0.01));
	TestTrue(TEXT("Fora dele, para na borda"), Limit(40.0, 0.0).Equals(FRotator(0.0, 15.0, 0.0), 0.01));
	TestTrue(TEXT("Dos dois lados"), Limit(-40.0, 0.0).Equals(FRotator(0.0, -15.0, 0.0), 0.01));
	TestTrue(TEXT("E na altura"), Limit(0.0, -60.0).Equals(FRotator(-20.0, 0.0, 0.0), 0.01));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGAimCursorTest, "TerraDaGaroa.Aim.CursorFollowsScreenAndBody", TDGTestFlags)

bool FTDGAimCursorTest::RunTest(const FString& Parameters)
{
	TDGExpectMissingInputAssets(*this);

	// Com a câmera de frente, a direita da tela é a esquerda do personagem.
	struct FCase { FVector Camera; float ViewYaw; float RightOfScreen; const TCHAR* Name; };
	const FCase Cases[] = {
		{ FVector(-500, 0, 420), 0.f, 1.f, TEXT("câmera atrás") },
		{ FVector(900, 0, 420), 180.f, -1.f, TEXT("câmera de frente") },
	};
	for (const ETDGPrototypeSetup Setup : { ETDGPrototypeSetup::A, ETDGPrototypeSetup::B })
	{
		for (const FCase& Case : Cases)
		{
			const FString Name = StaticEnum<ETDGPrototypeSetup>()->GetNameStringByValue(static_cast<int64>(Setup)) + TEXT(", ") + Case.Name;
			FTDGTestWorld World;
			const ATDGCharacter* Character = TDGAimTest::SpawnShooter(World, Setup);
			ATDGPlayerController* Player = CastChecked<ATDGPlayerController>(Character->GetController());
			TDGAimTest::LookFrom(World, *Player, Case.Camera, FVector(200, 0, 130));

			Player->SetAiming(true);
			World.Advance(0.4f);
			TestTrue(Name + TEXT(": a mira começa reta"), FMath::Abs(TDGAimTest::ShotSide(*Character)) < 0.1f);

			Player->MoveAimCursor(FVector2D(0.04, 0.0));
			World.Advance(0.05f);
			const float Side = TDGAimTest::ShotSide(*Character) * Case.RightOfScreen;
			TestTrue(FString::Printf(TEXT("%s: cursor para a direita leva a mira para a direita da tela (%.1f°)"), *Name, Side), Side > 1.f && Side < 14.f);

			Player->MoveAimCursor(FVector2D(1.0, 0.0));
			World.Advance(0.05f);
			TestTrue(Name + TEXT(": o cursor não passa do limite"), FMath::IsNearlyEqual(TDGAimTest::ShotSide(*Character) * Case.RightOfScreen, 15.f, 0.1f));

			// Vira o corpo pelas teclas, sem tocar no mouse.
			Character->GetLocomotion()->SetMoveInput(TDGAimTest::Right, Case.ViewYaw);
			World.Advance(0.2f);
			Character->GetLocomotion()->SetMoveInput(FVector2D::ZeroVector, Case.ViewYaw);
			World.Advance(0.05f);
			TestTrue(Name + TEXT(": as teclas viram o corpo"), FMath::Abs(Character->GetActorRotation().Yaw) > 15.0);
			TestTrue(Name + TEXT(": e o ajuste acompanha"), FMath::IsNearlyEqual(TDGAimTest::ShotSide(*Character) * Case.RightOfScreen, 15.f, 0.5f));

			Player->SetAiming(false);
			Player->SetAiming(true);
			TestTrue(Name + TEXT(": erguer de novo centraliza a mira"), FMath::Abs(TDGAimTest::ShotSide(*Character)) < 0.1f);
			World.ForwardErrorMessages(this);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGAimHeightTest, "TerraDaGaroa.Aim.HeightOnlyOverTargets", TDGTestFlags)

bool FTDGAimHeightTest::RunTest(const FString& Parameters)
{
	TDGExpectMissingInputAssets(*this);
	FTDGTestWorld World;
	const ATDGPrototypeTarget* Target = TDGAimTest::SpawnTarget(World, 400, 0);
	const ATDGCharacter* Character = TDGAimTest::SpawnShooter(World, ETDGPrototypeSetup::A);
	const UTDGCombatComponent* Combat = Character->GetCombat();
	ATDGPlayerController* Player = CastChecked<ATDGPlayerController>(Character->GetController());
	TDGAimTest::LookFrom(World, *Player, FVector(-300, 350, 380), FVector(300, 0, 100));
	Player->SetAiming(true);
	World.Advance(0.4f);

	const FVector Center = Target->GetActorLocation();
	TDGAimTest::PointAt(World, *Player, *Combat, Center + FVector(0, 0, 75));
	const FTDGAttackResult High = Combat->PreviewShot();
	TestTrue(FString::Printf(TEXT("Cursor no alto do alvo leva o tiro para lá (%.0f cm acima do centro)"), High.End.Z - Center.Z), High.bHitTarget && High.End.Z > Center.Z + 60.0);

	TDGAimTest::PointAt(World, *Player, *Combat, Center - FVector(0, 0, 40));
	const FTDGAttackResult Low = Combat->PreviewShot();
	TestTrue(TEXT("Cursor embaixo, para baixo"), Low.bHitTarget && Low.End.Z < Center.Z);

	// O chão ao lado do alvo, bem abaixo da altura da arma.
	TDGAimTest::PointAt(World, *Player, *Combat, FVector(400, 100, 5));
	const FTDGAttackResult Aside = Combat->PreviewShot();
	TestFalse(TEXT("Ao lado dele, não acerta"), Aside.bHitTarget);
	TestTrue(TEXT("E o tiro sai reto, em vez de ir ao chão"), FMath::IsNearlyEqual(Aside.Start.Z, Aside.End.Z, 0.1));

	World.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGHeadShotTest, "TerraDaGaroa.Aim.HeadShotsHurtMore", TDGTestFlags)

bool FTDGHeadShotTest::RunTest(const FString& Parameters)
{
	TDGExpectMissingInputAssets(*this);

	/** Quantos tiros derrubam um alvo de vida 2, com o cursor nesta altura em relação ao centro dele. */
	const auto ShotsToFall = [this](float Height, bool bLockOn)
	{
		FTDGTestWorld World;
		const ATDGPrototypeTarget* Target = TDGAimTest::SpawnToughTarget(World, 400, 0, 2.f);
		const ATDGCharacter* Character = TDGAimTest::SpawnShooter(World, ETDGPrototypeSetup::A, bLockOn);
		UTDGCombatComponent* Combat = Character->GetCombat();
		ATDGPlayerController* Player = CastChecked<ATDGPlayerController>(Character->GetController());
		TDGAimTest::LookFrom(World, *Player, FVector(-300, 350, 380), FVector(300, 0, 100));
		Player->SetAiming(true);
		World.Advance(0.4f);
		TDGAimTest::PointAt(World, *Player, *Combat, Target->GetActorLocation() + FVector(0, 0, Height));

		int32 Shots = 0;
		while (Target->CanBeTargeted() && Shots < 5)
		{
			Combat->Attack();
			World.Advance(1.f);
			++Shots;
		}
		World.ForwardErrorMessages(this);
		return Shots;
	};
	TestEqual(TEXT("Com o cursor na cabeça, um tiro derruba"), ShotsToFall(68.f, false), 1);
	TestEqual(TEXT("No peito são dois"), ShotsToFall(20.f, false), 2);
	TestEqual(TEXT("A trava mira no corpo, mesmo com o cursor na cabeça"), ShotsToFall(68.f, true), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGAimTurnTest, "TerraDaGaroa.Aim.KeysTurnFinely", TDGTestFlags)

bool FTDGAimTurnTest::RunTest(const FString& Parameters)
{
	TDGExpectMissingInputAssets(*this);
	for (const ETDGPrototypeSetup Setup : { ETDGPrototypeSetup::A, ETDGPrototypeSetup::B })
	{
		const FString Name = StaticEnum<ETDGPrototypeSetup>()->GetNameStringByValue(static_cast<int64>(Setup));
		FTDGTestWorld World;
		const ATDGCharacter* Character = TDGAimTest::SpawnShooter(World, Setup);
		Character->GetCombat()->SetAiming(true);
		World.Advance(0.3f);

		Character->GetLocomotion()->SetMoveInput(TDGAimTest::Right, 0.f);
		World.Advance(0.1f);
		Character->GetLocomotion()->SetMoveInput(FVector2D::ZeroVector, 0.f);
		World.Advance(0.3f);
		const double Yaw = Character->GetActorRotation().Yaw;
		TestTrue(FString::Printf(TEXT("%s: um toque curto vira poucos graus e para (%.1f°)"), *Name, Yaw), Yaw > 6.0 && Yaw < 16.0);
		World.ForwardErrorMessages(this);
	}
	return true;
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
	const ATDGCharacter* Character = TDGAimTest::SpawnShooter(World, ETDGPrototypeSetup::A, true);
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

		const ATDGCharacter* Character = TDGAimTest::SpawnShooter(World, Case.Setup, true);
		UTDGCombatComponent* Combat = Character->GetCombat();
		UTDGLocomotionComponent* Locomotion = Character->GetLocomotion();

		// Ergue a arma com o D de andar já pressionado, tendo um alvo daquele lado.
		Locomotion->SetMoveInput(TDGAimTest::Right, Case.ViewYaw);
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
	for (const ETDGPrototypeSetup Setup : { ETDGPrototypeSetup::A, ETDGPrototypeSetup::B })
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

	// O direcional vira o corpo: no tanque pelo corpo, no relativo pela tela.
	for (const ETDGPrototypeSetup Setup : { ETDGPrototypeSetup::A, ETDGPrototypeSetup::B })
	{
		FTDGTestWorld World;
		const ATDGCharacter* Character = TDGAimTest::SpawnShooter(World, Setup);
		Character->GetCombat()->SetAiming(true);
		Character->GetLocomotion()->SetMoveInput(TDGAimTest::Right, 180.f);
		World.Advance(1.f);
		const double Yaw = Character->GetActorRotation().Yaw;
		if (Setup == ETDGPrototypeSetup::A)
		{
			TestTrue(TEXT("A: D gira o corpo para a direita dele"), Yaw > 90.0 && Yaw < 130.0);
		}
		else
		{
			TestTrue(TEXT("B: D vira o corpo para a direita da tela"), TDGAngleBetween(Yaw, -90.f) < 1.f);
		}
		World.ForwardErrorMessages(this);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGSameCombatTest, "TerraDaGaroa.Aim.SameDamageInEverySetup", TDGTestFlags)

bool FTDGSameCombatTest::RunTest(const FString& Parameters)
{
	TDGExpectMissingInputAssets(*this);
	for (const ETDGPrototypeSetup Setup : { ETDGPrototypeSetup::A, ETDGPrototypeSetup::B })
	{
		for (const bool bLockOn : { false, true })
		{
			const FString Name = StaticEnum<ETDGPrototypeSetup>()->GetNameStringByValue(static_cast<int64>(Setup)) + (bLockOn ? TEXT(", trava") : TEXT(", corpo"));
			FTDGTestWorld World;
			const ATDGPrototypeTarget* Target = TDGAimTest::SpawnTarget(World, 700, 150);
			int32 Shots = 0;
			int32 Hits = 0;

			const ATDGCharacter* Character = TDGAimTest::SpawnShooter(World, Setup, bLockOn);
			UTDGCombatComponent* Combat = Character->GetCombat();
			Combat->OnAttack.AddLambda([&](const FTDGAttackResult& Result)
			{
				++Shots;
				Hits += Result.bHitTarget ? 1 : 0;
			});

			Combat->SetAiming(true);
			Combat->SetAimPoint(Target->GetActorLocation()); // A trava não usa.
			World.Advance(0.5f);
			Combat->Attack();
			World.Advance(0.2f);

			TestEqual(Name + TEXT(": um disparo"), Shots, 1);
			TestEqual(Name + TEXT(": acertou"), Hits, 1);
			TestFalse(Name + TEXT(": o mesmo alvo cai com o mesmo dano"), Target->CanBeTargeted());
			World.ForwardErrorMessages(this);
		}
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
