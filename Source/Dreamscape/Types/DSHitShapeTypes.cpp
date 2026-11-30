// Fill out your copyright notice in the Description page of Project Settings.


#include "Types/DSHitShapeTypes.h"
#include "DrawDebugHelpers.h"

void FDSHitShape::GetOutline(const FTransform& ShapeWorld, TArray<FVector>& OutPoints) const
{
	OutPoints.Reset();

	// 범위 로컬 바닥 점을 월드로
	auto AddLocal = [&ShapeWorld, &OutPoints](float X, float Y)
		{
			OutPoints.Add(ShapeWorld.TransformPositionNoScale(FVector(X, Y, 0.0f)));
		};

	switch (ShapeType)
	{
	case EDSHitShapeType::Circle:
	{
		const int32 Segments = 32;
		for (int32 Index = 0; Index <= Segments; ++Index)
		{
			const float Angle = 2.0f * UE_PI * Index / Segments;
			AddLocal(Radius * FMath::Cos(Angle), Radius * FMath::Sin(Angle));
		}
		break;
	}

	case EDSHitShapeType::Box:
		AddLocal(BoxHalfExtent.X, BoxHalfExtent.Y);
		AddLocal(BoxHalfExtent.X, -BoxHalfExtent.Y);
		AddLocal(-BoxHalfExtent.X, -BoxHalfExtent.Y);
		AddLocal(-BoxHalfExtent.X, BoxHalfExtent.Y);
		AddLocal(BoxHalfExtent.X, BoxHalfExtent.Y);
		break;

	case EDSHitShapeType::Sector:
	{
		const int32 Segments = 16;
		const float HalfAngle = FMath::DegreesToRadians(SectorAngle * 0.5f);

		AddLocal(0.0f, 0.0f);
		for (int32 Index = 0; Index <= Segments; ++Index)
		{
			const float Angle = -HalfAngle + 2.0f * HalfAngle * Index / Segments;
			AddLocal(Radius * FMath::Cos(Angle), Radius * FMath::Sin(Angle));
		}
		AddLocal(0.0f, 0.0f);
		break;
	}

	default:
		break;
	}
}

FTransform FDSHitShape::MakeWorldTransform(const FTransform& BasisTransform) const
{
	// 바닥 판정이라 Pitch/Roll은 버린다. 보스가 기울어도 범위는 눕지 않는다
	const FRotator BasisRotation(0.0f, BasisTransform.Rotator().Yaw, 0.0f);
	const FVector Center = BasisTransform.GetLocation() + BasisRotation.RotateVector(Offset);

	return FTransform(FRotator(0.0f, BasisRotation.Yaw + Yaw, 0.0f), Center);
}

bool FDSHitShape::ContainsPoint(const FTransform& ShapeWorld, const FVector& WorldPoint) const
{
	// 범위 로컬로 옮기면 회전된 사각형도 축 정렬 비교로 끝난다
	const FVector Local = ShapeWorld.InverseTransformPositionNoScale(WorldPoint);

	if (FMath::Abs(Local.Z) > HeightTolerance)
	{
		return false;
	}

	switch (ShapeType)
	{
	case EDSHitShapeType::Circle:
		return FVector2D(Local.X, Local.Y).SizeSquared() <= FMath::Square(Radius);

	case EDSHitShapeType::Box:
		return FMath::Abs(Local.X) <= BoxHalfExtent.X && FMath::Abs(Local.Y) <= BoxHalfExtent.Y;

	case EDSHitShapeType::Sector:
	{
		const FVector2D Local2D(Local.X, Local.Y);
		if (Local2D.SizeSquared() > FMath::Square(Radius))
		{
			return false;
		}

		// 중심 바로 위는 방향이 없음
		// 범위 안으로 판정
		if (Local2D.IsNearlyZero())
		{
			return true;
		}

		// 정면(+X)에서 벌어진 각도
		// 좌우 대칭이라 abs(Y)로 0~180도만 봄
		const float AngleFromForward = FMath::RadiansToDegrees(FMath::Atan2(FMath::Abs(Local.Y), Local.X));
		return AngleFromForward <= SectorAngle * 0.5f;
	}

	default:
		return false;
	}
}

void FDSHitShape::DrawDebug(const UWorld* World, const FTransform& ShapeWorld, const FColor& Color) const
{
	if (!World)
	{
		return;
	}

	TArray<FVector> Outline;
	GetOutline(ShapeWorld, Outline);

	for (int32 Index = 1; Index < Outline.Num(); ++Index)
	{
		DrawDebugLine(World, Outline[Index - 1], Outline[Index], Color, false, -1.0f, 0, 3.0f);
	}

	// 범위 정면 표시
	const FVector Center = ShapeWorld.GetLocation();
	DrawDebugLine(World, Center, Center + ShapeWorld.GetRotation().GetForwardVector() * 80.0f, Color, false, -1.0f, 0, 3.0f);
}
