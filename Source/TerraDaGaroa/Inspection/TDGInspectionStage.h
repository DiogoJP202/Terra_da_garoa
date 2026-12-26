// Terra da Garoa

#pragma once

#include "GameFramework/Actor.h"
#include "TDGInspectionStage.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class USceneCaptureComponent2D;
class UStaticMeshComponent;
class UTDGObjectDefinition;
class UTextureRenderTarget2D;
struct FTDGInspectionView;

/**
 * Estúdio onde um objeto é visto de perto: a mesma luz e o mesmo enquadramento em qualquer mapa e
 * para qualquer tamanho. Há um só por mapa, longe do cenário, usado de novo a cada objeto.
 *
 * Fotografa quando pedem, e não a cada quadro. Sem objeto, tudo nele fica apagado e não custa nada.
 */
UCLASS()
class ATDGInspectionStage : public AActor
{
	GENERATED_BODY()

public:
	ATDGInspectionStage();

	/** Põe este objeto no estúdio, no lugar do anterior. Nulo esvazia. */
	void SetObject(const UTDGObjectDefinition* Object);

	/** Nova foto, deste tamanho em pixels. */
	void Shoot(const FTDGInspectionView& View, const FIntPoint& Size);

	/** A última foto, pronta para uma UImage. É sempre o mesmo material. */
	UMaterialInterface* GetPicture() const;

	bool IsInUse() const;
	int32 CountShots() const { return Shots; }

	/** Só enquanto espera a malha recém-posta ficar pronta para a foto. */
	virtual void Tick(float DeltaSeconds) override;

	/** Onde ele fica: abaixo de qualquer mapa. */
	static FVector GetPlace() { return FVector(0.0, 0.0, -100000.0); }

protected:
	virtual void BeginPlay() override;

private:
	void TakePicture();

	/** Todo objeto é ampliado ou reduzido para este raio, em cm. Assim a luz é uma só para a chave e para o rádio. */
	static constexpr double StageRadius = 50.0;

	/** Gira em torno do centro do objeto, e não do pivô, que pode estar em qualquer ponto da malha. */
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<USceneComponent> Turntable;

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<USceneCaptureComponent2D> Camera;

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UPointLightComponent> KeyLight;

	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UPointLightComponent> FillLight;

	/** Material de interface com o parâmetro "Picture". */
	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	TObjectPtr<UMaterialInterface> PictureMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> Film;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Picture;

	int32 Shots = 0;
};
