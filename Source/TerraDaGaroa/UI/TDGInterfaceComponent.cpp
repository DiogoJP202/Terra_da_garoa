// Terra da Garoa

#include "UI/TDGInterfaceComponent.h"

#include "Algo/AnyOf.h"
#include "Camera/TDGCameraDirectorComponent.h"
#include "Character/TDGCharacter.h"
#include "Components/Image.h"
#include "Documents/TDGDocumentDefinition.h"
#include "Engine/World.h"
#include "Inspection/TDGInspectionStage.h"
#include "Inspection/TDGInspectionView.h"
#include "Inspection/TDGObjectDefinition.h"
#include "Interaction/TDGInteractable.h"
#include "Interaction/TDGInteractionComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Player/TDGPlayerController.h"
#include "Sound/SoundBase.h"
#include "UI/TDGDocumentsScreen.h"
#include "UI/TDGHudWidget.h"
#include "UI/TDGInspectionScreen.h"
#include "UI/TDGInventoryScreen.h"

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
}

void UTDGInterfaceComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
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
	}
	Body = InBody;
	if (Body.IsValid())
	{
		Body->GetInteraction()->OnInteracted.AddUObject(this, &UTDGInterfaceComponent::HandleInteracted);
		Body->GetInteraction()->OnFocusChanged.AddUObject(this, &UTDGInterfaceComponent::UpdatePrompt);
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
}

void UTDGInterfaceComponent::Unblock(const UObject& Reason)
{
	Blockers.Remove(&Reason);
}

void UTDGInterfaceComponent::HandleInteracted(AActor&, const FTDGInteractionResult& Result)
{
	ShowResult(Result);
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
	if (Hud)
	{
		const ITDGInteractable* Target = Body.IsValid() && !IsOpen() ? Cast<ITDGInteractable>(Body->GetInteraction()->GetFocus()) : nullptr;
		Hud->SetPrompt(Target ? Target->GetInteractionText() : FText::GetEmpty());
	}
}

void UTDGInterfaceComponent::Play(USoundBase* Sound) const
{
	// Som de interface: não passa pelo sistema de ruídos, então a criatura não o ouve, e toca com o jogo parado.
	if (Sound)
	{
		UGameplayStatics::PlaySound2D(this, Sound);
	}
}
