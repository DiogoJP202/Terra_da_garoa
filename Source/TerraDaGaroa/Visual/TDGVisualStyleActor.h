// Terra da Garoa

#pragma once

#include "GameFramework/Actor.h"
#include "TDGVisualStyleActor.generated.h"

class FViewport;
class UMaterialParameterCollection;
class UPostProcessComponent;
class UTDGVisualStyle;

/**
 * Aplica um estilo visual ao mapa. Há um por mapa.
 *
 * Só leva números a quem desenha: a resolução vai para a engine, e o resto para uma
 * coleção de parâmetros que o pós-processo e o material-base leem. Nenhum objeto da
 * cena precisa saber que o estilo existe.
 */
UCLASS()
class ATDGVisualStyleActor : public AActor
{
	GENERATED_BODY()

public:
	ATDGVisualStyleActor();

	/** Pode ser chamado durante o jogo. */
	void SetStyle(const UTDGVisualStyle* InStyle);
	const UTDGVisualStyle* GetStyle() const { return Style; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void ApplyParameters();

	/** Refeita quando a janela muda de tamanho, porque o pixel depende da altura dela. */
	void ApplyResolution();
	void HandleViewportResized(FViewport* Viewport, uint32 Unused);

	/** Cores e pontilhado. O material fica nas configurações do componente, no Blueprint. */
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UPostProcessComponent> PostProcess;

	/** Estilo com que o mapa começa. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	TObjectPtr<const UTDGVisualStyle> Style;

	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	TObjectPtr<UMaterialParameterCollection> Parameters;

	FDelegateHandle ResizedHandle;
};
