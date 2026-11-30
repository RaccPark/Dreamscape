// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "DSWeaponTrailTypes.generated.h"

class UNiagaraSystem;

/**
 * 검 한 종의 휘두르기 트레일 설정
 * UDSWeaponItemData가 들고, ADSSwordWeaponBase가 스윙마다 읽음
 *
 * 리본 꼬리 길이 = Lifetime * 칼 끝 속도
 * 칼날 위 범위(Coverage)는 무기 메시 Start 소켓(0) ~ End 소켓(1) 사이 비율
 */
USTRUCT(BlueprintType)
struct FDSWeaponTrailSettings
{
	GENERATED_BODY()

	// 비우면 이 무기는 트레일이 없다 (보스 무기 등)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trail")
	TObjectPtr<UNiagaraSystem> TrailSystem = nullptr;

	// 트레일 색
	// 알파 = 불투명도
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trail")
	FLinearColor Color = FLinearColor(1.0f, 0.15f, 0.1f, 1.0f);

	// 색에 곱하는 밝기
	// 1을 넘으면 블룸으로 번짐
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trail", meta = (ClampMin = "0.0"))
	float GlowIntensity = 5.0f;

	// 리본 한 점이 사라질 때까지 걸리는 시간(초)
	// 꼬리 길이를 정하며, 업그레이드 0 기준으로 튜닝한다
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trail", meta = (ClampMin = "0.01"))
	float Lifetime = 0.15f;

	// 공격 속도 업그레이드만큼 Lifetime을 줄여 꼬리 길이를 유지할지
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trail")
	bool bScaleLifetimeByAttackRate = true;

	// 칼날 위 트레일 시작, 끝 (Start 소켓 0 ~ End 소켓 1)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trail", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float CoverageStart = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trail", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float CoverageEnd = 1.0f;

	// 폭 배율
	// 1 = 덮는 범위 길이 그대로
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trail", meta = (ClampMin = "0.0"))
	float WidthScale = 1.0f;
};