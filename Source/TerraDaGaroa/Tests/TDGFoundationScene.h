// Terra da Garoa

#pragma once

#include "Tests/TDGScreenSteps.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Data/TDGCatalog.h"
#include "Documents/TDGDocumentDefinition.h"
#include "Documents/TDGDocumentsComponent.h"
#include "Environment/TDGCheckpoint.h"
#include "Inventory/TDGInventoryComponent.h"
#include "Inventory/TDGItemDefinition.h"
#include "Persistence/TDGSaveFile.h"
#include "Persistence/TDGSaveSubsystem.h"

inline const TCHAR* const TDGFoundationMapPackage = TEXT("/Game/TDG/Prototypes/Foundation/L_Prototype_Foundation");

/** Passos no mapa da fundação. Começa como quem abre o jogo pela primeira vez, na tela de início. */
struct FTDGFoundationScene : FTDGScreenSteps
{
	UTDGSaveSubsystem& Saves() const { return *UTDGSaveSubsystem::Find(*Stage.World); }
	ATDGCheckpoint& Clock() const { return **TActorIterator<ATDGCheckpoint>(Stage.World); }

	/** Um ator pelo nome no mapa. Sem ele, o teste para aqui, com o nome no log. */
	template <typename T = AActor>
	T& Find(const TCHAR* Label) const
	{
		T* Found = nullptr;
		for (TActorIterator<T> It(Stage.World); It && !Found; ++It)
		{
			Found = It->GetActorNameOrLabel() == Label ? *It : nullptr;
		}
		checkf(Found, TEXT("O mapa não tem %s"), Label);
		return *Found;
	}

	/** Uma ficha pelo ID, ou o teste para aqui com o ID no log. */
	template <typename T>
	static T& Card(const TCHAR* Id)
	{
		T* Found = TDGCatalog::Find<T>(FName(Id));
		checkf(Found, TEXT("O catálogo não tem %s"), Id);
		return *Found;
	}

	/** Quantos destes o jogador leva. */
	int32 Count(const TCHAR* ItemId) const { return Body().GetInventory()->GetState().Count(Card<UTDGItemDefinition>(ItemId)); }
	int32 SlotOf(const TCHAR* ItemId) const { return Body().GetInventory()->GetState().FindFirst(Card<UTDGItemDefinition>(ItemId)); }
	bool HasPaper(const TCHAR* DocumentId) const { return Body().GetDocuments()->Has(&Card<UTDGDocumentDefinition>(DocumentId)); }

	/** As respostas da tela aberta, na ordem. */
	TArray<FString> ReadChoices() const
	{
		TArray<FString> Texts;
		while (const UTDGTextEntry* Entry = FindEntry<UTDGTextEntry>(Texts.Num()))
		{
			Texts.Add(Entry->GetText().ToString());
		}
		return Texts;
	}

	/** Põe o jogador neste ponto do chão, em cm, virado para este lado. */
	void Stand(double X, double Y, float Yaw = 0.f)
	{
		Body().SetActorLocationAndRotation(FVector(X, Y, 90.0), FRotator(0.0, Yaw, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
	}

	/** Põe o jogador diante da frente de um objeto, virado para ele. */
	void StandBefore(const AActor& Thing, double Distance = 86.0)
	{
		const FVector Front = Thing.GetActorForwardVector();
		const FVector Place = Thing.GetActorLocation() + Front * Distance;
		Stand(Place.X, Place.Y, (-Front).Rotation().Yaw);
	}

	/** Aperta e solta uma tecla do jogo, e não de uma tela. O Enhanced Input ignora as duas coisas no mesmo quadro. */
	void Tap(const FKey& Key)
	{
		Then([this, Key](FAutomationTestBase&) { Hands.HoldOnly(*Stage.Player, { Key }); });
		Then([this](FAutomationTestBase&) { Hands.HoldOnly(*Stage.Player, {}); }, 0.1f);
	}

	static FKey GetDigitKey(TCHAR Digit)
	{
		static const FKey Row[] = { EKeys::Zero, EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine };
		return Row[Digit - TEXT('0')];
	}

	/** Os algarismos de um texto, na ordem. */
	static FString FindDigits(const FText& Text)
	{
		FString Digits;
		for (const TCHAR Letter : Text.ToString())
		{
			Digits += FChar::IsDigit(Letter) ? FString::Chr(Letter) : FString();
		}
		return Digits;
	}

	/** Sai da tela de início para uma partida nova. */
	void NewGame()
	{
		Keys({ EKeys::Enter });
		Until(TEXT("a partida começar"), [this]() { return !Interface().IsOpen() && Saves().HasStarted(); });
	}
};

/** Abre o mapa da fundação sem nenhum save nem partida anterior, e roda uma cena nele. */
template <typename TScene>
void TDGPlayFoundation(FAutomationTestBase& Test)
{
	const UWorld* Previous = AutomationCommon::GetAnyGameWorld();
	if (UTDGSaveSubsystem* Saves = Previous ? UTDGSaveSubsystem::Find(*Previous) : nullptr)
	{
		TDGSaveFile::Delete(Saves->GetFileName());
		Saves->Forget();
	}
	TDGPlayScene<TScene>(Test, TDGFoundationMapPackage);
}

#endif // WITH_DEV_AUTOMATION_TESTS
