// Terra da Garoa

#include "Inspection/TDGInspectionStage.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Inspection/TDGInspectionView.h"
#include "Inspection/TDGObjectDefinition.h"
#include "Materials/MaterialInstanceDynamic.h"

ATDGInspectionStage::ATDGInspectionStage()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	PrimaryActorTick.bTickEvenWhenPaused = true; // Uma tela aberta para o jogo, e é nela que a foto aparece.

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	Turntable = CreateDefaultSubobject<USceneComponent>(TEXT("Turntable"));
	Turntable->SetupAttachment(GetRootComponent());

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Turntable);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCastShadow(false);

	Camera = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("Camera"));
	Camera->SetupAttachment(GetRootComponent());
	Camera->SetRelativeRotation(FRotator(0.0, 180.0, 0.0));
	Camera->bCaptureEveryFrame = false;
	Camera->bCaptureOnMovement = false;
	Camera->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	Camera->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;

	const auto Light = [this](const TCHAR* Name, const FVector& Place, float Intensity, const FLinearColor& Color)
	{
		UPointLightComponent* Made = CreateDefaultSubobject<UPointLightComponent>(Name);
		Made->SetupAttachment(GetRootComponent());
		Made->SetRelativeLocation(Place);
		Made->SetMobility(EComponentMobility::Movable);
		Made->SetIntensityUnits(ELightUnits::Candelas);
		Made->SetIntensity(Intensity);
		Made->SetLightColor(Color);
		Made->SetAttenuationRadius(1000.f);
		Made->SetCastShadows(false);
		return Made;
	};
	KeyLight = Light(TEXT("KeyLight"), FVector(180.0, 130.0, 150.0), 40.f, FLinearColor(1.f, 0.93f, 0.82f));
	FillLight = Light(TEXT("FillLight"), FVector(120.0, -190.0, -60.0), 18.f, FLinearColor(0.74f, 0.9f, 0.84f));

	// Um canal só daqui: nem a luz do mapa chega ao objeto, nem esta sai do estúdio.
	Mesh->SetLightingChannels(false, true, false);
	KeyLight->SetLightingChannels(false, true, false);
	FillLight->SetLightingChannels(false, true, false);
}

void ATDGInspectionStage::BeginPlay()
{
	Super::BeginPlay();

	// O clima e o acabamento da imagem pertencem ao mapa. Aqui, o objeto precisa ser lido igual em todos.
	Camera->ShowFlags.SetAntiAliasing(false);
	Camera->ShowFlags.SetAtmosphere(false);
	Camera->ShowFlags.SetBloom(false);
	Camera->ShowFlags.SetFog(false);
	Camera->ShowFlags.SetMotionBlur(false);
	Camera->ShowFlags.SetPostProcessMaterial(false);
	Camera->ShowFlags.SetSkyLighting(false);
	Camera->PostProcessBlendWeight = 1.f;
	Camera->PostProcessSettings.bOverride_AutoExposureMethod = true;
	Camera->PostProcessSettings.AutoExposureMethod = EAutoExposureMethod::AEM_Manual;
	Camera->PostProcessSettings.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	Camera->PostProcessSettings.AutoExposureApplyPhysicalCameraExposure = false;
	Camera->PostProcessSettings.bOverride_AutoExposureBias = true;
	Camera->PostProcessSettings.AutoExposureBias = 0.f;

	// Sem a curva de filme, que escurece os tons baixos: aqui o que importa é ler o objeto.
	Camera->PostProcessSettings.bOverride_ToneCurveAmount = true;
	Camera->PostProcessSettings.ToneCurveAmount = 0.f;
	Camera->PostProcessSettings.bOverride_ExpandGamut = true;
	Camera->PostProcessSettings.ExpandGamut = 0.f;
	Camera->PostProcessSettings.bOverride_BlueCorrection = true;
	Camera->PostProcessSettings.BlueCorrection = 0.f;
	Camera->ShowOnlyComponent(Mesh);

	SetObject(nullptr);
}

void ATDGInspectionStage::SetObject(const UTDGObjectDefinition* Object)
{
	UStaticMesh* Shape = Object ? Object->Mesh.Get() : nullptr;
	Mesh->SetStaticMesh(Shape);
	if (Shape)
	{
		const FBoxSphereBounds Bounds = Shape->GetBounds();
		Mesh->SetRelativeLocation(-Bounds.Origin);
		Turntable->SetRelativeScale3D(FVector(StageRadius / FMath::Max(Bounds.SphereRadius, 0.1)));
	}
	GetRootComponent()->SetVisibility(Shape != nullptr, true);
	SetActorTickEnabled(false);
}

bool ATDGInspectionStage::IsInUse() const
{
	return KeyLight->IsVisible();
}

void ATDGInspectionStage::Shoot(const FTDGInspectionView& View, const FIntPoint& Size)
{
	if (!Film)
	{
		Film = NewObject<UTextureRenderTarget2D>(this);
		Film->Filter = TextureFilter::TF_Nearest;
		Film->RenderTargetFormat = ETextureRenderTargetFormat::RTF_RGBA16f; // Linear: em 8 bits, os tons escuros virariam degraus.
		Film->ClearColor = FLinearColor::Black;
		Film->InitAutoFormat(Size.X, Size.Y);
		Camera->TextureTarget = Film;
		Picture = UMaterialInstanceDynamic::Create(PictureMaterial, this);
		Picture->SetTextureParameterValue(TEXT("Picture"), Film);
	}
	else if (Film->SizeX != Size.X || Film->SizeY != Size.Y)
	{
		Film->ResizeTarget(Size.X, Size.Y);
	}

	const float Aspect = static_cast<float>(Size.X) / FMath::Max(1, Size.Y);
	Turntable->SetRelativeRotation(View.GetRotation());
	Camera->SetRelativeLocation(FVector(FTDGInspectionView::FindDistance(StageRadius, Aspect), 0.0, 0.0));
	Camera->FOVAngle = View.FindFov(Aspect);
	TakePicture();

	// No pacote, a Unreal só desenha uma malha nova depois que a placa de vídeo prepara o material dela,
	// alguns quadros mais tarde. Até lá a foto sai vazia, e é preciso tirar outra.
	SetActorTickEnabled(!Mesh->GetSceneProxy());
}

void ATDGInspectionStage::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Mesh->GetSceneProxy())
	{
		TakePicture();
		SetActorTickEnabled(false);
	}
}

void ATDGInspectionStage::TakePicture()
{
	Camera->CaptureScene();
	++Shots;
}

UMaterialInterface* ATDGInspectionStage::GetPicture() const
{
	return Picture;
}
