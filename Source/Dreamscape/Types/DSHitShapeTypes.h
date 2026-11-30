// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "DSHitShapeTypes.generated.h"

/**
 * 공격 범위 모양
 * 전부 바닥 기준 2D 모양으로 판정하고, 같은 모양으로 경고를 그린다
 */
UENUM(BlueprintType)
enum class EDSHitShapeType : uint8
{
	Circle UMETA(DisplayName = "Circle"),
	Box UMETA(DisplayName = "Box"),
	Sector UMETA(DisplayName = "Sector")
};

/**
 * 범위가 어디를 기준으로 뜨는지
 */
UENUM(BlueprintType)
enum class EDSHitBasis : uint8
{
	Owner UMETA(DisplayName = "Owner"),
	Socket UMETA(DisplayName = "Socket"),
	Target UMETA(DisplayName = "Target"),
};

/**
 * 넉백 방향 기준
 */
UENUM(BlueprintType)
enum class EDSKnockbackDirection : uint8
{
	FromCenter UMETA(DisplayName = "범위 중심에서 바깥"),
	ShapeForward UMETA(DisplayName = "범위 정면 방향"),
};

/**
 * 공격 범위 하나의 모양과 피해 데이터
 * 순수 데이터. 런타임 상태(위치, 맞힘 여부)를 넣지 않는다 - 노티파이가 들고 여러 보스가 공유한다
 * 좌표는 기준점(보스 발밑) 로컬: X = 정면, Y = 오른쪽, Z = 위
 */
USTRUCT(BlueprintType)
struct DREAMSCAPE_API FDSHitShape
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape")
	EDSHitShapeType ShapeType = EDSHitShapeType::Circle;

	// 범위 기준 점
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape")
	EDSHitBasis Basis = EDSHitBasis::Owner;

	// 기준점이 소켓이면 소켓 이름을 입력할 수 있게
	// 위치(X, Y)만 소켓을 따르고 높이와 방향은 발밑과 정면
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape", meta = (EditCondition = "Basis == EDSHitBasis::Socket", EditConditionHides))
	FName SocketName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape", meta = (EditCondition = "Basis != EDSHitBasis::Target", EditConditionHides))
	bool bFollowBasis = false;

	// 기준점에서 범위 중심까지 (기준점 로컬)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape")
	FVector Offset = FVector::ZeroVector;

	// 기준점 정면에서 더 돌릴 각도
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape")
	float Yaw = 0.0f;

	// 원, 부채꼴 반지름
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape", meta = (ClampMin = "1.0", EditCondition = "ShapeType != EDSHitShapeType::Box", EditConditionHides))
	float Radius = 150.0f;

	// 부채꼴 전체 각도
	// 정면에서 좌우로 절반씩 벌어짐
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape", meta = (ClampMin = "1.0", ClampMax = "360.0", EditCondition = "ShapeType == EDSHitShapeType::Sector", EditConditionHides))
	float SectorAngle = 90.0f;

	// 사각형 반 크기
	// X = 앞뒤, Y = 좌우
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape", meta = (EditCondition = "ShapeType == EDSHitShapeType::Box", EditConditionHides))
	FVector2D BoxHalfExtent = FVector2D(150.0f, 100.0f);

	// 범위 바닥 높이에서 위아래로 이 안에 발이 있어야 맞는다
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape", meta = (ClampMin = "0.0"))
	float HeightTolerance = 180.0f;

	// 보스 기본 피해 * 이 배수
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage", meta = (ClampMin = "0.0"))
	float DamageMultiplier = 1.0f;

	// 0이면 넉백 없음
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage", meta = (ClampMin = "0.0"))
	float KnockbackStrength = 0.0f;

	// 넉백 방향 기준
	// 직사각형(돌진, 휘두르기)은 정면 방향이 자연스러움
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage", meta = (EditCondition = "KnockbackStrength > 0.0", EditConditionHides))
	EDSKnockbackDirection KnockbackDirection = EDSKnockbackDirection::FromCenter;

	// 바닥에 그릴 닫힌 외곽선 (마지막 점 = 첫 점)
	// 디버그 드로우와 몽타주 미리보기가 같이 사용
	void GetOutline(const FTransform& ShapeWorld, TArray<FVector>& OutPoints) const;

	// 기준점 월드 트랜스폼(발밑) -> 범위 월드 트랜스폼. 회전은 Yaw만 남긴다
	FTransform MakeWorldTransform(const FTransform& BasisTransform) const;

	// 월드 점(발 위치)이 범위 안인지. ShapeWorld는 MakeWorldTransform의 결과
	bool ContainsPoint(const FTransform& ShapeWorld, const FVector& WorldPoint) const;

	// 한 프레임짜리 디버그 드로우
	void DrawDebug(const UWorld* World, const FTransform& ShapeWorld, const FColor& Color) const;
};

/**
 * 노티파이별 경고 색 덮어쓰기
 * bOverride가 꺼져 있으면 보스(UDSHitboxComponent)의 기본 색을 사용
 */
USTRUCT(BlueprintType)
struct DREAMSCAPE_API FDSHitboxColorOverride
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Color")
	bool bOverride = false;

	// 경고 구간 색
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Color", meta = (EditCondition = "bOverride"))
	FLinearColor WarningColor = FLinearColor(1.0f, 0.6f, 0.0f, 1.0f);

	// 판정 구간 색
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Color", meta = (EditCondition = "bOverride"))
	FLinearColor ActiveColor = FLinearColor(1.0f, 0.05f, 0.0f, 1.0f);
};
