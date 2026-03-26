#include "ShipCameraController.h"
#include "Kismet/KismetMathLibrary.h"

void UShipCameraController::GetStadiumCameraTransform(
	float& CurrentHorizontalProgress,
	float TargetHorizontalProgress,
	float& CurrentVerticalProgress,
	float TargetVerticalProgress,
	const FVector& Center,
	const FVector& HalfExtents,
	float& CurrentRadius,
	float TargetRadius,
	float InterpSpeed,
	float DeltaTime,
	float MinVerticalAngle,
	float MaxVerticalAngle,
	FVector& OutPosition,
	FRotator& OutRotation)
{
	// --- Интерполяция параметров ---
	CurrentRadius = FMath::FInterpTo(CurrentRadius, TargetRadius, DeltaTime, InterpSpeed);
	float Radius = CurrentRadius;

	// Плавная интерполяция прогресса перемещения
	// Для горизонтального прогресса (циклического [0, 1]) используем FMath::FInterpTo.
	// Если нужно обрабатывать переходы через 0/1 (кратчайший путь), логика была бы сложнее, 
	// но для базовой плавности FInterpTo достаточно, если Target не прыгает.
	CurrentHorizontalProgress = FMath::FInterpTo(CurrentHorizontalProgress, TargetHorizontalProgress, DeltaTime, InterpSpeed);
	CurrentVerticalProgress = FMath::FInterpTo(CurrentVerticalProgress, TargetVerticalProgress, DeltaTime, InterpSpeed);

	// --- Горизонтальное движение (в плоскости XY) ---
	float T = FMath::Fmod(CurrentHorizontalProgress, 1.0f);
	if (T < 0.0f) T += 1.0f;

	float SX = 2.0f * HalfExtents.X;
	float SY = 2.0f * HalfExtents.Y;
	
	// Чтобы T был стабильным при изменении радиуса, мы считаем ArcLen фиксированным для целей навигации (например, при Radius=100)
	// ИЛИ мы можем использовать веса, где углы имеют фиксированный вклад в параметр T.
	// Используем фиксированный вклад: прямые участки + 4 четверти круга с "эталонным" радиусом.
	const float ReferenceRadius = 100.0f; 
	float RefArcLen = 0.5f * PI * ReferenceRadius;
	float RefTotalLen = 2.0f * SX + 2.0f * SY + 4.0f * RefArcLen;
	
	float RefDist = T * RefTotalLen;
	float RefSegments[] = { SX, RefArcLen, SY, RefArcLen, SX, RefArcLen, SY, RefArcLen };

	float HX = HalfExtents.X;
	float HY = HalfExtents.Y;

	FVector CornerCenter = FVector::ZeroVector; 
	FVector RadialOffsetDir = FVector::ZeroVector;

	int32 SegIdx = 0;
	float Accumulated = 0.0f;
	while (SegIdx < 7 && RefDist > Accumulated + RefSegments[SegIdx])
	{
		Accumulated += RefSegments[SegIdx];
		SegIdx++;
	}
	float Alpha = (RefDist - Accumulated) / RefSegments[SegIdx];

	switch (SegIdx)
	{
	case 0: // Side 1: Top (+Y)
		CornerCenter = FVector(-HX + Alpha * SX, HY, 0.0f);
		RadialOffsetDir = FVector(0.0f, 1.0f, 0.0f);
		break;
	case 1: // Corner 1: Top-Right
	{
		float Angle = (1.0f - Alpha) * (PI * 0.5f);
		CornerCenter = FVector(HX, HY, 0.0f);
		RadialOffsetDir = FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0f);
		break;
	}
	case 2: // Side 2: Right (+X)
		CornerCenter = FVector(HX, HY - Alpha * SY, 0.0f);
		RadialOffsetDir = FVector(1.0f, 0.0f, 0.0f);
		break;
	case 3: // Corner 2: Bottom-Right
	{
		float Angle = -Alpha * (PI * 0.5f);
		CornerCenter = FVector(HX, -HY, 0.0f);
		RadialOffsetDir = FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0f);
		break;
	}
	case 4: // Side 3: Bottom (-Y)
		CornerCenter = FVector(HX - Alpha * SX, -HY, 0.0f);
		RadialOffsetDir = FVector(0.0f, -1.0f, 0.0f);
		break;
	case 5: // Corner 3: Bottom-Left
	{
		float Angle = (-0.5f - Alpha * 0.5f) * PI;
		CornerCenter = FVector(-HX, -HY, 0.0f);
		RadialOffsetDir = FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0f);
		break;
	}
	case 6: // Side 4: Left (-X)
		CornerCenter = FVector(-HX, -HY + Alpha * SY, 0.0f);
		RadialOffsetDir = FVector(-1.0f, 0.0f, 0.0f);
		break;
	case 7: // Corner 4: Top-Left
	{
		float Angle = (1.0f - Alpha * 0.5f) * PI;
		CornerCenter = FVector(-HX, HY, 0.0f);
		RadialOffsetDir = FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0f);
		break;
	}
	}

	// --- Вертикальное движение ---
	float V = FMath::Clamp(CurrentVerticalProgress, 0.0f, 1.0f);
	float VAngleMinRad = FMath::DegreesToRadians(MinVerticalAngle);
	float VAngleMaxRad = FMath::DegreesToRadians(MaxVerticalAngle);

	float VArcBottomLen = Radius * FMath::Abs(VAngleMinRad);
	float VStraightLen = 2.0f * HalfExtents.Z;
	float VArcTopLen = Radius * FMath::Abs(VAngleMaxRad);
	float VTotalLen = VArcBottomLen + VStraightLen + VArcTopLen;

	float LocalZ = 0.0f;
	float RadialScale = 1.0f;
	float LocalLookAtZ = 0.0f;

	if (VTotalLen > 0.0f)
	{
		float VDist = V * VTotalLen;
		if (VDist < VArcBottomLen)
		{
			float alphaV = VDist / VArcBottomLen;
			float Angle = VAngleMinRad * (1.0f - alphaV);
			RadialScale = FMath::Cos(Angle);
			LocalZ = -HalfExtents.Z + Radius * FMath::Sin(Angle);
			LocalLookAtZ = -HalfExtents.Z;
		}
		else if (VDist < VArcBottomLen + VStraightLen)
		{
			float alphaV = (VDist - VArcBottomLen) / VStraightLen;
			RadialScale = 1.0f;
			LocalZ = -HalfExtents.Z + alphaV * VStraightLen;
			LocalLookAtZ = LocalZ;
		}
		else
		{
			float alphaV = (VArcTopLen > 0.0f) ? (VDist - VArcBottomLen - VStraightLen) / VArcTopLen : 1.0f;
			float Angle = VAngleMaxRad * alphaV;
			RadialScale = FMath::Cos(Angle);
			LocalZ = HalfExtents.Z + Radius * FMath::Sin(Angle);
			LocalLookAtZ = HalfExtents.Z;
		}
	}

	OutPosition.X = Center.X + CornerCenter.X + RadialOffsetDir.X * Radius * RadialScale;
	OutPosition.Y = Center.Y + CornerCenter.Y + RadialOffsetDir.Y * Radius * RadialScale;
	OutPosition.Z = Center.Z + LocalZ;

	FVector LookAtWorldPos;
	LookAtWorldPos.X = Center.X + CornerCenter.X;
	LookAtWorldPos.Y = Center.Y + CornerCenter.Y;
	LookAtWorldPos.Z = Center.Z + LocalLookAtZ;

	OutRotation = UKismetMathLibrary::FindLookAtRotation(OutPosition, LookAtWorldPos);
}

