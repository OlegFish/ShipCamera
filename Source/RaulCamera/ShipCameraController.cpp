#include "ShipCameraController.h"
#include "Kismet/KismetMathLibrary.h"

void UShipCameraController::GetStadiumCameraTransform(
	float HorizontalProgress,
	float VerticalProgress,
	const FVector& Center,
	float HalfLength,
	float& CurrentRadius,
	float TargetRadius,
	float InterpSpeed,
	float DeltaTime,
	float VerticalHalfLength,
	float MinVerticalAngle,
	float MaxVerticalAngle,
	FVector& OutPosition,
	FRotator& OutRotation)
{
	// --- Интерполяция радиуса ---
	CurrentRadius = FMath::FInterpTo(CurrentRadius, TargetRadius, DeltaTime, InterpSpeed);
	float Radius = CurrentRadius;

	// --- Горизонтальное движение (плоскость XY) ---
	float T = FMath::Fmod(HorizontalProgress, 1.0f);
	if (T < 0.0f) T += 1.0f;
	
	float StraightLen = 2.0f * HalfLength;
	float ArcLen = PI * Radius;
	float TotalLen = 2.0f * StraightLen + 2.0f * ArcLen;
	
	float CurrentDistance = T * TotalLen;
	FVector BaseLocalPos = FVector::ZeroVector;
	FVector LocalLookAtXY = FVector::ZeroVector;
	
	if (CurrentDistance <= StraightLen)
	{
		float alpha = CurrentDistance / StraightLen;
		BaseLocalPos.X = -HalfLength + alpha * StraightLen;
		BaseLocalPos.Y = Radius;
		
		LocalLookAtXY.X = BaseLocalPos.X;
		LocalLookAtXY.Y = 0.0f;
	}
	else if (CurrentDistance <= StraightLen + ArcLen)
	{
		float alpha = (CurrentDistance - StraightLen) / ArcLen;
		float Angle = (0.5f - alpha) * PI;
		BaseLocalPos.X = HalfLength + Radius * FMath::Cos(Angle);
		BaseLocalPos.Y = Radius * FMath::Sin(Angle);
		
		LocalLookAtXY.X = HalfLength;
		LocalLookAtXY.Y = 0.0f;
	}
	else if (CurrentDistance <= 2.0f * StraightLen + ArcLen)
	{
		float alpha = (CurrentDistance - (StraightLen + ArcLen)) / StraightLen;
		BaseLocalPos.X = HalfLength - alpha * StraightLen;
		BaseLocalPos.Y = -Radius;
		
		LocalLookAtXY.X = BaseLocalPos.X;
		LocalLookAtXY.Y = 0.0f;
	}
	else
	{
		float alpha = (CurrentDistance - (2.0f * StraightLen + ArcLen)) / ArcLen;
		float Angle = (1.5f - alpha) * PI;
		BaseLocalPos.X = -HalfLength + Radius * FMath::Cos(Angle);
		BaseLocalPos.Y = Radius * FMath::Sin(Angle);
		
		LocalLookAtXY.X = -HalfLength;
		LocalLookAtXY.Y = 0.0f;
	}

	// --- Вертикальное движение (профиль половины стадиона) ---
	float V = FMath::Clamp(VerticalProgress, 0.0f, 1.0f);
	
	float VAngleMinRad = FMath::DegreesToRadians(MinVerticalAngle);
	float VAngleMaxRad = FMath::DegreesToRadians(MaxVerticalAngle);

	float VArcBottomLen = Radius * FMath::Abs(VAngleMinRad);
	float VStraightLen = 2.0f * VerticalHalfLength;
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
			float alpha = VDist / VArcBottomLen;
			float Angle = VAngleMinRad * (1.0f - alpha);
			RadialScale = FMath::Cos(Angle);
			LocalZ = -VerticalHalfLength + Radius * FMath::Sin(Angle);
			
			LocalLookAtZ = -VerticalHalfLength;
		}
		else if (VDist < VArcBottomLen + VStraightLen)
		{
			float alpha = (VDist - VArcBottomLen) / VStraightLen;
			RadialScale = 1.0f;
			LocalZ = -VerticalHalfLength + alpha * VStraightLen;
			
			LocalLookAtZ = LocalZ;
		}
		else
		{
			float alpha = (VArcTopLen > 0.0f) ? (VDist - VArcBottomLen - VStraightLen) / VArcTopLen : 1.0f;
			float Angle = VAngleMaxRad * alpha;
			RadialScale = FMath::Cos(Angle);
			LocalZ = VerticalHalfLength + Radius * FMath::Sin(Angle);
			
			LocalLookAtZ = VerticalHalfLength;
		}
	}

	OutPosition.X = Center.X + BaseLocalPos.X * RadialScale;
	OutPosition.Y = Center.Y + BaseLocalPos.Y * RadialScale;
	OutPosition.Z = Center.Z + LocalZ;

	FVector LookAtWorldPos;
	LookAtWorldPos.X = Center.X + LocalLookAtXY.X;
	LookAtWorldPos.Y = Center.Y + LocalLookAtXY.Y;
	LookAtWorldPos.Z = Center.Z + LocalLookAtZ;
	
	OutRotation = UKismetMathLibrary::FindLookAtRotation(OutPosition, LookAtWorldPos);
}

