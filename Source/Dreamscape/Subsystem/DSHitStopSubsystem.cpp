// Fill out your copyright notice in the Description page of Project Settings.

#include "Subsystem/DSHitStopSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

void UDSHitStopSubsystem::RequestHitStop(float Duration, float TimeDilation)
{
	if (Duration <= 0.0f)
	{
		return;
	}

	const float TargetDilation = FMath::Clamp(TimeDilation, 0.0001f, 1.0f);

	// 겹치면 더하지 않음
	// 연타로 정지가 계속 늘어나지 않게
	CurrentDilation = IsHitStopActive() ? FMath::Min(CurrentDilation, TargetDilation) : TargetDilation;
	RemainingTime = FMath::Max(RemainingTime, Duration);
	bHitStopActive = true;

	UGameplayStatics::SetGlobalTimeDilation(GetWorld(), CurrentDilation);
}

void UDSHitStopSubsystem::StopHitStop()
{
	const bool bWasActive = bHitStopActive;

	bHitStopActive = false;
	RemainingTime = 0.0f;
	CurrentDilation = 1.0f;

	UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.0f);

	if (bWasActive)
	{
		OnHitStopEnded.Broadcast();
	}
}

void UDSHitStopSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!IsHitStopActive())
	{
		return;
	}

	// DeltaTime은 시간 배율이 걸린 값이라 거의 0
	// 실제 경과 시간으로 측정
	// 일시정지 중에는 이 틱이 돌지 않으므로 정지 시간이 줄지 않음
	RemainingTime -= GetWorld()->DeltaRealTimeSeconds;

	if (RemainingTime <= 0.0f)
	{
		StopHitStop();
	}
}

TStatId UDSHitStopSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UDSHitStopSubsystem, STATGROUP_Tickables);
}

void UDSHitStopSubsystem::Deinitialize()
{
	// 레벨 전환, PIE 종료 도중이어도 배율이 남지 않게
	if (IsHitStopActive())
	{
		StopHitStop();
	}

	Super::Deinitialize();
}

bool UDSHitStopSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	// 에디터 월드에서는 만들지 않음
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}