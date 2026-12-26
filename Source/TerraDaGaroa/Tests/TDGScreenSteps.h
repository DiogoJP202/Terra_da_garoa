// Terra da Garoa

#pragma once

#include "Tests/TDGCreatureStage.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Character/TDGCharacter.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Framework/Application/SlateApplication.h"
#include "Inspection/TDGInspectionStage.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "Tests/TDGKeyboardPlayer.h"
#include "TextureResource.h"
#include "UI/TDGEntryWidgets.h"
#include "UI/TDGInterfaceComponent.h"
#include "UI/TDGScreen.h"
#include "UObject/UObjectIterator.h"

/**
 * Uma sequência de passos no mapa aberto, para jogar com as telas. O relógio é o do programa,
 * porque o do mundo para com uma tela aberta.
 */
struct FTDGScreenSteps : FTDGCreatureScene
{
	using FRun = TFunction<void(FAutomationTestBase&)>;

	/** Roda isto uma vez, este tempo depois do passo anterior. */
	void Then(FRun Run, float After = 0.05f)
	{
		Steps.Add({ [Run = MoveTemp(Run)](FAutomationTestBase& Test) { Run(Test); return true; }, After });
	}

	/** Roda isto a cada quadro até ser verdade. Se demorar mais que o limite, a cena para com um erro. */
	void Until(const TCHAR* What, TFunction<bool()> Condition, float Limit = 5.f)
	{
		Steps.Add({ [this, What, Condition = MoveTemp(Condition), Limit](FAutomationTestBase& Test)
		{
			if (Condition())
			{
				return true;
			}
			if (Clock - RanAt > Limit)
			{
				Test.AddError(FString::Printf(TEXT("Esperou %.0f s à toa: %s."), Limit, What));
				Steps.SetNum(Next + 1);
				return true;
			}
			return false;
		}, 0.f });
	}

	/** Esquece os passos que faltam, para a cena seguir por outro caminho. */
	void DropSteps()
	{
		Steps.SetNum(Next);
		RanAt = Clock;
	}

	/** Quem espera um mapa novo diz antes. Um que abre sem ninguém esperar é um erro. */
	void ExpectNewWorld() { ++ExpectedWorlds; }

	virtual bool ArriveInNewWorld() override
	{
		Hands = FTDGKeyboardPlayer(); // O jogador novo não sabe de nenhuma tecla apertada.
		return --ExpectedWorlds >= 0;
	}

	/** Espera o mapa que uma escolha mandou abrir. */
	void UntilNewWorld()
	{
		Until(TEXT("o mapa novo abrir"), [this]() { return ExpectedWorlds == 0; });
	}

	/** Uma tecla por vez. Uma tela nova só recebe o teclado no quadro seguinte, como para uma pessoa. */
	void Keys(std::initializer_list<FKey> List)
	{
		for (const FKey& Key : List)
		{
			Then([Key](FAutomationTestBase&) { Press(Key); });
		}
	}

	/** Segura uma tecla da tela aberta por este tempo. */
	void Hold(const FKey& Key, float Seconds)
	{
		Then([Key](FAutomationTestBase&) { FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(Key, FModifierKeysState(), 0, false, 0, 0)); });
		Then([Key](FAutomationTestBase&) { FSlateApplication::Get().ProcessKeyUpEvent(FKeyEvent(Key, FModifierKeysState(), 0, false, 0, 0)); }, Seconds);
	}

	virtual bool Tick(FAutomationTestBase& Test) override
	{
		Hands.Tick(Stage.World->GetDeltaSeconds());
		if (FApp::CanEverRender())
		{
			// Com imagem, as telas seguem o relógio da parede, e as capturas rodam mais rápido que ele.
			const double Now = FPlatformTime::Seconds();
			Clock += SeenAt > 0.0 ? FMath::Min(static_cast<float>(Now - SeenAt), 0.1f) : 0.f;
			SeenAt = Now;
		}
		else
		{
			// Sem imagem, a Unreal não desenha as telas nem avisa a elas que o tempo passou.
			const float DeltaSeconds = static_cast<float>(FApp::GetDeltaTime());
			Clock += DeltaSeconds;
			if (Interface().IsOpen())
			{
				Interface().GetScreen()->TakeWidget()->Tick(FGeometry(), FPlatformTime::Seconds(), DeltaSeconds);
			}
		}
		if (Steps.IsValidIndex(Next) && Clock - RanAt >= Steps[Next].After && Steps[Next].Run(Test))
		{
			RanAt = Clock;
			++Next;
		}
		return Next == Steps.Num();
	}

	/** Aperta e solta uma tecla na janela do jogo. Quem recebe é a tela com o foco, como em uma partida. */
	static void Press(const FKey& Key)
	{
		FSlateApplication& Slate = FSlateApplication::Get();
		const FKeyEvent Event(Key, FModifierKeysState(), 0, false, 0, 0);
		Slate.ProcessKeyDownEvent(Event);
		Slate.ProcessKeyUpEvent(Event);
	}

	/** Leva o cursor ao meio deste widget e, se pedido, clica. */
	static void Point(const UWidget& Widget, bool bClick)
	{
		FSlateApplication& Slate = FSlateApplication::Get();
		const FVector2D Place = Widget.GetCachedGeometry().GetAbsolutePositionAtCoordinates(FVector2D(0.5, 0.5));
		Slate.SetCursorPos(Place);
		Slate.ProcessMouseMoveEvent(FPointerEvent(FSlateApplication::CursorPointerIndex, Place, Place - FVector2D(4.0, 0.0), TSet<FKey>(), EKeys::Invalid, 0.f, FModifierKeysState()));
		if (bClick)
		{
			const FPointerEvent Click(FSlateApplication::CursorPointerIndex, Place, Place, TSet<FKey>{ EKeys::LeftMouseButton }, EKeys::LeftMouseButton, 0.f, FModifierKeysState());
			Slate.ProcessMouseButtonDownEvent(nullptr, Click);
			Slate.ProcessMouseButtonUpEvent(FPointerEvent(FSlateApplication::CursorPointerIndex, Place, Place, TSet<FKey>(), EKeys::LeftMouseButton, 0.f, FModifierKeysState()));
		}
	}

	/** Leva o cursor ao meio deste widget e gira a roda do mouse. Para cima é positivo. */
	static void Roll(const UWidget& Widget, float Delta)
	{
		Point(Widget, false);
		Spin(Widget, Delta);
	}

	/** Só gira a roda, com o cursor já parado em cima dele. */
	static void Spin(const UWidget& Widget, float Delta)
	{
		const FVector2D Place = Widget.GetCachedGeometry().GetAbsolutePositionAtCoordinates(FVector2D(0.5, 0.5));
		FSlateApplication::Get().ProcessMouseWheelOrGestureEvent(FPointerEvent(FSlateApplication::CursorPointerIndex, Place, Place, TSet<FKey>(), EKeys::Invalid, Delta, FModifierKeysState()), nullptr);
	}

	/** Espera o objeto escolhido aparecer na foto grande. Precisa de imagem: sem ela, o estúdio não desenha nada. */
	void UntilObjectIsSeen()
	{
		Until(TEXT("o objeto aparecer na foto do estúdio"), [this]()
		{
			const ATDGInspectionStage* Studio = Interface().GetStage();
			UTexture* Film = nullptr;
			TArray<FLinearColor> Pixels;
			return Studio && Studio->GetPicture() && Studio->GetPicture()->GetTextureParameterValue(TEXT("Picture"), Film)
				&& CastChecked<UTextureRenderTarget2D>(Film)->GameThread_GetRenderTargetResource()->ReadLinearColorPixels(Pixels)
				&& Pixels.ContainsByPredicate([](const FLinearColor& Pixel) { return Pixel.GetLuminance() > 0.05f; });
		}, 2.f);
	}

	/** Um item da tela aberta, pela classe e pela posição na lista. */
	template <typename T>
	T* FindEntry(int32 Index) const
	{
		for (TObjectIterator<T> It; It; ++It)
		{
			if (It->Index == Index && It->GetWorld() == Stage.World && It->IsVisible() && It->GetTypedOuter<UTDGScreen>() == Interface().GetScreen())
			{
				return *It;
			}
		}
		return nullptr;
	}

	ATDGCharacter& Body() const { return *Stage.Player->GetPawn<ATDGCharacter>(); }
	UTDGInterfaceComponent& Interface() const { return *Stage.Player->GetInterface(); }
	double Speed() const { return Body().GetVelocity().Size2D(); }

	template <typename T>
	T* Screen() const { return Cast<T>(Interface().GetScreen()); }

	FTDGKeyboardPlayer Hands;

private:
	struct FStep
	{
		/** Verdadeiro quando o passo terminou. */
		TFunction<bool(FAutomationTestBase&)> Run;
		float After;
	};

	TArray<FStep> Steps;
	int32 Next = 0;
	int32 ExpectedWorlds = 0;
	double SeenAt = 0.0;
	float Clock = 0.f;
	float RanAt = 0.f;
};

#endif // WITH_DEV_AUTOMATION_TESTS
