#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ShipCameraController.generated.h"

UCLASS()
class RAULCAMERA_API UShipCameraController : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Вычисляет положение и вращение камеры на траектории в форме стадиона.
	 * 
	 * @param CurrentHorizontalProgress Текущий коэффициент поворота (входной/выходной).
	 * @param TargetHorizontalProgress Целевой коэффициент поворота вокруг цели [0, 1].
	 * @param CurrentVerticalProgress Текущий прогресс по вертикали (входной/выходной).
	 * @param TargetVerticalProgress Целевой прогресс движения по вертикали [0, 1].
	 * @param Center Центр цели.
	 * @param HalfExtents Половины длин прямых участков по осям X, Y, Z.
	 * @param CurrentRadius Текущий радиус закруглений (входной/выходной).
	 * @param TargetRadius Целевой радиус закруглений.
	 * @param InterpSpeed Скорость интерполяции.
	 * @param DeltaTime Время с последнего кадра.
	 * @param MinVerticalAngle Минимальный угол нижнего закругления в градусах (например, -90).
	 * @param MaxVerticalAngle Максимальный угол верхнего закругления в градусах (например, 90).
	 * @param OutPosition Выходная позиция камеры.
	 * @param OutRotation Выходное вращение камеры.
	 */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	static void GetStadiumCameraTransform(
		UPARAM(ref) float& CurrentHorizontalProgress,
		float TargetHorizontalProgress,
		UPARAM(ref) float& CurrentVerticalProgress,
		float TargetVerticalProgress,
		const FVector& Center,
		const FVector& HalfExtents,
		UPARAM(ref) float& CurrentRadius,
		float TargetRadius,
		float InterpSpeed,
		float DeltaTime,
		float MinVerticalAngle,
		float MaxVerticalAngle,
		FVector& OutPosition,
		FRotator& OutRotation);
};
