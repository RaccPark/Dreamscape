// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "DSHitStopTypes.generated.h"

/**
 * 히트스톱(역경직) 한 종류의 설정
 * 월드 전체 시간을 잠깐 늦춤
 * Duration은 실제 시간
 */
USTRUCT(BlueprintType)
struct FDSHitStopSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HitStop")
	bool bEnabled = false;

	// 실제 시간(초). 월드 시간 배율과 무관
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HitStop", meta = (EditCondition = "bEnabled", ClampMin = "0.0", ClampMax = "0.5"))
	float Duration = 0.06f;

	// 정지 동안의 월드 시간 배율
	// 0.0001 = 사실상 정지 (엔진 최소값), 0.05 정도면 아주 느린 슬로
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HitStop", meta = (EditCondition = "bEnabled", ClampMin = "0.0001", ClampMax = "1.0"))
	float TimeDilation = 0.0001f;
};
