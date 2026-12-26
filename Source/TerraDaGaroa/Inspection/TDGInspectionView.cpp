// Terra da Garoa

#include "Inspection/TDGInspectionView.h"

#include "Inspection/TDGObjectDefinition.h"

namespace
{
	/** Cada passo multiplica, e não soma: aproximar parece igual de longe e de perto. */
	constexpr float ZoomStep = 1.2f;
}

void FTDGInspectionView::Reset(const FRotator& Start)
{
	Rotation = Start.Quaternion();
	Zoom = 1.f;
}

void FTDGInspectionView::Turn(double RightDegrees, double UpDegrees)
{
	// De quem olha de +X, a direita é -Y: girar para a direita é diminuir o yaw.
	Rotation = FRotator(UpDegrees, -RightDegrees, 0.0).Quaternion() * Rotation;
	Rotation.Normalize(); // Mil giros pequenos acumulam erro.
}

void FTDGInspectionView::ZoomBy(float Steps)
{
	Zoom = FMath::Clamp(Zoom * FMath::Pow(ZoomStep, Steps), 1.f, MaxZoom);
}

ETDGFaceView FTDGInspectionView::Look(const FTDGInspectionPoint& Point) const
{
	const FVector Facing = Rotation.RotateVector(Point.Facing.GetSafeNormal());
	if (Facing.X < FMath::Cos(FMath::DegreesToRadians(Point.MaxAngle)))
	{
		return ETDGFaceView::Hidden;
	}
	return Zoom + UE_KINDA_SMALL_NUMBER >= Point.MinZoom ? ETDGFaceView::Readable : ETDGFaceView::TooFar;
}

float FTDGInspectionView::FindFov(float Aspect) const
{
	const float HalfHeight = FMath::Tan(FMath::DegreesToRadians(VerticalFov * 0.5f)) / Zoom;
	return 2.f * FMath::RadiansToDegrees(FMath::Atan(HalfHeight * Aspect));
}

double FTDGInspectionView::FindDistance(double Radius, float Aspect)
{
	const double HalfHeight = FMath::Tan(FMath::DegreesToRadians(VerticalFov * 0.5));
	return Radius / FMath::Sin(FMath::Atan(HalfHeight * FMath::Min(1.0, static_cast<double>(Aspect))));
}
