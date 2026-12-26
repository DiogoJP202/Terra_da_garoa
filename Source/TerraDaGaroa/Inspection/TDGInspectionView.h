// Terra da Garoa

#pragma once

#include "CoreMinimal.h"

struct FTDGInspectionPoint;

/** O que se vê de uma face do objeto. */
enum class ETDGFaceView : uint8
{
	/** Está virada para o outro lado. */
	Hidden,
	/** Dá para notar que há algo, mas não para ler. */
	TooFar,
	Readable
};

/**
 * De que lado e de quão perto o objeto está sendo visto. Só as contas: não conhece malha, câmera
 * nem tela. Quem olha está em +X.
 */
struct FTDGInspectionView
{
	static constexpr float MaxZoom = 3.f;

	/** Abertura vertical da câmera sem aproximação. Estreita, para a perspectiva não deformar um objeto pequeno. */
	static constexpr float VerticalFov = 28.f;

	void Reset(const FRotator& Start);

	/**
	 * Gira em torno dos eixos da tela, e não dos do objeto: puxar para a direita sempre leva a face
	 * da frente para a direita, esteja ele como estiver.
	 */
	void Turn(double RightDegrees, double UpDegrees);

	/** Um passo da roda do mouse. Positivo aproxima. */
	void ZoomBy(float Steps);

	const FQuat& GetRotation() const { return Rotation; }
	float GetZoom() const { return Zoom; }

	ETDGFaceView Look(const FTDGInspectionPoint& Point) const;

	/**
	 * Abertura horizontal da câmera, em graus, para uma imagem com esta proporção. Aproximar é
	 * fechar a lente, e não andar com a câmera: ela nunca atravessa o objeto.
	 */
	float FindFov(float Aspect) const;

	/** A que distância um objeto deste raio cabe inteiro na imagem, virado para qualquer lado. */
	static double FindDistance(double Radius, float Aspect);

private:
	FQuat Rotation = FQuat::Identity;
	float Zoom = 1.f;
};
