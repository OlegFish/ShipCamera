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
	 * @param HorizontalProgress Коэффициент поворота вокруг цели [0, 1].
	 * @param VerticalProgress Прогресс движения по вертикали [0, 1].
	 * @param Center Центр цели.
	 * @param HalfLength Половина длины горизонтального прямого участка.
	 * @param CurrentRadius Текущий радиус закруглений (входной/выходной).
	 * @param TargetRadius Целевой радиус закруглений.
	 * @param InterpSpeed Скорость интерполяции радиуса.
	 * @param DeltaTime Время с последнего кадра.
	 * @param VerticalHalfLength Половина высоты вертикального прямого участка.
	 * @param MinVerticalAngle Минимальный угол нижнего закругления в градусах (например, -90).
	 * @param MaxVerticalAngle Максимальный угол верхнего закругления в градусах (например, 90).
	 * @param OutPosition Выходная позиция камеры.
	 * @param OutRotation Выходное вращение камеры.
	 */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	static void GetStadiumCameraTransform(
		float HorizontalProgress,
		float VerticalProgress,
		const FVector& Center,
		float HalfLength,
		UPARAM(ref) float& CurrentRadius,
		float TargetRadius,
		float InterpSpeed,
		float DeltaTime,
		float VerticalHalfLength,
		float MinVerticalAngle,
		float MaxVerticalAngle,
		FVector& OutPosition,
		FRotator& OutRotation);
};
