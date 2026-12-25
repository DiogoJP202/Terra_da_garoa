// Terra da Garoa

#include "Prototype/TDGPrototypeMatchHUD.h"

#include "Character/TDGCharacter.h"
#include "Enemy/TDGEnemyController.h"
#include "Enemy/TDGEnemy.h"
#include "Enemy/TDGEnemyProfile.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Interaction/TDGInteractionComponent.h"
#include "Prototype/TDGCreatureText.h"
#include "Prototype/TDGPrototypeMatch.h"
#include "Prototype/TDGPrototypeNote.h"
#include "Prototype/TDGPrototypePayphone.h"

namespace
{
	const FLinearColor White(1.f, 1.f, 1.f);
	const FLinearColor Gray(0.65f, 0.65f, 0.65f);
	const FLinearColor Yellow(1.f, 0.85f, 0.5f);
}

void ATDGPrototypeMatchHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!CurrentMatch.IsValid())
	{
		if (const TActorIterator<ATDGPrototypeMatch> It(GetWorld()); It)
		{
			CurrentMatch = *It;
		}
	}
	const ATDGPrototypeMatch* Match = CurrentMatch.Get();
	if (!Match)
	{
		return;
	}

	// Quem usa um telefone o vê de perto: ele é a câmera.
	if (const ATDGPrototypePayphone* Phone = Cast<ATDGPrototypePayphone>(GetOwningPlayerController()->GetViewTarget()))
	{
		DrawPhone(*Phone);
	}
	else
	{
		DrawPlaying(*Match);
	}
	if (Match->IsPanelOpen())
	{
		DrawPanel(*Match);
	}
}

void ATDGPrototypeMatchHUD::DrawPlaying(const ATDGPrototypeMatch& Match)
{
	// Só as teclas de quem joga. As de quem aplica o teste aparecem no painel.
	DrawTextLine(TEXT("WASD anda   Shift corre   Ctrl passo leve   E usa"), 32.f, -40.f, 0.9f, Gray);
	if (Match.GetState() != ETDGMatchState::Playing)
	{
		DrawResult(Match);
		return;
	}
	DrawTextLine(Match.GetObjective().ToString(), 32.f, -72.f, 1.1f, Yellow);

	const ATDGCharacter* Body = Cast<ATDGCharacter>(GetOwningPawn());
	DrawInteraction(Body, -122.f);
	const ATDGPrototypeNote* Note = Body ? Cast<ATDGPrototypeNote>(Body->GetInteraction()->GetFocus()) : nullptr;
	if (Note && Note->IsBeingRead())
	{
		DrawNote(*Note);
	}
}

void ATDGPrototypeMatchHUD::DrawPhone(const ATDGPrototypePayphone& Phone)
{
	FString Number = TEXT("Ramal ");
	for (int32 Index = 0; Index < ATDGPrototypePayphone::ExtensionDigits; ++Index)
	{
		Number += TEXT(" ") + (Phone.GetTyped().IsValidIndex(Index) ? Phone.GetTyped().Mid(Index, 1) : TEXT("_"));
	}
	DrawTextLine(Number, 32.f, -110.f, 2.2f, White);
	DrawTextLine(TEXT("0 a 9 discam   E larga o fone"), 32.f, -40.f, 0.9f, Gray);
}

void ATDGPrototypeMatchHUD::DrawNote(const ATDGPrototypeNote& Note)
{
	TArray<FString> Lines;
	Note.GetContents().ToString().ParseIntoArrayLines(Lines, false);

	constexpr float Left = 640.f;
	constexpr float Top = 300.f;
	constexpr float LineHeight = 58.f;
	const float ScreenScale = Canvas->SizeY / 1080.f;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.8f), (Left - 48.f) * ScreenScale, (Top - 40.f) * ScreenScale, 736.f * ScreenScale, (Lines.Num() * LineHeight + 80.f) * ScreenScale);
	for (int32 Index = 0; Index < Lines.Num(); ++Index)
	{
		DrawTextLine(Lines[Index], Left, Top + Index * LineHeight, 1.9f, White);
	}
}

void ATDGPrototypeMatchHUD::DrawResult(const ATDGPrototypeMatch& Match)
{
	const bool bWon = Match.GetState() == ETDGMatchState::Won;
	const int32 Seconds = FMath::RoundToInt32(Match.GetSeconds());
	DrawTextLine(bWon ? TEXT("Você saiu com o documento.") : TEXT("Ela pegou você."), 32.f, -170.f, 2.4f, bWon ? Yellow : FLinearColor(1.f, 0.25f, 0.2f));
	DrawTextLine(bWon ? FString::Printf(TEXT("Levou %d s."), Seconds) : FString::Printf(TEXT("Depois de %d s. Recomeçando..."), Seconds), 32.f, -100.f, 1.3f, White);
}

void ATDGPrototypeMatchHUD::DrawPanel(const ATDGPrototypeMatch& Match)
{
	using namespace TDGCreatureText;

	struct FLine
	{
		FString Text;
		FLinearColor Color;
		float Indent = 0.f;
	};
	TArray<FLine> Lines;
	Lines.Add({ TEXT("R recomeça   C clima   V visual   B corpo   M mapa   P fecha"), White });
	Lines.Add({ FString::Printf(TEXT("Semente %d   %s   partida há %d s"), Match.GetSeed(), Match.IsRaining() ? TEXT("chuva") : TEXT("seco"), FMath::RoundToInt32(Match.GetSeconds())), Gray });

	const ATDGEnemyController* Mind = Match.GetMind();
	if (const ATDGEnemy* Body = Mind ? Cast<ATDGEnemy>(Mind->GetPawn()) : nullptr)
	{
		const UTDGEnemyProfile& Profile = Body->GetProfile();
		const FTDGEnemyMemory& Memory = Mind->GetMemory();
		const double Now = GetWorld()->GetTimeSeconds();
		Lines.Add({ FString::Printf(TEXT("Ela: %s há %s s"), *Describe(Mind->GetState()).ToUpper(), *Number(Mind->GetStateSeconds())), White });
		Lines.AddDefaulted();

		const TOptional<FTDGEvidence>& Target = Mind->GetTarget();
		const FString Age = Target ? Number(static_cast<float>(Now - Target->Time)) : FString();
		if (!Target)
		{
			Lines.Add({ TEXT("Seguindo: nada"), Yellow });
		}
		else if (Target->bTouch)
		{
			Lines.Add({ FString::Printf(TEXT("Seguindo: encostou em alguém há %s s"), *Age), Yellow });
		}
		else
		{
			const bool bUsedToIt = Target->Strength < Target->Heard.Sum.GetMargin() - 0.05f;
			const TCHAR* Reaction = Target->Strength > Profile.HuntAbove ? TEXT("corre") : Target->Strength > Profile.InvestigateAbove ? TEXT("vai conferir") : TEXT("para e escuta");
			Lines.Add({ FString::Printf(TEXT("Seguindo: %s, %s, há %s s"), *Describe(Target->Heard.Kind), *DescribePlace(Target->Heard), *Age), Yellow });
			Lines.Add({ FString::Printf(TEXT("%s%s: %s"), *Describe(Target->Heard.Sum), bUsedToIt ? *FString::Printf(TEXT(", com o costume %s"), *Number(Target->Strength)) : TEXT(""), Reaction), Yellow, 24.f });
		}
		Lines.AddDefaulted();

		Lines.Add({ TEXT("Memória: força, e quanto vale ir lá"), White });
		for (const FTDGEvidence& Evidence : Memory.GetAll())
		{
			const float Strength = Memory.GetStrength(Evidence, Now);
			if (Strength >= Profile.ForgetBelow)
			{
				Lines.Add({ FString::Printf(TEXT("%s, %s: %s, %d%%"), *Describe(Evidence.Heard.Kind), *DescribePlace(Evidence.Heard), *Number(Strength),
					FMath::RoundToInt32(100.f * Memory.GetNote(Evidence, Body->GetActorLocation(), Now))), Gray, 24.f });
			}
		}
		Lines.AddDefaulted();

		Lines.Add({ TEXT("Não chegou até ela"), White });
		Lines.Add({ TEXT("alcance x audição - caminho - portas - barulho de fundo"), Gray, 24.f });
		for (const FTDGJudgedNoise& Judged : Match.GetRecentNoises())
		{
			if (Judged.Sum.GetMargin() <= 0.f)
			{
				Lines.Add({ FString::Printf(TEXT("%s: %s"), *Describe(Judged.Noise.Kind), *Describe(Judged.Sum)), Gray, 24.f });
			}
		}
	}

	constexpr float Left = 1340.f;
	constexpr float Top = 24.f;
	constexpr float LineHeight = 25.f;
	const float ScreenScale = Canvas->SizeY / 1080.f;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.72f), (Left - 16.f) * ScreenScale, Top * ScreenScale, 572.f * ScreenScale, (Lines.Num() * LineHeight + 24.f) * ScreenScale);
	for (int32 Index = 0; Index < Lines.Num(); ++Index)
	{
		DrawTextLine(Lines[Index].Text, Left + Lines[Index].Indent, Top + 12.f + Index * LineHeight, 0.85f, Lines[Index].Color);
	}
}
