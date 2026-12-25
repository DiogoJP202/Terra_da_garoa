// Terra da Garoa

#pragma once

#include "Tests/TDGCreatureStage.h"
#include "Tests/TDGKeyboardPlayer.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Prototype/TDGPhoneCallComponent.h"
#include "Prototype/TDGPrototypeDocument.h"
#include "Prototype/TDGPrototypeNote.h"
#include "Prototype/TDGPrototypePayphone.h"
#include "Prototype/TDGPrototypeRoomPhone.h"

/** Uma parada no caminho do robô, com o que ele faz nela. */
struct FTDGVisitorStop
{
	FVector2D Location;

	/** Porta a abrir daqui, se estiver fechada. */
	const TCHAR* Door = nullptr;

	bool bDocument = false;
	bool bNote = false;

	/** Ramal do telefone a pôr de volta no gancho, se estiver fora dele. */
	const TCHAR* HangUp = nullptr;

	/** Ramal a discar no orelhão. */
	const TCHAR* Call = nullptr;

	/** Ficar no fone até alguém atender ou a ligação cair. */
	bool bWaits = false;
};

/** O caminho mais curto da rua ao documento, e de volta. */
inline const TArray<FTDGVisitorStop> TDGShortestWay = {
	{ FVector2D(300, -90), TEXT("Porta_Rua") },
	{ FVector2D(300, 100) },
	{ FVector2D(330, 250) },
	{ FVector2D(500, 200) },
	{ FVector2D(760, 180) },
	{ FVector2D(1100, 170), TEXT("Porta_Escritorio") },
	{ FVector2D(1100, 400) },
	{ FVector2D(1340, 400) },
	{ FVector2D(1400, 660), nullptr, true },
	{ FVector2D(1340, 400) },
	{ FVector2D(1100, 400), TEXT("Porta_Escritorio") },
	{ FVector2D(1100, 170) },
	{ FVector2D(760, 180) },
	{ FVector2D(500, 200) },
	{ FVector2D(330, 250) },
	{ FVector2D(300, 100), TEXT("Porta_Rua") },
	{ FVector2D(300, -200) },
};

/** Da rua ao bilhete, no balcão da recepção, e de volta. */
inline const TArray<FTDGVisitorStop> TDGNoteTrip = {
	{ FVector2D(300, -90), TEXT("Porta_Rua") },
	{ FVector2D(300, 100) },
	{ FVector2D(330, 250) },
	{ .Location = FVector2D(430, 320), .bNote = true },
	{ FVector2D(330, 250) },
	{ FVector2D(300, 100), TEXT("Porta_Rua") },
	{ FVector2D(300, -200) },
};

/** Da rua ao telefone do serviço, para pôr o fone no gancho, e de volta. */
inline const TArray<FTDGVisitorStop> TDGServiceTrip = {
	{ FVector2D(300, -90), TEXT("Porta_Rua") },
	{ FVector2D(300, 100) },
	{ FVector2D(330, 250) },
	{ FVector2D(300, 500), TEXT("Porta_Servico_Recepcao") },
	{ FVector2D(300, 700) },
	{ .Location = FVector2D(120, 720), .HangUp = TEXT("2131") },
	{ FVector2D(300, 700), TEXT("Porta_Servico_Recepcao") },
	{ FVector2D(300, 500) },
	{ FVector2D(330, 250) },
	{ FVector2D(300, 100), TEXT("Porta_Rua") },
	{ FVector2D(300, -200) },
};

/** Da porta da rua ao orelhão, por fora da lixeira, e de volta. */
inline TArray<FTDGVisitorStop> TDGCallTrip(const TCHAR* Extension, bool bWaits)
{
	return {
		{ FVector2D(500, -200) },
		{ .Location = FVector2D(720, -160), .Call = Extension, .bWaits = bWaits },
		{ FVector2D(500, -200) },
	};
}

inline ATDGPrototypeRoomPhone* TDGFindRoomPhone(const UWorld& World, const FString& Extension)
{
	for (TActorIterator<ATDGPrototypeRoomPhone> It(&World); It; ++It)
	{
		if (It->GetExtension() == Extension)
		{
			return *It;
		}
	}
	return nullptr;
}

/**
 * Decide como andar só pelo que se ouve dela, como na brincadeira de estátua: para quando ela
 * para, pisa leve quando ela está perto e corre quando ela grita. Não olha onde ela está.
 */
struct FTDGCarefulEar
{
	struct FHeard
	{
		float Margin = 0.f;
		double Time = -100.0;
	};
	TSharedRef<FHeard> Step = MakeShared<FHeard>();
	TSharedRef<FHeard> Alert = MakeShared<FHeard>();
	TWeakObjectPtr<UTDGSoundSubsystem> Sound;

	void ListenTo(UWorld& World, const APawn& Body)
	{
		UTDGSoundSubsystem* Now = World.GetSubsystem<UTDGSoundSubsystem>();
		if (Sound == Now)
		{
			return;
		}
		Sound = Now;
		*Step = FHeard();
		*Alert = FHeard();
		Now->OnNoise.AddWeakLambda(&Body, [Now, &Body, Step = Step, Alert = Alert](const FTDGNoise& Noise)
		{
			const float Margin = Now->Measure(Noise, Body.GetActorLocation(), 1.f).GetMargin();
			if (Margin > 0.f && Noise.Kind == ETDGNoiseKind::EnemyStep)
			{
				*Step = { Margin, Now->GetWorld()->GetTimeSeconds() };
			}
			else if (Margin > 0.f && (Noise.Kind == ETDGNoiseKind::EnemyAlert || Noise.Kind == ETDGNoiseKind::EnemyWarning))
			{
				*Alert = { Margin, Now->GetWorld()->GetTimeSeconds() };
			}
		});
	}

	/** Vazio é ficar parado. */
	TOptional<ETDGGait> ChooseGait() const
	{
		const double Now = Sound->GetWorld()->GetTimeSeconds();
		if (Now - Alert->Time < 1.5)
		{
			return ETDGGait::Run;
		}
		const double Silence = Now - Step->Time;
		if (Silence > 4.0)
		{
			return ETDGGait::Walk; // Não se ouve um passo dela há tempo: está longe.
		}
		if (Silence > 0.8 && Step->Margin > 1.f)
		{
			return {}; // Os passos pararam. Ela está escutando.
		}
		return Step->Margin > 3.f ? ETDGGait::Soft : ETDGGait::Walk;
	}
};

/** Joga pelo teclado, parada por parada, sem se esconder. Sempre no mesmo passo, ou escolhendo o passo pelo que ouve. */
struct FTDGVisitor
{
	TArray<FTDGVisitorStop> Way = TDGShortestWay;
	FTDGKeyboardPlayer Hands;
	ETDGGait Gait = ETDGGait::Walk;
	bool bCareful = false;
	FTDGCarefulEar Ear;
	int32 Stop = 0;
	bool bAtStop = false;

	void Play(UWorld& World, ATDGPlayerController& Player)
	{
		Hands.Tick(World.GetDeltaSeconds());
		if (!Way.IsValidIndex(Stop))
		{
			Hands.HoldOnly(Player, {});
			return;
		}
		if (bCareful && PhoneStep == EPhoneStep::PickUp)
		{
			Ear.ListenTo(World, *Player.GetPawn());
			const TOptional<ETDGGait> Chosen = Ear.ChooseGait();
			if (!Chosen)
			{
				Hands.HoldOnly(Player, {});
				return;
			}
			Gait = *Chosen;
		}
		if (!bAtStop && IsShutOut(World, *Player.GetPawn()))
		{
			--Stop;
		}
		if (!bAtStop && !Hands.WalkTo(Player, Way[Stop].Location, Gait))
		{
			return;
		}
		bAtStop = true;
		if (Act(World, Player, Way[Stop]))
		{
			++Stop;
			bAtStop = false;
		}
	}

private:
	enum class EPhoneStep : uint8
	{
		PickUp,
		Dial,
		Listen,
		HangUp
	};

	/** Faz o que há para fazer nesta parada. Verdadeiro quando não falta nada. */
	bool Act(UWorld& World, ATDGPlayerController& Player, const FTDGVisitorStop& Point)
	{
		if (Point.Call)
		{
			return Call(World, Player, Point);
		}
		if (Point.bNote)
		{
			return Read(World, Player);
		}

		AActor* Target = nullptr;
		if (ATDGPrototypeOpening* Door = Point.Door ? TDGFindOpening(World, Point.Door) : nullptr)
		{
			if (Door->IsActorTickEnabled())
			{
				Hands.HoldOnly(Player, {});
				return false; // Espera a folha parar.
			}
			Target = Door->GetPortal()->IsOpen() ? nullptr : Door;
		}
		else if (Point.bDocument && !TActorIterator<ATDGPrototypeDocument>(&World)->IsTaken())
		{
			Target = *TActorIterator<ATDGPrototypeDocument>(&World);
		}
		else if (ATDGPrototypeRoomPhone* Phone = Point.HangUp ? TDGFindRoomPhone(World, Point.HangUp) : nullptr)
		{
			Target = Phone->CanInteract() ? Phone : nullptr;
		}
		if (Target)
		{
			Hands.Use(Player, *Target, Gait);
			return false;
		}
		return true;
	}

	/** Abre o bilhete e fica nele o tempo de ler. Quem se afasta para de ler. */
	bool Read(UWorld& World, ATDGPlayerController& Player)
	{
		const double Now = World.GetTimeSeconds();
		if (NextAt == 0.0)
		{
			const ATDGPrototypeNote& Note = **TActorIterator<ATDGPrototypeNote>(&World);
			if (Hands.Use(Player, Note, Gait) && Note.IsBeingRead()) // Sozinho, Use só diz que a tecla foi solta.
			{
				NextAt = Now + 2.5;
			}
			return false;
		}
		const bool bRead = Now >= NextAt;
		NextAt = bRead ? 0.0 : NextAt;
		return bRead;
	}

	/** Pega o fone, digita, espera o que for preciso e larga. */
	bool Call(UWorld& World, ATDGPlayerController& Player, const FTDGVisitorStop& Point)
	{
		const FKey Digits[] = { EKeys::Zero, EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine };
		const ATDGPrototypePayphone& Payphone = **TActorIterator<ATDGPrototypePayphone>(&World);
		const double Now = World.GetTimeSeconds();
		if (PhoneStep == EPhoneStep::PickUp)
		{
			if (Hands.Use(Player, Payphone, ETDGGait::Walk) && Payphone.IsInUse())
			{
				PhoneStep = EPhoneStep::Dial;
				NextAt = Now + 0.4;
			}
			return false;
		}
		if (Now < NextAt)
		{
			return false;
		}
		NextAt = Now + 0.12;
		if (PhoneStep == EPhoneStep::Dial)
		{
			TDGSendKey(Player, Digits[Point.Call[KeysSent / 2] - TEXT('0')], KeysSent % 2 == 0 ? IE_Pressed : IE_Released);
			if (++KeysSent == 2 * ATDGPrototypePayphone::ExtensionDigits)
			{
				KeysSent = 0;
				PhoneStep = EPhoneStep::Listen;
			}
			return false;
		}
		if (PhoneStep == EPhoneStep::Listen)
		{
			const ETDGCallState State = Payphone.GetCall().GetState();
			if (State == ETDGCallState::Open || State == ETDGCallState::Busy || (State == ETDGCallState::Ringing && !Point.bWaits))
			{
				TDGSendKey(Player, EKeys::E, IE_Pressed);
				PhoneStep = EPhoneStep::HangUp;
			}
			return false;
		}
		TDGSendKey(Player, EKeys::E, IE_Released);
		PhoneStep = EPhoneStep::PickUp;
		NextAt = 0.0;
		return true;
	}

	/** Ele abriu uma porta com mola e demorou: ela se fechou, e ele ainda está do mesmo lado. */
	bool IsShutOut(const UWorld& World, const APawn& Body) const
	{
		const TCHAR* Door = Stop > 0 ? Way[Stop - 1].Door : nullptr;
		const UTDGPortalComponent* Portal = Door ? TDGFindOpening(World, Door)->GetPortal() : nullptr;
		if (!Portal || Portal->IsOpen())
		{
			return false;
		}
		const FVector2D Doorway(Portal->GetComponentLocation());
		return ((FVector2D(Body.GetActorLocation()) - Doorway) | (Way[Stop - 1].Location - Doorway)) > 0.0;
	}

	EPhoneStep PhoneStep = EPhoneStep::PickUp;
	int32 KeysSent = 0;

	/** Quando agir de novo, no bilhete e no telefone. */
	double NextAt = 0.0;
};

#endif // WITH_DEV_AUTOMATION_TESTS
