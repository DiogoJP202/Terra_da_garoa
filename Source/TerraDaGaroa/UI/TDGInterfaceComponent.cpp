// Terra da Garoa

#include "UI/TDGInterfaceComponent.h"

#include "Algo/AnyOf.h"
#include "Camera/PlayerCameraManager.h"
#include "Camera/TDGCameraDirectorComponent.h"
#include "Character/TDGCharacter.h"
#include "Components/Image.h"
#include "Documents/TDGDocumentDefinition.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Environment/TDGGoal.h"
#include "Health/TDGHealthComponent.h"
#include "Inspection/TDGInspectionStage.h"
#include "Inspection/TDGInspectionView.h"
#include "Inspection/TDGObjectDefinition.h"
#include "Interaction/TDGInteractable.h"
#include "Interaction/TDGInteractionComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Persistence/TDGSaveSubsystem.h"
#include "Persistence/TDGWorldStateSubsystem.h"
#include "Player/TDGPlayerController.h"
#include "Puzzles/TDGPuzzleComponent.h"
#include "Sound/SoundBase.h"
#include "UI/TDGCodeLockScreen.h"
#include "UI/TDGDocumentsScreen.h"
#include "UI/TDGEndScreen.h"
#include "UI/TDGHudWidget.h"
#include "UI/TDGInspectionScreen.h"
#include "UI/TDGInventoryScreen.h"
#include "UI/TDGPauseScreen.h"
#include "UI/TDGStartScreen.h"

#define LOCTEXT_NAMESPACE "TDGInterface"

ATDGPlayerController& UTDGInterfaceComponent::GetPlayer() const
{
	return *CastChecked<ATDGPlayerController>(GetOwner());
}

void UTDGInterfaceComponent::BeginPlay()
{
	Super::BeginPlay();
	if (!GetPlayer().IsLocalController())
	{
		return;
	}

	// O mapa pode ter sido trocado com uma tela aberta, e a janela do jogo ainda estaria ignorando o teclado.
	GiveControlsBack();
	if (HudClass)
	{
		Hud = CreateWidget<UTDGHudWidget>(&GetPlayer(), HudClass);
		Hud->AddToViewport();
		Hud->ShowMessage(FText::GetEmpty());
	}
	UpdatePrompt();
	GetPlayer().GetCameraDirector()->OnCloseUpChanged.AddUObject(this, &UTDGInterfaceComponent::UpdatePrompt);
	GetWorld()->GetSubsystem<UTDGWorldStateSubsystem>()->OnReady.AddUObject(this, &UTDGInterfaceComponent::HandleWorldReady);
}

void UTDGInterfaceComponent::HandleWorldReady()
{
	if (TActorIterator<ATDGGoal> It(GetWorld()); It)
	{
		Goal = *It;
		Goal->OnReached.AddUObject(this, &UTDGInterfaceComponent::HandleGoalReached);
	}
	const UTDGSaveSubsystem* Saves = UTDGSaveSubsystem::Find(*GetWorld());
	if (Saves && !Saves->HasStarted() && Show(Prepare(StartClass)))
	{
		return; // O objetivo espera a escolha.
	}
	AnnounceObjective();
}

void UTDGInterfaceComponent::HandleGoalReached()
{
	UTDGEndScreen* End = Prepare(EndClass);
	if (End)
	{
		End->SetEnding(Goal->GetEnding());
	}
	bEndWaits = !Show(End);
}

FText UTDGInterfaceComponent::GetObjective() const
{
	return Goal.IsValid() && Body.IsValid() ? Goal->GetObjective(*Body) : FText::GetEmpty();
}

void UTDGInterfaceComponent::AnnounceObjective()
{
	const FText Objective = GetObjective();
	if (!Objective.EqualTo(Announced))
	{
		Announced = Objective;
		ShowMessage(Objective);
	}
}

void UTDGInterfaceComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	bEndWaits = false;
	Follow(nullptr);
	if (Screen)
	{
		Screen->RemoveFromParent();
		Screen = nullptr;
	}
	if (Hud)
	{
		Hud->RemoveFromParent();
	}
	Super::EndPlay(EndPlayReason);
}

void UTDGInterfaceComponent::Follow(ATDGCharacter* InBody)
{
	if (Body.IsValid())
	{
		Body->GetInteraction()->OnInteracted.RemoveAll(this);
		Body->GetInteraction()->OnFocusChanged.RemoveAll(this);
		Body->GetHealth()->OnIncapacitated.RemoveAll(this);
		Body->GetHealth()->OnHealthChanged.RemoveAll(this);
		Body->GetHealth()->OnConditionChanged.RemoveAll(this);
		Unblock(*Body->GetHealth());
	}
	Body = InBody;
	if (Body.IsValid())
	{
		Body->GetInteraction()->OnInteracted.AddUObject(this, &UTDGInterfaceComponent::HandleInteracted);
		Body->GetInteraction()->OnFocusChanged.AddUObject(this, &UTDGInterfaceComponent::UpdatePrompt);
		Body->GetHealth()->OnIncapacitated.AddDynamic(this, &UTDGInterfaceComponent::HandleIncapacitated);
		Body->GetHealth()->OnHealthChanged.AddDynamic(this, &UTDGInterfaceComponent::HandleHealthChanged);
		Body->GetHealth()->OnConditionChanged.AddDynamic(this, &UTDGInterfaceComponent::HandleConditionChanged);
	}
	UpdatePrompt();
}

template <typename T>
T* UTDGInterfaceComponent::Prepare(TSubclassOf<T> Class)
{
	if (!Class || IsBlocked())
	{
		return nullptr;
	}
	TObjectPtr<UTDGScreen>& Kept = Screens.FindOrAdd(Class.Get());
	if (!Kept)
	{
		Kept = CreateWidget<T>(&GetPlayer(), Class);
		Kept->SetInterface(*this);
	}
	return CastChecked<T>(Kept);
}

bool UTDGInterfaceComponent::OpenItems()
{
	return Show(Prepare(ItemsClass));
}

bool UTDGInterfaceComponent::OpenDocuments(const UTDGDocumentDefinition* Document)
{
	UTDGDocumentsScreen* Papers = Prepare(DocumentsClass);
	if (Papers)
	{
		Papers->SetNext(Document);
	}
	return Show(Papers);
}

bool UTDGInterfaceComponent::OpenInspection(const UTDGObjectDefinition& Object)
{
	UTDGInspectionScreen* Inspection = Object.Mesh && StageClass ? Prepare(InspectionClass) : nullptr;
	if (Inspection)
	{
		Inspection->SetObject(Object, Screen && Screen->IsA<UTDGInventoryScreen>());
	}
	return Show(Inspection);
}

bool UTDGInterfaceComponent::OpenCodeLock(UTDGPuzzleComponent& Puzzle)
{
	UTDGCodeLockScreen* Padlock = Prepare(CodeLockClass);
	if (Padlock)
	{
		Padlock->SetPuzzle(Puzzle);
	}
	return Show(Padlock);
}

bool UTDGInterfaceComponent::OpenPause()
{
	return Show(Prepare(PauseClass));
}

void UTDGInterfaceComponent::ShowObject(UImage& Where, const UTDGObjectDefinition& Object, const FTDGInspectionView& View)
{
	if (!StageClass)
	{
		return;
	}
	if (!Stage)
	{
		Stage = GetWorld()->SpawnActor<ATDGInspectionStage>(StageClass, ATDGInspectionStage::GetPlace(), FRotator::ZeroRotator);
	}
	if (StagedObject != &Object)
	{
		StagedObject = &Object;
		Stage->SetObject(&Object);
	}
	Stage->Shoot(View, FIntPoint(FMath::RoundToInt32(Where.GetBrush().GetImageSize().X), FMath::RoundToInt32(Where.GetBrush().GetImageSize().Y)));
	if (Where.GetBrush().GetResourceObject() != Stage->GetPicture())
	{
		Where.SetBrushResourceObject(Stage->GetPicture());
	}
}

bool UTDGInterfaceComponent::Show(UTDGScreen* NewScreen)
{
	if (!NewScreen)
	{
		return false;
	}
	const bool bWasOpen = IsOpen();
	if (bWasOpen)
	{
		Screen->RemoveFromParent();
	}
	Screen = NewScreen;
	Screen->AddToViewport(10);
	Screen->Open();
	Play(bWasOpen ? MoveSound : OpenSound);
	TakeControls();
	UpdatePrompt();
	return true;
}

void UTDGInterfaceComponent::Close()
{
	if (!IsOpen())
	{
		return;
	}
	Screen->RemoveFromParent();
	Screen = nullptr;
	if (Stage)
	{
		Stage->SetObject(nullptr); // Fora das telas, nenhuma luz nem malha fica para trás.
		StagedObject = nullptr;
	}
	Play(CloseSound);
	GiveControlsBack();
	UpdatePrompt();
	AnnounceObjective();
}

void UTDGInterfaceComponent::TakeControls()
{
	ATDGPlayerController& Player = GetPlayer();
	if (Body.IsValid())
	{
		Body->ReleaseControls();
	}
	Player.FlushPressedKeys(); // O jogo não vai ver as teclas serem soltas.
	UGameplayStatics::SetGamePaused(this, true);

	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(Screen->TakeWidget());
	Player.SetInputMode(Mode);
	Player.SetShowMouseCursor(true);
}

void UTDGInterfaceComponent::GiveControlsBack()
{
	ATDGPlayerController& Player = GetPlayer();
	Player.SetInputMode(FInputModeGameOnly());
	Player.SetShowMouseCursor(false);
	Player.FlushPressedKeys();
	UGameplayStatics::SetGamePaused(this, false);
}

bool UTDGInterfaceComponent::IsBlocked() const
{
	return GetPlayer().GetCameraDirector()->IsInCloseUp() || Algo::AnyOf(Blockers, [](const TWeakObjectPtr<const UObject>& Reason) { return Reason.IsValid(); });
}

void UTDGInterfaceComponent::Block(const UObject& Reason)
{
	Blockers.Add(&Reason);
	Close();
	UpdatePrompt();
}

void UTDGInterfaceComponent::Unblock(const UObject& Reason)
{
	Blockers.Remove(&Reason);
	UpdatePrompt();
	if (bEndWaits && !IsBlocked())
	{
		HandleGoalReached();
	}
}

void UTDGInterfaceComponent::HandleInteracted(AActor&, const FTDGInteractionResult& Result)
{
	ShowResult(Result);
	UpdatePrompt(); // O alvo é o mesmo, mas o que dá para fazer com ele pode ter mudado.
}

void UTDGInterfaceComponent::HandleIncapacitated(bool bIncapacitated)
{
	if (bIncapacitated)
	{
		Block(*Body->GetHealth());
	}
	else
	{
		Unblock(*Body->GetHealth());
	}
}

void UTDGInterfaceComponent::HandleHealthChanged(float Previous, float Now)
{
	APlayerCameraManager* Camera = GetPlayer().PlayerCameraManager;
	if (Now < Previous && Camera)
	{
		Camera->StartCameraFade(HurtColor.A, 0.f, HurtSeconds, HurtColor);
	}
}

void UTDGInterfaceComponent::HandleConditionChanged(ETDGCondition Previous, ETDGCondition Now)
{
	if (Now <= Previous)
	{
		return; // Melhorar tem a frase de quem curou.
	}
	switch (Now)
	{
	case ETDGCondition::Hurt:
		ShowMessage(LOCTEXT("NowHurt", "Você está ferido."));
		break;
	case ETDGCondition::Serious:
		ShowMessage(LOCTEXT("NowSerious", "O ferimento é grave."));
		break;
	case ETDGCondition::Critical:
		ShowMessage(LOCTEXT("NowCritical", "Você mal consegue ficar em pé."));
		break;
	default:
		if (APlayerCameraManager* Camera = GetPlayer().PlayerCameraManager)
		{
			Camera->StartCameraFade(0.f, 1.f, DeathFadeSeconds, FLinearColor::Black, true, true);
		}
		break;
	}
}

void UTDGInterfaceComponent::ShowResult(const FTDGInteractionResult& Result)
{
	ShowMessage(Result.Message);
	if (!Result.bDone && !Result.Message.IsEmpty())
	{
		PlayRefuse();
	}
	if (const UTDGDocumentDefinition* Document = Cast<UTDGDocumentDefinition>(Result.Show))
	{
		OpenDocuments(Document);
	}
	else if (const UTDGObjectDefinition* Object = Cast<UTDGObjectDefinition>(Result.Show))
	{
		OpenInspection(*Object);
	}
	else if (UTDGPuzzleComponent* Puzzle = Cast<UTDGPuzzleComponent>(Result.Show))
	{
		OpenCodeLock(*Puzzle);
	}
}

void UTDGInterfaceComponent::ShowMessage(const FText& Message)
{
	if (Hud && !Message.IsEmpty())
	{
		Hud->ShowMessage(Message);
	}
}

void UTDGInterfaceComponent::UpdatePrompt()
{
	if (!Hud)
	{
		return;
	}
	// De perto, o alvo é o que o jogador tem na mão.
	const AActor* Target = GetPlayer().GetCameraDirector()->GetCloseUp();
	if (!Target && Body.IsValid() && !IsBlocked())
	{
		Target = Body->GetInteraction()->GetFocus();
	}
	const ITDGInteractable* Usable = IsOpen() ? nullptr : Cast<ITDGInteractable>(Target);
	Hud->SetPrompt(Usable ? Usable->GetInteractionText() : FText::GetEmpty());
}

void UTDGInterfaceComponent::Play(USoundBase* Sound) const
{
	// Som de interface: não passa pelo sistema de ruídos, então a criatura não o ouve, e toca com o jogo parado.
	if (Sound)
	{
		UGameplayStatics::PlaySound2D(this, Sound);
	}
}

#undef LOCTEXT_NAMESPACE
