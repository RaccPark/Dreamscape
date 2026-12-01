// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "DSHitStopSubsystem.generated.h"

DECLARE_MULTICAST_DELEGATE(FOnHitStopEnded);

/**
 * 히트스톱
 * 월드 전체 시간 배율을 잠깐 낮췄다가 실제 시간으로 재서 되돌림
 *
 * 콤보 판정 타이머가 월드 TimerManager라 액터만 멈추면 몽타주와 어긋남
 * 전체를 멈추면 몽타주, 타이머, AI, 투사체가 같은 비율로 멈춘다
 *
 * 월드 TimerManager도 같이 느려지므로 복구는 타이머가 아니라 실제 시간 틱
 */
UCLASS()
class DREAMSCAPE_API UDSHitStopSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	// 진행 중이면 남은 시간과 새 요청 중 긴 쪽, 배율은 더 강한(작은) 쪽
	void RequestHitStop(float Duration, float TimeDilation);

	// 즉시 풀고 배율을 1로
	void StopHitStop();

	bool IsHitStopActive() const { return bHitStopActive; }

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual void Deinitialize() override;

	// 레그돌이 사라지는 현상 방지
	// 정지가 풀릴 때
	// 레그돌처럼 정지 중에 시작하면 안 되는 처리를 이 시점까지 미룸
	FOnHitStopEnded OnHitStopEnded;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	// 실제 시간(초)
	float RemainingTime = 0.0f;
	float CurrentDilation = 1.0f;

	// 남은 시간과 별개
	// Tick이 RemainingTime을 먼저 깎은 뒤 StopHitStop을 부르므로
	// 남은 시간으로 판단하면 종료 알림이 빠짐
	bool bHitStopActive = false;
};
