// Terra da Garoa

#include "Visual/TDGVisualStyleActor.h"

#include "Components/PostProcessComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialParameterCollection.h"
#include "TerraDaGaroa.h"
#include "UnrealClient.h"
#include "Visual/TDGPixelSize.h"
#include "Visual/TDGVisualStyle.h"

namespace
{
	/** Vale enquanto o mapa está aberto e perde para o que for digitado no console. */
	constexpr EConsoleVariableFlags StylePriority = ECVF_SetByGameOverride;

	IConsoleVariable* FindScreenPercentage() { return IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage")); }
	IConsoleVariable* FindUpscaleQuality() { return IConsoleManager::Get().FindConsoleVariable(TEXT("r.Upscale.Quality")); }
}

ATDGVisualStyleActor::ATDGVisualStyleActor()
{
	PostProcess = CreateDefaultSubobject<UPostProcessComponent>(TEXT("PostProcess"));
	PostProcess->bUnbound = true;
	SetRootComponent(PostProcess);
}

void ATDGVisualStyleActor::BeginPlay()
{
	Super::BeginPlay();
	ResizedHandle = FViewport::ViewportResizedEvent.AddUObject(this, &ATDGVisualStyleActor::HandleViewportResized);
	SetStyle(Style);
}

void ATDGVisualStyleActor::EndPlay(const EEndPlayReason::Type Reason)
{
	FViewport::ViewportResizedEvent.Remove(ResizedHandle);

	// No editor, a resolução baixa continuaria valendo depois de parar o jogo.
	FindScreenPercentage()->Unset(StylePriority);
	FindUpscaleQuality()->Unset(StylePriority);
	Super::EndPlay(Reason);
}

void ATDGVisualStyleActor::SetStyle(const UTDGVisualStyle* InStyle)
{
	Style = InStyle;
	if (!Style || !Parameters)
	{
		UE_LOG(LogTDG, Error, TEXT("%s está sem estilo ou sem coleção de parâmetros. Use BP_VisualStyle."), *GetName());
		return;
	}
	ApplyParameters();
	ApplyResolution();
}

void ATDGVisualStyleActor::ApplyParameters()
{
	const auto Set = [this](const TCHAR* Name, float Value) { UKismetMaterialLibrary::SetScalarParameterValue(this, Parameters, Name, Value); };
	Set(TEXT("ColorLevels"), Style->ColorLevels);
	Set(TEXT("Dither"), Style->Dither);
	Set(TEXT("VertexGridLines"), Style->VertexGridLines);
	Set(TEXT("TextureWarp"), Style->TextureWarp);

	PostProcess->bEnabled = Style->ColorLevels > 0;
}

void ATDGVisualStyleActor::ApplyResolution()
{
	const UGameViewportClient* Client = GetWorld()->GetGameViewport();
	const int32 ScreenHeight = Client && Client->Viewport ? Client->Viewport->GetSizeXY().Y : 0;
	if (!Style || ScreenHeight <= 0)
	{
		return; // Sem janela, como nos testes, não há o que ampliar.
	}
	FindScreenPercentage()->Set(100.f / TDGPixelSize::Choose(ScreenHeight, Style->TargetLines), StylePriority);
	FindUpscaleQuality()->Set(0, StylePriority); // Sem filtro: pixels nítidos em vez de imagem borrada.
}

void ATDGVisualStyleActor::HandleViewportResized(FViewport* Viewport, uint32 Unused)
{
	const UGameViewportClient* Client = GetWorld()->GetGameViewport();
	if (Client && Client->Viewport == Viewport)
	{
		ApplyResolution();
	}
}
