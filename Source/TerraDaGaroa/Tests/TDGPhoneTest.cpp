// Terra da Garoa

#include "Misc/AutomationTest.h"
#include "Prototype/TDGPrototypeRoomPhone.h"
#include "Tests/TDGCreatureStage.h"
#include "Tests/TDGTestBuilding.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TDGPhoneTest
{
	/** A planta do protótipo com um telefone na sala de serviço, e a lista do que soou. */
	struct FPhoneBuilding : public FTDGTestBuilding
	{
		TArray<FTDGNoise> Noises;
		TArray<ETDGRoomPhoneState> Changes;
		ATDGPrototypeRoomPhone* Phone = nullptr;

		FPhoneBuilding()
		{
			Phone = GetTestWorld()->SpawnActor<ATDGPrototypeRoomPhone>(At(3, 6.2), FRotator(0, 90, 0));
			Phone->OnChanged.AddLambda([this](ETDGRoomPhoneState State) { Changes.Add(State); });
			Sound->OnNoise.AddLambda([this](const FTDGNoise& Noise) { Noises.Add(Noise); });
		}

		int32 Count(ETDGNoiseKind Kind) const
		{
			return Noises.FilterByPredicate([Kind](const FTDGNoise& Noise) { return Noise.Kind == Kind; }).Num();
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGPhoneRingsTest, "TerraDaGaroa.Phone.RingsUntilSomeoneComes", TDGTestFlags)

bool FTDGPhoneRingsTest::RunTest(const FString& Parameters)
{
	const auto At = &FTDGTestBuilding::At;
	TDGPhoneTest::FPhoneBuilding World;
	ATDGPrototypeRoomPhone& Phone = *World.Phone;

	TestTrue(TEXT("Livre, ele toca"), Phone.StartRinging() && Phone.GetState() == ETDGRoomPhoneState::Ringing);
	TestFalse(TEXT("Tocando, está ocupado"), Phone.StartRinging());
	World.Advance(24.f);
	TestTrue(TEXT("Em 24 s, cinco toques"), World.Count(ETDGNoiseKind::PhoneRing) == 5 && World.Noises.Num() == 5);
	TestTrue(TEXT("Todos são o mesmo barulho"), World.Noises[0].OriginId == World.Noises.Last().OriginId);
	World.Advance(10.f);
	TestTrue(TEXT("Sem ninguém, ele cansa e fica livre"), World.Noises.Num() == 5 && Phone.GetState() == ETDGRoomPhoneState::OnHook && World.Changes.Last() == ETDGRoomPhoneState::OnHook);

	// Quem joga pode ficar ao lado, e alguém atrás da parede não alcança.
	ATDGCharacter* Player = World.SpawnPlayer(At(3, 7));
	ATDGCharacter* Someone = World.GetTestWorld()->SpawnActor<ATDGCharacter>(At(3, 5.4), FRotator::ZeroRotator);
	Phone.StartRinging();
	World.Advance(3.f);
	TestTrue(TEXT("Quem joga não esbarra no fone, nem quem está do outro lado da parede"), Phone.GetState() == ETDGRoomPhoneState::Ringing);
	TestFalse(TEXT("No gancho, não há o que usar"), Phone.CanInteract());
	Phone.StopRinging();
	World.Noises.Reset();
	World.Advance(6.f);
	TestTrue(TEXT("Quando quem ligou desiste, ele se cala"), World.Noises.IsEmpty() && Phone.GetState() == ETDGRoomPhoneState::OnHook);

	Player->Destroy();
	Someone->SetActorLocation(At(4, 6.8));
	Phone.StartRinging();
	const int32 LastCall = World.Noises[0].OriginId;
	World.Advance(0.8f);
	TestTrue(TEXT("Mesmo com alguém ao lado, o primeiro toque se ouve inteiro"), Phone.GetState() == ETDGRoomPhoneState::Ringing);
	World.Advance(0.5f);
	TestTrue(TEXT("Depois, quem está ao lado derruba o fone"), Phone.GetState() == ETDGRoomPhoneState::OffHook && World.Changes.Last() == ETDGRoomPhoneState::OffHook);
	TestTrue(TEXT("O barulho é de quem derrubou"), World.Noises.Last().Kind == ETDGNoiseKind::HandsetDrop && World.Noises.Last().EmitterId == Someone->GetUniqueID());
	World.Noises.Reset();
	World.Advance(10.f);
	TestTrue(TEXT("Fora do gancho, não toca mais e dá ocupado"), World.Noises.IsEmpty() && !Phone.StartRinging());
	Phone.StopRinging();
	TestTrue(TEXT("Quem ligou não consegue pôr o fone no gancho de longe"), Phone.GetState() == ETDGRoomPhoneState::OffHook);

	TestTrue(TEXT("Quem joga põe o fone no gancho"), Phone.CanInteract());
	Phone.Interact(nullptr);
	TestTrue(TEXT("e ele volta a ficar livre"), Phone.GetState() == ETDGRoomPhoneState::OnHook && World.Count(ETDGNoiseKind::PhoneHook) == 1 && Phone.StartRinging());
	TestTrue(TEXT("Outra ligação é outro barulho"), World.Noises.Last().OriginId != LastCall);
	return true;
}

namespace TDGPhoneTest
{
	/** Ela vai até um telefone que toca na sala de serviço, saindo de cada ponta do prédio, e depois segue a vida. */
	struct FAnswerScene : public FTDGCreatureScene
	{
		const TArray<FVector2D> Starts = { { 1450, 150 }, { 1250, 800 }, { 300, 150 }, { 750, 850 } };
		ATDGPrototypeRoomPhone* Phone = nullptr;
		int32 Turn = -1;
		float RangAt = 0.f;
		float AnsweredAt = 0.f;
		int32 Rings = 0;

		virtual void Start(FAutomationTestBase& Test) override
		{
			Phone = Stage.World->SpawnActor<ATDGPrototypeRoomPhone>(FVector(10, 940, 130), FRotator::ZeroRotator);
			Stage.Sound->OnNoise.AddLambda([this](const FTDGNoise& Noise) { Rings += Noise.Kind == ETDGNoiseKind::PhoneRing ? 1 : 0; });
			Stage.MovePlayer(FVector2D(1500, -300));
			Next();
		}

		void Next()
		{
			++Turn;
			if (Starts.IsValidIndex(Turn))
			{
				Stage.CloseDoors();
				Stage.Respawn(Starts[Turn], Turn + 1);
				RangAt = Elapsed + 0.5f;
				AnsweredAt = 0.f;
				Rings = 0;
			}
		}

		virtual bool Tick(FAutomationTestBase& Test) override
		{
			const FString Where = FString::Printf(TEXT("Saindo de %s"), *Starts[Turn].ToString());
			if (RangAt > 0.f && Elapsed >= RangAt)
			{
				Test.TestTrue(Where + TEXT(", o telefone toca"), Phone->StartRinging());
				RangAt = -Elapsed;
			}
			if (RangAt > 0.f)
			{
				return false;
			}
			if (AnsweredAt == 0.f)
			{
				if (Phone->GetState() == ETDGRoomPhoneState::Ringing)
				{
					return false;
				}
				AnsweredAt = Elapsed;
				Test.TestTrue(FString::Printf(TEXT("%s, ela derrubou o fone em %.1f s, no toque %d"), *Where, Elapsed + RangAt, Rings), Phone->GetState() == ETDGRoomPhoneState::OffHook);
				Test.AddInfo(FString::Printf(TEXT("%s: %.1f s, %d toques"), *Where, Elapsed + RangAt, Rings));
				Rings = 0;
				return false;
			}
			const bool bLeft = Stage.GetRoom(Stage.Creature->GetActorLocation()) != Stage.GetRoom(Phone->GetActorLocation());
			if (!bLeft && Elapsed - AnsweredAt < 60.f)
			{
				return false;
			}
			Test.TestTrue(FString::Printf(TEXT("%s, ela procura e depois sai da sala, em %.0f s"), *Where, Elapsed - AnsweredAt), bLeft);
			Test.TestEqual(Where + TEXT(", com o fone caído ele não toca mais"), Rings, 0);
			Test.AddInfo(FString::Printf(TEXT("%s: saiu da sala em %.0f s"), *Where, Elapsed - AnsweredAt));
			Phone->Interact(nullptr);
			Next();
			return !Starts.IsValidIndex(Turn);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGPhoneAnswerTest, "TerraDaGaroa.Phone.CreatureKnocksItOff", TDGTestFlags)

bool FTDGPhoneAnswerTest::RunTest(const FString& Parameters)
{
	TDGPlayScene<TDGPhoneTest::FAnswerScene>(*this);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
