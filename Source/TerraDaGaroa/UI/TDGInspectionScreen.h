// Terra da Garoa

#pragma once

#include "Inspection/TDGInspectionView.h"
#include "UI/TDGScreen.h"
#include "TDGInspectionScreen.generated.h"

class UImage;
class UTDGObjectDefinition;
class UTDGTextEntry;
class UTextBlock;

/**
 * Um objeto na mão: vira para qualquer lado e chega mais perto. O que há para achar está na ficha
 * dele, e só conta depois de o jogador olhar do lado certo e confirmar.
 */
UCLASS(Abstract)
class UTDGInspectionScreen : public UTDGScreen
{
	GENERATED_BODY()

public:
	/** O que será visto, e se "Voltar" leva ao inventário ou ao jogo. Chame antes de abrir. */
	void SetObject(const UTDGObjectDefinition& InObject, bool bInFromItems);

	virtual void Open() override;
	virtual bool HandleCommand(ETDGMenuCommand Command) override;

	const FTDGInspectionView& GetView() const { return View; }
	const UTDGObjectDefinition* GetObject() const { return Object.Get(); }

	/** A face com algo que o jogador está vendo agora, ou nulo. */
	const FTDGInspectionPoint* FindSeen() const;
	FText GetFinding() const;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& Geometry, float DeltaSeconds) override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply NativeOnKeyUp(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply NativeOnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply NativeOnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event) override;

private:
	void Turn(double RightDegrees, double UpDegrees);
	void Zoom(float Steps);
	void Straighten();
	void WriteDown();
	void GoBack();

	/** Diz o que há para ver deste ângulo. A foto fica para o próximo quadro: o mouse chega a mover várias vezes em um. */
	void Refresh();

	UPROPERTY(EditDefaultsOnly, Category = "TDG", meta = (ClampMin = "10", Units = "deg"))
	float KeyDegreesPerSecond = 130.f;

	/** Para cada pixel da interface, que tem 640 de largura. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG", meta = (ClampMin = "0.05"))
	float MouseDegreesPerPixel = 0.7f;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ObjectName;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ObjectDescription;

	/** O tamanho do pincel, no Blueprint, é o da foto. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> ObjectView;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Finding;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ZoomLevel;

	/** Só aparece quando há o que anotar. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTDGTextEntry> NoteCommand;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTDGTextEntry> ResetCommand;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTDGTextEntry> BackCommand;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Hint;

	FTDGInspectionView View;
	TWeakObjectPtr<const UTDGObjectDefinition> Object;

	/** Direções seguradas. A rotação é contínua, e não aos saltos da repetição do teclado. */
	TSet<ETDGMenuCommand> Held;
	bool bFromItems = false;
	bool bNeedsPhoto = false;
};
