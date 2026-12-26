// Terra da Garoa

#include "Character/TDGCharacter.h"
#include "Documents/TDGDocumentDefinition.h"
#include "Documents/TDGDocumentsComponent.h"
#include "Environment/TDGWorldDocument.h"
#include "Environment/TDGWorldItem.h"
#include "Interaction/TDGInteractionComponent.h"
#include "Inventory/TDGInventoryComponent.h"
#include "Inventory/TDGItemDefinition.h"
#include "Inventory/TDGItemRecipe.h"
#include "Inventory/TDGItemUse.h"
#include "Misc/AutomationTest.h"
#include "Player/TDGPlayerController.h"
#include "Tests/TDGTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TDGInventoryTest
{
	UTDGItemDefinition* MakeItem(const TCHAR* Id, int32 MaxStack = 1, ETDGItemCategory Category = ETDGItemCategory::Tool)
	{
		UTDGItemDefinition* Item = NewObject<UTDGItemDefinition>();
		Item->Id = Id;
		Item->DisplayName = FText::AsCultureInvariant(Id);
		Item->MaxStack = MaxStack;
		Item->Category = Category;
		return Item;
	}

	UTDGItemRecipe* MakeRecipe(UTDGItemDefinition* First, UTDGItemDefinition* Second, UTDGItemDefinition* Result)
	{
		UTDGItemRecipe* Recipe = NewObject<UTDGItemRecipe>();
		Recipe->First = First;
		Recipe->Second = Second;
		Recipe->Result = Result;
		return Recipe;
	}

	/** Os itens e as quantidades, na ordem dos espaços: "Bandage 3, -, Key 1". */
	FString Describe(const FTDGInventoryState& State)
	{
		return FString::JoinBy(State.Slots, TEXT(", "), [](const FTDGItemStack& Stack)
		{
			return Stack.IsEmpty() ? FString(TEXT("-")) : FString::Printf(TEXT("%s %d%s"), *Stack.Item->Id.ToString(), Stack.Quantity, Stack.bEquipped ? TEXT("*") : TEXT(""));
		});
	}
}

using namespace TDGInventoryTest;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGInventoryStackTest, "TerraDaGaroa.Inventory.Stacks", TDGTestFlags)

bool FTDGInventoryStackTest::RunTest(const FString& Parameters)
{
	const UTDGItemDefinition& Bandage = *MakeItem(TEXT("Bandage"), 3);
	const UTDGItemDefinition& Key = *MakeItem(TEXT("Key"));

	FTDGInventoryState State(3);
	TestTrue(TEXT("Cabe"), State.Add(Bandage, 2));
	TestTrue(TEXT("Completa a pilha antes de abrir outra"), State.Add(Bandage, 2));
	TestEqual(TEXT("Pilha no limite, resto na seguinte"), Describe(State), FString(TEXT("Bandage 3, Bandage 1, -")));
	TestTrue(TEXT("A chave ocupa o último espaço"), State.Add(Key, 1));

	TestFalse(TEXT("O que não cabe inteiro não entra pela metade"), State.Add(Bandage, 3));
	TestFalse(TEXT("Não há espaço para outra chave"), State.Add(Key, 1));
	TestEqual(TEXT("Nada mudou"), Describe(State), FString(TEXT("Bandage 3, Bandage 1, Key 1")));
	TestTrue(TEXT("Mas o que cabe na pilha aberta entra"), State.Add(Bandage, 2));

	TestFalse(TEXT("Não se tira mais do que há"), State.Remove(Bandage, 7));
	TestEqual(TEXT("E nada foi gasto"), State.Count(Bandage), 6);
	TestTrue(TEXT("Tira de duas pilhas"), State.Remove(Bandage, 4));
	TestEqual(TEXT("Dos últimos para os primeiros"), Describe(State), FString(TEXT("Bandage 2, -, Key 1")));

	TestFalse(TEXT("Quantidade zero não é uma operação"), State.Add(Key, 0));
	TestFalse(TEXT("Nem negativa"), State.Remove(Bandage, -1));
	TestFalse(TEXT("Nem de um espaço que não existe"), State.RemoveAt(9, 1));
	TestTrue(TEXT("Tudo em ordem"), State.IsSound());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGInventoryArrangeTest, "TerraDaGaroa.Inventory.MoveSortAndEquip", TDGTestFlags)

bool FTDGInventoryArrangeTest::RunTest(const FString& Parameters)
{
	const UTDGItemDefinition& Bandage = *MakeItem(TEXT("Bandage"), 3, ETDGItemCategory::Consumable);
	const UTDGItemDefinition& Key = *MakeItem(TEXT("Key"), 1, ETDGItemCategory::Key);
	UTDGItemDefinition& Lamp = *MakeItem(TEXT("Lamp"));
	Lamp.bEquippable = true;

	FTDGInventoryState State(5);
	State.Add(Key, 1);
	State.Add(Bandage, 2);
	State.Add(Lamp, 1);
	const FGuid KeyId = State.Slots[0].InstanceId;

	TestTrue(TEXT("Leva para um espaço vazio"), State.Move(0, 4));
	TestEqual(TEXT("E deixa o antigo livre"), Describe(State), FString(TEXT("-, Bandage 2, Lamp 1, -, Key 1")));
	TestTrue(TEXT("A pilha é a mesma"), State.Slots[4].InstanceId == KeyId);
	TestTrue(TEXT("Troca dois de lugar"), State.Move(4, 1));
	TestEqual(TEXT("Sem perder nenhum"), Describe(State), FString(TEXT("-, Key 1, Lamp 1, -, Bandage 2")));
	TestFalse(TEXT("Um espaço vazio não vai a lugar nenhum"), State.Move(0, 1));

	TestFalse(TEXT("Uma chave não se equipa"), State.SetEquipped(1, true));
	TestTrue(TEXT("A lanterna, sim"), State.SetEquipped(2, true));
	State.Sort();
	TestEqual(TEXT("Organizar segue a categoria e não deixa buraco"), Describe(State), FString(TEXT("Lamp 1*, Bandage 2, Key 1, -, -")));
	State.Add(Lamp, 1);
	TestTrue(TEXT("Equipar outro"), State.SetEquipped(3, true));
	TestEqual(TEXT("Guarda o primeiro"), Describe(State), FString(TEXT("Lamp 1, Bandage 2, Key 1, Lamp 1*, -")));

	FTDGInventoryState Split(3);
	Split.Slots[0] = { &Bandage, 2, false, FGuid::NewGuid() };
	Split.Slots[1] = { &Bandage, 2, false, FGuid::NewGuid() };
	TestTrue(TEXT("Duas pilhas iguais se juntam"), Split.Move(0, 1));
	TestEqual(TEXT("Até o limite, e o resto fica"), Describe(Split), FString(TEXT("Bandage 1, Bandage 3, -")));
	TestTrue(TEXT("Tudo em ordem"), State.IsSound() && Split.IsSound());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGInventoryCombineTest, "TerraDaGaroa.Inventory.Combine", TDGTestFlags)

bool FTDGInventoryCombineTest::RunTest(const FString& Parameters)
{
	UTDGItemDefinition& Left = *MakeItem(TEXT("Left"));
	UTDGItemDefinition& Right = *MakeItem(TEXT("Right"));
	UTDGItemDefinition& Photo = *MakeItem(TEXT("Photo"));
	UTDGItemDefinition& Cloth = *MakeItem(TEXT("Cloth"), 5);
	UTDGItemRecipe& Recipe = *MakeRecipe(&Left, &Right, &Photo);

	FTDGInventoryState State(2);
	State.Add(Left, 1);
	State.Add(Right, 1);
	TestTrue(TEXT("Uma coisa não combina com ela mesma"), State.Combine(0, 0, Recipe) == ETDGCombineResult::NoRecipe);
	TestTrue(TEXT("As metades combinam em qualquer ordem"), State.Combine(1, 0, Recipe) == ETDGCombineResult::Done);
	TestEqual(TEXT("O resultado fica no lugar da segunda, e as metades somem"), Describe(State), FString(TEXT("Photo 1, -")));
	TestTrue(TEXT("Repetir não cria outra foto"), State.Combine(0, 1, Recipe) == ETDGCombineResult::NoRecipe);

	Recipe.bOrdered = true;
	FTDGInventoryState Ordered(3);
	Ordered.Add(Left, 1);
	Ordered.Add(Right, 1);
	TestTrue(TEXT("Com ordem, ao contrário não vale"), Ordered.Combine(1, 0, Recipe) == ETDGCombineResult::NoRecipe);
	TestTrue(TEXT("Na ordem certa, sim"), Ordered.Combine(0, 1, Recipe) == ETDGCombineResult::Done);

	UTDGItemRecipe& Bulk = *MakeRecipe(&Cloth, &Left, &Photo);
	Bulk.FirstQuantity = 3;
	Bulk.ResultQuantity = 2;
	FTDGInventoryState Full(2);
	Full.Add(Cloth, 2);
	Full.Add(Left, 1);
	TestTrue(TEXT("Falta pano"), Full.Combine(0, 1, Bulk) == ETDGCombineResult::NotEnough);
	Full.Add(Cloth, 3);
	TestTrue(TEXT("Duas fotos não cabem no espaço que sobra"), Full.Combine(0, 1, Bulk) == ETDGCombineResult::NoRoom);
	TestEqual(TEXT("E nada foi gasto na tentativa"), Describe(Full), FString(TEXT("Cloth 5, Left 1")));
	return true;
}

/** Milhares de operações sorteadas. Procura o que os exemplos escritos à mão não cobrem. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGInventoryIntegrityTest, "TerraDaGaroa.Inventory.NothingIsLostOrDuplicated", TDGTestFlags)

bool FTDGInventoryIntegrityTest::RunTest(const FString& Parameters)
{
	TArray<UTDGItemDefinition*> Items = { MakeItem(TEXT("One")), MakeItem(TEXT("Three"), 3, ETDGItemCategory::Consumable), MakeItem(TEXT("Nine"), 9, ETDGItemCategory::Ammunition), MakeItem(TEXT("Made")) };
	Items[0]->bEquippable = true;
	const UTDGItemRecipe& Recipe = *MakeRecipe(Items[0], Items[1], Items[3]);

	for (int32 Seed = 0; Seed < 20; ++Seed)
	{
		FRandomStream Random(Seed);
		FTDGInventoryState State(4);
		TMap<const UTDGItemDefinition*, int32> Expected;
		for (int32 Step = 0; Step < 500; ++Step)
		{
			const FTDGInventoryState Before = State;
			UTDGItemDefinition* Item = Items[Random.RandHelper(3)];
			const int32 Quantity = Random.RandRange(-1, 6);
			const int32 From = Random.RandRange(-1, 4);
			const int32 To = Random.RandRange(-1, 4);
			const FTDGItemStack Taken = Before.Slots.IsValidIndex(From) ? Before.Slots[From] : FTDGItemStack();
			bool bChanged = false;
			switch (Random.RandHelper(7))
			{
			case 0:
			case 1:
				bChanged = State.Add(*Item, Quantity);
				Expected.FindOrAdd(Item) += bChanged ? Quantity : 0;
				break;
			case 2:
				bChanged = State.Remove(*Item, Quantity);
				Expected.FindOrAdd(Item) -= bChanged ? Quantity : 0;
				break;
			case 3:
				bChanged = State.RemoveAt(From, Quantity);
				Expected.FindOrAdd(Taken.Item) -= bChanged ? Quantity : 0;
				break;
			case 4:
				bChanged = State.Move(From, To);
				break;
			case 5:
				bChanged = State.Combine(From, To, Recipe) == ETDGCombineResult::Done;
				Expected.FindOrAdd(Items[0]) -= bChanged ? 1 : 0;
				Expected.FindOrAdd(Items[1]) -= bChanged ? 1 : 0;
				Expected.FindOrAdd(Items[3]) += bChanged ? 1 : 0;
				break;
			default:
				Random.RandHelper(2) ? State.Sort() : void(State.SetEquipped(From, true));
				bChanged = true;
				break;
			}

			bool bRight = State.IsSound() && (bChanged || Describe(State) == Describe(Before));
			for (const UTDGItemDefinition* Each : Items)
			{
				bRight &= State.Count(*Each) == Expected.FindRef(Each);
			}
			if (!bRight)
			{
				AddError(FString::Printf(TEXT("Sorteio %d, passo %d: de [%s] para [%s]"), Seed, Step, *Describe(Before), *Describe(State)));
				return false;
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGInventoryPickUpTest, "TerraDaGaroa.Inventory.PickUp", TDGTestFlags)

bool FTDGInventoryPickUpTest::RunTest(const FString& Parameters)
{
	FTDGTestWorld World;
	ATDGCharacter& Body = *World.SpawnPlayer<ATDGPlayerController>();
	UTDGInventoryComponent& Inventory = *Body.GetInventory();
	UTDGItemDefinition& Key = *MakeItem(TEXT("Key"));
	Key.bEssential = true;

	int32 Changes = 0;
	Inventory.OnChanged.AddLambda([&Changes]() { ++Changes; });
	UTDGItemDefinition& Junk = *MakeItem(TEXT("Junk"));
	TestTrue(TEXT("Enche a bolsa"), Inventory.Add(Junk, Inventory.GetSlots().Num()));

	ATDGWorldItem* Object = World.GetTestWorld()->SpawnActor<ATDGWorldItem>(FVector(80, 0, 60), FRotator::ZeroRotator);
	Object->SetItem(&Key);
	const FTDGInteractionResult Refused = Object->Interact(&Body);
	TestFalse(TEXT("Com a bolsa cheia, não pega"), Refused.bDone);
	TestTrue(TEXT("E diz por quê"), Refused.Message.ToString().Contains(TEXT("espaço")));
	TestTrue(TEXT("A chave continua onde estava"), Object->CanInteract() && !Object->IsHidden());

	TestTrue(TEXT("Descarta algo"), Inventory.Discard(0));
	TestTrue(TEXT("Agora pega"), Object->Interact(&Body).bDone);
	TestTrue(TEXT("A chave some do mundo"), Object->IsTaken() && Object->IsHidden() && !Object->GetActorEnableCollision());
	TestFalse(TEXT("Uma segunda vez não rende outra"), Object->Interact(&Body).bDone);
	TestEqual(TEXT("Há uma chave só"), Inventory.GetState().Count(Key), 1);
	TestFalse(TEXT("O item essencial não pode ser descartado"), Inventory.Discard(Inventory.GetState().FindFirst(Key)));
	TestEqual(TEXT("Um aviso por mudança: encher, descartar e pegar"), Changes, 3);

	TestFalse(TEXT("Sem onde usar, nada é gasto"), TDGItemUse::Use(Body, Inventory.GetState().FindFirst(Key)).bDone);
	TestTrue(TEXT("E a chave fica"), Inventory.Has(Key));
	World.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGDocumentsTest, "TerraDaGaroa.Documents.Collection", TDGTestFlags)

bool FTDGDocumentsTest::RunTest(const FString& Parameters)
{
	FTDGTestWorld World;
	ATDGCharacter& Body = *World.SpawnPlayer<ATDGPlayerController>();
	UTDGDocumentsComponent& Documents = *Body.GetDocuments();
	UTDGDocumentDefinition* Report = NewObject<UTDGDocumentDefinition>();
	UTDGDocumentDefinition* Note = NewObject<UTDGDocumentDefinition>();

	ATDGWorldDocument* Paper = World.GetTestWorld()->SpawnActor<ATDGWorldDocument>(FVector(80, 0, 60), FRotator::ZeroRotator);
	Paper->SetDocument(Report);
	const FTDGInteractionResult Result = Paper->Interact(&Body);
	TestTrue(TEXT("Ler entrega o papel para a tela mostrar"), Result.bDone && Result.Show == Report);
	TestTrue(TEXT("E ele sai da mesa"), Paper->IsTaken() && Paper->IsHidden());
	TestTrue(TEXT("O papel está com o jogador"), Documents.Has(Report));
	TestFalse(TEXT("Ainda não foi lido: quem marca é a tela"), Documents.IsRead(Report));
	TestEqual(TEXT("Há um novo"), Documents.CountUnread(), 1);

	TestFalse(TEXT("O mesmo papel não entra duas vezes"), Documents.Add(*Report));
	TestTrue(TEXT("Outro entra"), Documents.Add(*Note));
	Documents.MarkRead(Report);
	TestEqual(TEXT("Sobra um novo"), Documents.CountUnread(), 1);
	TestEqual(TEXT("Na ordem em que vieram"), Documents.GetDocuments().Num() == 2 && Documents.GetDocuments()[0].Document == Report, true);
	TestEqual(TEXT("Documento não ocupa espaço na bolsa"), Body.GetInventory()->GetSlots().ContainsByPredicate([](const FTDGItemStack& Stack) { return !Stack.IsEmpty(); }), false);
	World.ForwardErrorMessages(this);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
