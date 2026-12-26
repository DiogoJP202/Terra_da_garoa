// Terra da Garoa

#pragma once

#include "Blueprint/UserWidget.h"
#include "TDGHudWidget.generated.h"

class UTextBlock;

/** O pouco que aparece durante o jogo: o que a tecla E faz agora e a última frase. */
UCLASS(Abstract)
class UTDGHudWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Vazio esconde. */
	void SetPrompt(const FText& Text);
	FText GetPrompt() const;

	/** Fica na tela o tempo de ler. */
	void ShowMessage(const FText& Text);

	FText GetMessage() const;

private:
	void HideMessage();

	/** Segundos por letra, além de um mínimo. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG", meta = (ClampMin = "0", Units = "s"))
	float SecondsPerLetter = 0.06f;

	UPROPERTY(EditDefaultsOnly, Category = "TDG", meta = (ClampMin = "0", Units = "s"))
	float MinimumSeconds = 2.f;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> Prompt;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PromptText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> MessagePanel;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Message;

	FTimerHandle MessageTimer;
};
