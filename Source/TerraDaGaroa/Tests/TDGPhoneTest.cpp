// Terra da Garoa

#include "Environment/TDGLockComponent.h"
#include "Misc/AutomationTest.h"
#include "Prototype/TDGPhoneCallComponent.h"
#include "Prototype/TDGPrototypeNote.h"
#include "Prototype/TDGPrototypePayphone.h"
#include "Prototype/TDGPrototypeRoomPhone.h"
#include "Prototype/TDGPrototypeVisitor.h"
#include "Puzzles/TDGPuzzleComponent.h"
#include "Sound/TDGEarComponent.h"
#include "Tests/TDGTestBuilding.h"
#include "Tests/TDGVisitor.h"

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

	/** A malha em que o fone aparece. Nenhuma, se ele está na mão de alguém. */
	FString SeeHandset(ATDGPrototypePhone& Phone)
	{
		FString Seen;
		for (const TCHAR* Part : { TEXT("HookedMesh"), TEXT("HangingMesh") })
		{
			Seen += CastChecked<USceneComponent>(Phone.GetDefaultSubobjectByName(Part))->IsVisible() ? Part : TEXT("");
		}
		return Seen;
	}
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
	if (!TestTrue(TEXT("Em 24 s, cinco toques"), World.Count(ETDGNoiseKind::PhoneRing) == 5 && World.Noises.Num() == 5))
	{
		return false;
	}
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
	if (!TestTrue(TEXT("Livre outra vez, ele toca de novo"), Phone.StartRinging()))
	{
		return false;
	}
	const int32 LastCall = World.Noises[0].OriginId;
	World.Advance(0.8f);
	TestTrue(TEXT("Mesmo com alguém ao lado, o primeiro toque se ouve inteiro"), Phone.GetState() == ETDGRoomPhoneState::Ringing);
	World.Advance(0.5f);
	TestTrue(TEXT("Depois, quem está ao lado derruba o fone"), Phone.GetState() == ETDGRoomPhoneState::OffHook && World.Changes.Last() == ETDGRoomPhoneState::OffHook);
	TestEqual(TEXT("que fica pendurado"), TDGPhoneTest::SeeHandset(Phone), FString(TEXT("HangingMesh")));
	TestTrue(TEXT("O barulho é de quem derrubou"), World.Noises.Last().Kind == ETDGNoiseKind::HandsetDrop && World.Noises.Last().EmitterId == Someone->GetUniqueID());
	World.Noises.Reset();
	World.Advance(10.f);
	TestTrue(TEXT("Fora do gancho, não toca mais e dá ocupado"), World.Noises.IsEmpty() && !Phone.StartRinging());
	Phone.StopRinging();
	TestTrue(TEXT("Quem ligou não consegue pôr o fone no gancho de longe"), Phone.GetState() == ETDGRoomPhoneState::OffHook);

	TestTrue(TEXT("Quem joga põe o fone no gancho"), Phone.CanInteract());
	Phone.Interact(nullptr);
	TestTrue(TEXT("e ele volta a ficar livre"), Phone.GetState() == ETDGRoomPhoneState::OnHook && World.Count(ETDGNoiseKind::PhoneHook) == 1 && Phone.StartRinging());
	TestEqual(TEXT("com o fone no lugar"), TDGPhoneTest::SeeHandset(Phone), FString(TEXT("HookedMesh")));
	TestTrue(TEXT("Outra ligação é outro barulho"), World.Noises.Last().OriginId != LastCall);
	return true;
}

namespace TDGPhoneTest
{
	/** A mesma planta com dois telefones, um orelhão na rua e alguém para usá-lo. */
	struct FCallBuilding : public FPhoneBuilding
	{
		ATDGPrototypeRoomPhone* Reception = nullptr;
		ATDGPrototypePayphone* Payphone = nullptr;
		ATDGPrototypeVisitor* Body = nullptr;
		UTDGEarComponent* Ear = nullptr;

		/** Por onde a ligação passou, na ordem. */
		TArray<ETDGCallState> Calls;

		/** O fone caindo, como quem ligou o ouviu na hora. */
		FTDGCue Drop;

		FCallBuilding()
		{
			Phone->SetExtension(TEXT("2131"));
			Reception = GetTestWorld()->SpawnActor<ATDGPrototypeRoomPhone>(At(4.6, 5.8), FRotator(0, -90, 0));
			Reception->SetExtension(TEXT("2114"));
			const FTransform Place(FRotator(0, -90, 0), FVector(720, -60, 0));
			Payphone = GetTestWorld()->SpawnActorDeferred<ATDGPrototypePayphone>(ATDGPrototypePayphone::StaticClass(), Place);
			Payphone->GetCall().SetPhones({ Phone, Reception });
			Payphone->GetCall().OnChanged.AddLambda([this](ETDGCallState State) { Calls.Add(State); });
			Payphone->FinishSpawning(Place);
			Body = SpawnPlayer<ATDGPlayerController, ATDGPrototypeVisitor>(FVector(720, -160, 90), 90.f);
			Ear = Body->FindComponentByClass<UTDGEarComponent>();
			Sound->OnNoise.AddLambda([this](const FTDGNoise& Noise) { Drop = Noise.Kind == ETDGNoiseKind::HandsetDrop ? Ear->MakeCue(Noise) : Drop; });
			Advance(0.1f);
		}

		ETDGCallState GetCall() const { return Payphone->GetCall().GetState(); }

		/** Digita tudo de uma vez e espera a mão terminar. */
		void Dial(const TCHAR* Number)
		{
			for (const TCHAR* Digit = Number; *Digit; ++Digit)
			{
				Payphone->Press(*Digit - TEXT('0'));
			}
			for (float Waited = 0.f; !Payphone->GetMotion().IsIdle() && Waited < 10.f; Waited += FrameTime)
			{
				Advance(FrameTime);
			}
		}

		/** O tom que está no fone agora. Unknown se nenhum, ou se há mais de um. */
		ETDGNoiseKind GetTone() const
		{
			const TArray<FTDGNoise> Tones = Sound->GetSources().FilterByPredicate([](const FTDGNoise& Source) { return !Source.bOutdoors; });
			return Tones.Num() == 1 ? Tones[0].Kind : ETDGNoiseKind::Unknown;
		}

		/** Alguém da casa chega ao telefone e esbarra nele. */
		AActor* SendSomeoneTo(const ATDGPrototypeRoomPhone& Where)
		{
			AActor* Someone = GetTestWorld()->SpawnActor<ATDGCharacter>(Where.GetActorLocation() * FVector(1, 1, 0) + Where.GetActorForwardVector() * 80.0 + FVector(0, 0, 90), FRotator::ZeroRotator);
			Advance(1.5f);
			return Someone;
		}

		/** Volume com que quem usa o orelhão ouve um ruído feito neste ponto. */
		float HearAt(ETDGNoiseKind Kind, const FVector& Place)
		{
			Sound->MakeNoise(Kind, Place, nullptr);
			return Ear->MakeCue(Noises.Last()).Volume;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGPhoneCallTest, "TerraDaGaroa.Phone.CallOpensALine", TDGTestFlags)

bool FTDGPhoneCallTest::RunTest(const FString& Parameters)
{
	const auto At = &FTDGTestBuilding::At;
	TDGExpectMissingInputAssets(*this);
	TDGPhoneTest::FCallBuilding World;
	ATDGPrototypePayphone& Payphone = *World.Payphone;
	const FVector Service = At(4, 7);

	Payphone.Interact(World.Body);
	TestTrue(TEXT("Com o fone na mão, tom de linha"), World.GetCall() == ETDGCallState::Ready && World.GetTone() == ETDGNoiseKind::DialTone);
	TestEqual(TEXT("e o fone sai do gancho"), TDGPhoneTest::SeeHandset(Payphone), FString());
	Payphone.Press(2);
	TestTrue(TEXT("O primeiro número cala o tom"), World.GetCall() == ETDGCallState::Dialing && World.GetTone() == ETDGNoiseKind::Unknown);
	World.Dial(TEXT("13199"));
	TestEqual(TEXT("O que passa de quatro números não conta"), Payphone.GetTyped(), FString(TEXT("2131")));
	TestTrue(TEXT("Com quatro, o telefone daquele ramal toca"), World.GetCall() == ETDGCallState::Ringing && World.Phone->GetState() == ETDGRoomPhoneState::Ringing && World.Reception->GetState() == ETDGRoomPhoneState::OnHook);
	TestTrue(TEXT("e quem liga ouve o tom de chamada"), World.GetTone() == ETDGNoiseKind::RingbackTone);
	TestTrue(TEXT("Os estalos de um número são um barulho só"), World.Count(ETDGNoiseKind::DialClick) == 7 && World.Noises.FilterByPredicate([&World](const FTDGNoise& Noise) { return Noise.Kind == ETDGNoiseKind::DialClick && Noise.OriginId == World.Noises.FindByPredicate([](const FTDGNoise& First) { return First.Kind == ETDGNoiseKind::DialClick; })->OriginId; }).Num() == 7);
	TestEqual(TEXT("Tocando, ainda não se ouve a sala"), World.HearAt(ETDGNoiseKind::Step, Service), 0.f);

	Payphone.Leave();
	World.Noises.Reset();
	World.Advance(5.2f);
	TestTrue(TEXT("Largar o fone não encerra a ligação, só cala o tom"), World.GetCall() == ETDGCallState::Ringing && World.Count(ETDGNoiseKind::PhoneRing) == 1 && World.GetTone() == ETDGNoiseKind::Unknown);
	TestEqual(TEXT("e ele fica pendurado"), TDGPhoneTest::SeeHandset(Payphone), FString(TEXT("HangingMesh")));
	Payphone.Interact(World.Body);
	TestTrue(TEXT("Voltar ao fone devolve o tom e o número"), World.GetTone() == ETDGNoiseKind::RingbackTone && Payphone.GetTyped() == TEXT("2131"));

	World.Noises.Reset();
	AActor* Someone = World.SendSomeoneTo(*World.Phone);
	TestTrue(TEXT("Alguém derruba o fone, e a linha abre"), World.GetCall() == ETDGCallState::Open && World.GetTone() == ETDGNoiseKind::Unknown);
	TestTrue(TEXT("Quem ligou ouve o fone cair"), World.Drop.Volume > 0.2f && World.Drop.Sum.Via == &Payphone.GetHandset());
	const float Quiet = World.HearAt(ETDGNoiseKind::EnemyStep, Service);
	TestTrue(FString::Printf(TEXT("e os passos na sala (volume %.2f)"), Quiet), Quiet > 0.1f);

	World.Sound->StartOutdoors(ETDGNoiseKind::Rain);
	TestEqual(TEXT("A chuva na rua não encobre o que sai do fone"), World.HearAt(ETDGNoiseKind::EnemyStep, Service), Quiet, 0.01f);
	Payphone.Leave();
	TestEqual(TEXT("Longe do ouvido, sim"), World.HearAt(ETDGNoiseKind::EnemyStep, Service), 0.f);
	TestTrue(TEXT("e a linha continua aberta"), World.GetCall() == ETDGCallState::Open);

	Payphone.Interact(World.Body);
	World.Dial(TEXT("2131"));
	TestTrue(TEXT("Discar de novo desliga. Com o fone de lá caído, dá ocupado"), World.GetCall() == ETDGCallState::Busy && World.GetTone() == ETDGNoiseKind::BusyTone && !World.Phone->GetHandset().GetFarEnd());
	Payphone.Leave();
	TestTrue(TEXT("Largar no ocupado põe o fone no gancho"), World.GetCall() == ETDGCallState::HungUp && Payphone.GetTyped().IsEmpty() && World.GetTone() == ETDGNoiseKind::Unknown);

	TestEqual(TEXT("e ele volta a aparecer lá"), TDGPhoneTest::SeeHandset(Payphone), FString(TEXT("HookedMesh")));

	Someone->Destroy();
	World.Phone->Interact(nullptr);
	TestTrue(TEXT("Mexer em um telefone que ninguém chamou não muda nada no orelhão"), World.GetCall() == ETDGCallState::HungUp);
	Payphone.Interact(World.Body);
	World.Dial(TEXT("2131"));
	TestTrue(TEXT("Com o fone de volta no gancho, o ramal atende outra ligação"), World.GetCall() == ETDGCallState::Ringing);
	World.Calls.Reset();
	Payphone.Press(2);
	TestTrue(TEXT("Digitar enquanto toca desiste daquela ligação"), World.GetCall() == ETDGCallState::Dialing && World.Phone->GetState() == ETDGRoomPhoneState::OnHook);
	TestTrue(TEXT("sem passar pelo ocupado"), World.Calls == TArray<ETDGCallState>({ ETDGCallState::Dialing }));
	World.Dial(TEXT("114"));
	TestTrue(TEXT("e chama o outro ramal"), World.Reception->GetState() == ETDGRoomPhoneState::Ringing && World.Phone->GetState() == ETDGRoomPhoneState::OnHook);
	World.Advance(26.f);
	TestTrue(TEXT("Se ninguém atende, a ligação cai"), World.GetCall() == ETDGCallState::Busy && World.GetTone() == ETDGNoiseKind::BusyTone);

	World.Dial(TEXT("2114"));
	World.SendSomeoneTo(*World.Reception);
	TestTrue(TEXT("Atenderam na recepção"), World.GetCall() == ETDGCallState::Open);
	World.Reception->Interact(nullptr);
	TestTrue(TEXT("Pôr aquele fone no gancho derruba a ligação"), World.GetCall() == ETDGCallState::Busy && !Payphone.GetHandset().GetFarEnd());

	World.Dial(TEXT("9999"));
	TestTrue(TEXT("Ramal que não existe dá ocupado"), World.GetCall() == ETDGCallState::Busy && World.GetTone() == ETDGNoiseKind::BusyTone);
	World.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGDialledAnswerTest, "TerraDaGaroa.Phone.DialledNumberIsAnAnswer", TDGTestFlags)

bool FTDGDialledAnswerTest::RunTest(const FString& Parameters)
{
	TDGExpectMissingInputAssets(*this);
	TDGPhoneTest::FCallBuilding World;
	AActor& Gate = *World.SpawnBlock(FVector(0, -900, 50), FVector(20));
	UTDGLockComponent& Lock = *NewObject<UTDGLockComponent>(&Gate);
	Lock.RegisterComponent();
	Lock.Setup(ETDGLockState::Blocked);
	UTDGPuzzleComponent& Puzzle = *NewObject<UTDGPuzzleComponent>(World.Payphone);
	Puzzle.RegisterComponent();
	Puzzle.Setup(TEXT("Call"), TEXT("2114"), {}, { &Gate }, nullptr);

	World.Payphone->Interact(World.Body);
	World.Dial(TEXT("2131"));
	TestTrue(TEXT("Outro número só faz a ligação dele"), World.GetCall() == ETDGCallState::Ringing && Puzzle.GetState(World.Body) == ETDGPuzzleState::InProgress && !Lock.IsFree());
	World.Dial(TEXT("2114"));
	TestTrue(TEXT("O certo resolve"), Puzzle.IsSolved() && Lock.IsFree());
	TestTrue(TEXT("e a ligação segue igual"), World.GetCall() == ETDGCallState::Ringing && World.Reception->GetState() == ETDGRoomPhoneState::Ringing);
	World.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGNoteTest, "TerraDaGaroa.Phone.NoteIsReadUpClose", TDGTestFlags)

bool FTDGNoteTest::RunTest(const FString& Parameters)
{
	FTDGTestWorld World;
	ATDGPrototypeNote* Note = World.GetTestWorld()->SpawnActor<ATDGPrototypeNote>();
	int32 Reads = 0;
	Note->OnRead.AddLambda([&Reads]() { ++Reads; });
	const FString Before = Note->GetInteractionText().ToString();
	Note->SetFocused(true);
	TestFalse(TEXT("Olhar para o bilhete não é ler"), Note->IsBeingRead());
	Note->Interact(nullptr);
	TestTrue(TEXT("Usar é ler, e o texto da tecla muda"), Note->IsBeingRead() && Reads == 1 && Note->GetInteractionText().ToString() != Before);
	Note->Interact(nullptr);
	TestFalse(TEXT("Usar de novo para de ler"), Note->IsBeingRead());
	Note->Interact(nullptr);
	Note->SetFocused(false);
	TestTrue(TEXT("Afastar-se também"), !Note->IsBeingRead() && Reads == 2);
	return true;
}

namespace TDGPhoneTest
{
	/** Ela vai até cada telefone do mapa, saindo de cada ponta do prédio, e depois segue a vida. */
	struct FAnswerScene : public FTDGCreatureScene
	{
		struct FStart
		{
			FVector2D Place;
			const TCHAR* Extension;
		};
		const TArray<FStart> Starts = {
			{ { 1450, 150 }, TEXT("2131") }, { { 1250, 800 }, TEXT("2131") }, { { 300, 150 }, TEXT("2131") }, { { 750, 850 }, TEXT("2131") },
			{ { 1450, 150 }, TEXT("2114") }, { { 750, 850 }, TEXT("2114") },
		};
		ATDGPrototypeRoomPhone* Phone = nullptr;
		int32 Turn = -1;
		float RangAt = 0.f;
		float AnsweredAt = 0.f;
		int32 Rings = 0;

		virtual void Start(FAutomationTestBase& Test) override
		{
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
				Stage.Respawn(Starts[Turn].Place, Turn + 1);
				Phone = TDGFindRoomPhone(*Stage.World, Starts[Turn].Extension);
				RangAt = Elapsed + 0.5f;
				AnsweredAt = 0.f;
				Rings = 0;
			}
		}

		virtual bool Tick(FAutomationTestBase& Test) override
		{
			const FString Where = FString::Printf(TEXT("Ramal %s, saindo de %s"), Starts[Turn].Extension, *Starts[Turn].Place.ToString());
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
	TDGPlayScene<TDGPhoneTest::FAnswerScene>(*this, TDGPhoneMapPackage);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
