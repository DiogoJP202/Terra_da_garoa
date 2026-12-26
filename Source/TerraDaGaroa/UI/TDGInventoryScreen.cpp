// Terra da Garoa

#include "UI/TDGInventoryScreen.h"

#include "Character/TDGCharacter.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Health/TDGHealthComponent.h"
#include "Inspection/TDGInspectionView.h"
#include "Interaction/TDGInteractable.h"
#include "Inventory/TDGInventoryComponent.h"
#include "Inventory/TDGItemDefinition.h"
#include "Inventory/TDGItemRecipe.h"
#include "Inventory/TDGItemUse.h"
#include "UI/TDGConditionWidget.h"
#include "UI/TDGEntryWidgets.h"
#include "UI/TDGInterfaceComponent.h"

#define LOCTEXT_NAMESPACE "TDGInterface"

namespace
{
	FText DescribeCategory(ETDGItemCategory Category)
	{
		// Os nomes escritos no enum só existem no editor.
		switch (Category)
		{
		case ETDGItemCategory::Weapon:
			return LOCTEXT("Weapon", "arma");
		case ETDGItemCategory::Ammunition:
			return LOCTEXT("Ammunition", "munição");
		case ETDGItemCategory::Tool:
			return LOCTEXT("Tool", "ferramenta");
		case ETDGItemCategory::Consumable:
			return LOCTEXT("Consumable", "consumível");
		case ETDGItemCategory::Key:
			return LOCTEXT("Key", "chave");
		case ETDGItemCategory::Evidence:
			return LOCTEXT("Evidence", "evidência");
		default:
			return LOCTEXT("Component", "componente");
		}
	}

	FText DescribeCommand(ETDGItemCommand Command)
	{
		switch (Command)
		{
		case ETDGItemCommand::Use:
			return LOCTEXT("Use", "Usar");
		case ETDGItemCommand::Equip:
			return LOCTEXT("Equip", "Equipar");
		case ETDGItemCommand::PutAway:
			return LOCTEXT("PutAway", "Guardar");
		case ETDGItemCommand::Examine:
			return LOCTEXT("ExamineItem", "Examinar");
		case ETDGItemCommand::Combine:
			return LOCTEXT("Combine", "Combinar");
		case ETDGItemCommand::Move:
			return LOCTEXT("Move", "Mover");
		case ETDGItemCommand::Discard:
			return LOCTEXT("Discard", "Descartar");
		case ETDGItemCommand::Sort:
			return LOCTEXT("Sort", "Organizar");
		case ETDGItemCommand::KeepIt:
			return LOCTEXT("KeepIt", "Não");
		default:
			return LOCTEXT("ReallyDiscard", "Sim, descartar");
		}
	}
}

void UTDGInventoryScreen::Open()
{
	Super::Open();
	Shown = nullptr; // O estúdio pode ter servido a outra tela.
	Say(FText::GetEmpty());
	SetMode(ETDGInventoryMode::Slots);
}

const UTDGItemDefinition* UTDGInventoryScreen::GetSelectedItem() const
{
	const ATDGCharacter* Body = GetBody();
	return Body ? Body->GetInventory()->GetItem(SelectedSlot) : nullptr;
}

FText UTDGInventoryScreen::GetFeedback() const
{
	return Feedback->GetText();
}

void UTDGInventoryScreen::Say(const FText& Text)
{
	Feedback->SetText(Text);
}

void UTDGInventoryScreen::SetMode(ETDGInventoryMode NewMode)
{
	const bool bPicking = NewMode == ETDGInventoryMode::Combining || NewMode == ETDGInventoryMode::Moving;
	HeldSlot = bPicking ? SelectedSlot : INDEX_NONE;
	Mode = NewMode;
	SelectedCommand = 0;
	Refresh();
}

TArray<ETDGItemCommand> UTDGInventoryScreen::FindCommands() const
{
	const UTDGItemDefinition* Item = GetSelectedItem();
	if (Mode == ETDGInventoryMode::Discarding)
	{
		return { ETDGItemCommand::KeepIt, ETDGItemCommand::ReallyDiscard };
	}
	if (!Item || Mode == ETDGInventoryMode::Combining || Mode == ETDGInventoryMode::Moving)
	{
		return {};
	}

	const UTDGInventoryComponent& Inventory = *GetBody()->GetInventory();
	TArray<ETDGItemCommand> Found;
	if (Item->bUsable)
	{
		Found.Add(ETDGItemCommand::Use);
	}
	if (Item->bEquippable)
	{
		Found.Add(Inventory.GetSlots()[SelectedSlot].bEquipped ? ETDGItemCommand::PutAway : ETDGItemCommand::Equip);
	}
	if (Item->Mesh)
	{
		Found.Add(ETDGItemCommand::Examine);
	}
	if (Inventory.CanCombine(*Item))
	{
		Found.Add(ETDGItemCommand::Combine);
	}
	Found.Add(ETDGItemCommand::Move);
	Found.Add(ETDGItemCommand::Sort);
	if (!Item->bEssential)
	{
		Found.Add(ETDGItemCommand::Discard);
	}
	return Found;
}

void UTDGInventoryScreen::Refresh()
{
	const ATDGCharacter* Body = GetBody();
	if (!Body)
	{
		return;
	}
	const UTDGInventoryComponent& Inventory = *Body->GetInventory();
	const TArray<FTDGItemStack>& Stacks = Inventory.GetSlots();
	Fill<UTDGSlotEntry>(*SlotPanel, SlotClass, SlotEntries, Stacks.Num(), [this](UTDGSlotEntry& Entry) { Entry.OnClicked.BindUObject(this, &UTDGInventoryScreen::ClickSlot); });
	for (int32 Index = 0; Index < Stacks.Num(); ++Index)
	{
		SlotEntries[Index]->Show(Stacks[Index]);
		SlotEntries[Index]->SetSelected(Index == SelectedSlot);
		SlotEntries[Index]->SetHeld(Index == HeldSlot);
	}

	Condition->Show(Body->GetHealth()->GetCondition());

	const UTDGItemDefinition* Item = GetSelectedItem();
	ItemName->SetText(Item ? Item->DisplayName : FText::GetEmpty());
	ItemCategory->SetText(Item ? DescribeCategory(Item->Category) : FText::GetEmpty());
	ItemDescription->SetText(Item ? Item->Description : FText::GetEmpty());
	ShowItem(Item);

	const UTDGItemDefinition* InHand = Inventory.GetEquipped();
	EquippedName->SetText(InHand ? InHand->DisplayName : LOCTEXT("NothingInHand", "nada"));
	if (InHand && InHand->Icon)
	{
		EquippedIcon->SetBrushResourceObject(InHand->Icon);
	}
	EquippedIcon->SetVisibility(InHand && InHand->Icon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);

	const bool bChoosingCommand = Mode == ETDGInventoryMode::Commands || Mode == ETDGInventoryMode::Discarding;
	Commands = FindCommands();
	SelectedCommand = FMath::Clamp(SelectedCommand, 0, FMath::Max(0, Commands.Num() - 1));
	Fill<UTDGTextEntry>(*CommandPanel, CommandClass, CommandEntries, Commands.Num(), [this](UTDGTextEntry& Entry)
	{
		Entry.OnPointed.BindUObject(this, &UTDGInventoryScreen::SelectCommand);
		Entry.OnClicked.BindUObject(this, &UTDGInventoryScreen::ClickCommand);
	});
	for (int32 Index = 0; Index < Commands.Num(); ++Index)
	{
		CommandEntries[Index]->SetText(DescribeCommand(Commands[Index]));
		CommandEntries[Index]->SetSelected(bChoosingCommand && Index == SelectedCommand);
	}

	switch (Mode)
	{
	case ETDGInventoryMode::Slots:
		Hint->SetText(LOCTEXT("HintSlots", "Setas ou WASD: escolher   Enter: opções   Q: documentos   Esc: voltar"));
		break;
	case ETDGInventoryMode::Combining:
		Hint->SetText(LOCTEXT("HintCombining", "Combinar com qual?   Enter: este   Esc: desistir"));
		break;
	case ETDGInventoryMode::Moving:
		Hint->SetText(LOCTEXT("HintMoving", "Levar para onde?   Enter: aqui   Esc: desistir"));
		break;
	default:
		Hint->SetText(LOCTEXT("HintCommands", "Setas ou A e D: escolher   Enter: confirmar   Esc: voltar"));
		break;
	}
	RefreshTabs();
}

void UTDGInventoryScreen::ShowItem(const UTDGItemDefinition* Item)
{
	ItemView->SetVisibility(Item && (Item->Mesh || Item->Icon) ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	if (!Item || Shown == Item)
	{
		return;
	}
	Shown = Item;
	if (Item->Mesh)
	{
		FTDGInspectionView View;
		View.Reset(Item->StartRotation);
		GetInterface().ShowObject(*ItemView, *Item, View);
	}
	else
	{
		ItemView->SetBrushResourceObject(Item->Icon);
	}
}

bool UTDGInventoryScreen::HandleCommand(ETDGMenuCommand Command)
{
	if (Super::HandleCommand(Command))
	{
		return true;
	}
	if (Mode == ETDGInventoryMode::Commands || Mode == ETDGInventoryMode::Discarding)
	{
		switch (Command)
		{
		case ETDGMenuCommand::Left:
			SelectCommand(TDGMenuRules::Cycle(SelectedCommand, Commands.Num(), -1));
			return true;
		case ETDGMenuCommand::Right:
			SelectCommand(TDGMenuRules::Cycle(SelectedCommand, Commands.Num(), 1));
			return true;
		case ETDGMenuCommand::Confirm:
			ClickCommand(SelectedCommand);
			return true;
		case ETDGMenuCommand::Up:
		case ETDGMenuCommand::Back:
			GetInterface().PlayMove();
			SetMode(ETDGInventoryMode::Slots);
			return true;
		default:
			return false;
		}
	}
	if (TDGMenuRules::IsDirection(Command))
	{
		SelectSlot(TDGMenuRules::MoveInGrid(SelectedSlot, SlotEntries.Num(), Columns, Command));
		return true;
	}
	if (Command == ETDGMenuCommand::Confirm)
	{
		ConfirmSlot();
		return true;
	}
	if (Command == ETDGMenuCommand::Back && Mode != ETDGInventoryMode::Slots)
	{
		GetInterface().PlayMove();
		SetMode(ETDGInventoryMode::Slots);
		return true;
	}
	return false;
}

void UTDGInventoryScreen::SelectSlot(int32 Index)
{
	if (Index != SelectedSlot)
	{
		SelectedSlot = Index;
		Say(FText::GetEmpty());
		GetInterface().PlayMove();
		Refresh();
	}
}

void UTDGInventoryScreen::ClickSlot(int32 Index)
{
	const bool bPicking = Mode == ETDGInventoryMode::Combining || Mode == ETDGInventoryMode::Moving;
	if (!bPicking && Mode != ETDGInventoryMode::Slots)
	{
		SetMode(ETDGInventoryMode::Slots);
	}
	const bool bAgain = Index == SelectedSlot;
	SelectSlot(Index);
	if (bPicking || bAgain)
	{
		ConfirmSlot();
	}
}

void UTDGInventoryScreen::ConfirmSlot()
{
	if (Mode == ETDGInventoryMode::Combining)
	{
		CombineWith(SelectedSlot);
	}
	else if (Mode == ETDGInventoryMode::Moving)
	{
		GetBody()->GetInventory()->Move(HeldSlot, SelectedSlot);
		GetInterface().PlayConfirm();
		SetMode(ETDGInventoryMode::Slots);
	}
	else if (GetSelectedItem())
	{
		GetInterface().PlayMove();
		SetMode(ETDGInventoryMode::Commands);
	}
}

void UTDGInventoryScreen::SelectCommand(int32 Index)
{
	if (Mode == ETDGInventoryMode::Slots)
	{
		Mode = ETDGInventoryMode::Commands; // O mouse foi direto ao comando.
	}
	else if (Index == SelectedCommand)
	{
		return;
	}
	SelectedCommand = Index;
	GetInterface().PlayMove();
	Refresh();
}

void UTDGInventoryScreen::ClickCommand(int32 Index)
{
	if (Commands.IsValidIndex(Index))
	{
		Run(Commands[Index]);
	}
}

void UTDGInventoryScreen::Run(ETDGItemCommand Command)
{
	UTDGInventoryComponent& Inventory = *GetBody()->GetInventory();
	Say(FText::GetEmpty());
	switch (Command)
	{
	case ETDGItemCommand::Use:
		UseItem();
		return;
	case ETDGItemCommand::Equip:
	case ETDGItemCommand::PutAway:
		Inventory.SetEquipped(SelectedSlot, Command == ETDGItemCommand::Equip);
		break;
	case ETDGItemCommand::Examine:
		GetInterface().OpenInspection(*GetSelectedItem());
		return;
	case ETDGItemCommand::Combine:
		GetInterface().PlayMove();
		SetMode(ETDGInventoryMode::Combining);
		return;
	case ETDGItemCommand::Move:
		GetInterface().PlayMove();
		SetMode(ETDGInventoryMode::Moving);
		return;
	case ETDGItemCommand::Sort:
	{
		// O item escolhido pode mudar de lugar. A seleção vai com ele.
		const FGuid Chosen = Inventory.GetSlots()[SelectedSlot].InstanceId;
		Inventory.Sort();
		const int32 Where = Inventory.GetSlots().IndexOfByPredicate([&Chosen](const FTDGItemStack& Stack) { return Stack.InstanceId == Chosen; });
		SelectedSlot = Where == INDEX_NONE ? 0 : Where;
		break;
	}
	case ETDGItemCommand::Discard:
		SetMode(ETDGInventoryMode::Discarding);
		Say(FText::Format(LOCTEXT("ReallyDiscardItem", "Descartar {0}? Não dá para recuperar depois."), GetSelectedItem()->DisplayName));
		GetInterface().PlayMove();
		return;
	case ETDGItemCommand::ReallyDiscard:
		Inventory.Discard(SelectedSlot);
		break;
	case ETDGItemCommand::KeepIt:
		break;
	}
	GetInterface().PlayConfirm();
	SetMode(ETDGInventoryMode::Slots);
}

void UTDGInventoryScreen::UseItem()
{
	const bool bHeals = GetSelectedItem()->Healing > 0.f;
	const FTDGInteractionResult Result = TDGItemUse::Use(*GetBody(), SelectedSlot);
	if (Result.bDone && !bHeals)
	{
		// Volta ao jogo, para o jogador ver o que aconteceu.
		GetInterface().Close();
		GetInterface().ShowResult(Result);
		return;
	}
	if (Result.bDone)
	{
		GetInterface().PlayConfirm(); // O efeito de um curativo se vê aqui mesmo, no monitor.
	}
	else
	{
		GetInterface().PlayRefuse();
	}
	SetMode(ETDGInventoryMode::Slots);
	Say(Result.Message);
}

void UTDGInventoryScreen::CombineWith(int32 Index)
{
	const UTDGItemRecipe* Recipe = nullptr;
	const ETDGCombineResult Result = GetBody()->GetInventory()->Combine(HeldSlot, Index, &Recipe);
	if (Result == ETDGCombineResult::Done)
	{
		SelectedSlot = GetBody()->GetInventory()->GetState().FindFirst(*Recipe->Result);
		GetInterface().PlayConfirm();
		SetMode(ETDGInventoryMode::Slots);
		Say(Recipe->Message);
		return;
	}
	GetInterface().PlayRefuse();
	SetMode(ETDGInventoryMode::Slots);
	Say(Result == ETDGCombineResult::NotEnough ? LOCTEXT("NotEnough", "Falta alguma coisa para isso.")
		: Result == ETDGCombineResult::NoRoom ? LOCTEXT("NoRoomToCombine", "Não há espaço para o resultado.")
		: LOCTEXT("NoRecipe", "Essas duas coisas não combinam."));
}

#undef LOCTEXT_NAMESPACE
