// Terra da Garoa

#pragma once

#include "Blueprint/UserWidget.h"
#include "Components/PanelWidget.h"
#include "UI/TDGMenuRules.h"
#include "TDGScreen.generated.h"

class ATDGCharacter;
class UTDGInterfaceComponent;

/**
 * Uma tela que ocupa o jogador enquanto o mundo espera. Traduz teclas em pedidos; cada tela
 * decide o que fazer com eles. Quem abre, fecha e para o jogo é o UTDGInterfaceComponent.
 */
UCLASS(Abstract)
class UTDGScreen : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetInterface(UTDGInterfaceComponent& InInterface);

	/** Chamado toda vez que ela aparece. A mesma tela é usada de novo, então aqui ela volta ao começo. */
	virtual void Open() {}

	/** Falso se a tela não tem o que fazer com o pedido. Voltar e fechar sem resposta fecham a tela. */
	virtual bool HandleCommand(ETDGMenuCommand Command) { return false; }

	/** O caminho de uma tecla, a partir daqui. Falso se ela não quer dizer nada para as telas. */
	bool Press(const FKey& Key);

protected:
	virtual void NativeOnInitialized() override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;

	/** O personagem de quem está vendo. */
	ATDGCharacter* GetBody() const;
	UTDGInterfaceComponent& GetInterface() const { return *Interface; }

	/** Deixa o painel com esta quantidade de itens, reaproveitando os que já existem. Prepare roda uma vez para cada novo. */
	template <typename T>
	void Fill(UPanelWidget& Panel, TSubclassOf<T> Class, TArray<TObjectPtr<T>>& Entries, int32 Count, TFunctionRef<void(T&)> Prepare)
	{
		while (Entries.Num() < Count)
		{
			T* Entry = CreateWidget<T>(this, Class);
			Entry->Index = Entries.Num();
			Prepare(*Entry);
			Panel.AddChild(Entry);
			Entries.Add(Entry);
		}
		for (int32 Index = 0; Index < Entries.Num(); ++Index)
		{
			Entries[Index]->SetVisibility(Index < Count ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		}
	}

private:
	TWeakObjectPtr<UTDGInterfaceComponent> Interface;
};
