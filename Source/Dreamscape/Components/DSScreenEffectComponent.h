// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Types/DSCameraShakeTypes.h"
#include "Types/DSHitStopTypes.h"
#include "Types/DSDamageTypes.h"
#include "DSScreenEffectComponent.generated.h"

/**
 * 플레이어 화면 연출
 * 카메라 쉐이크, 히트스톱, 비네팅
 * 공격, 피격 쪽은 이 컴포넌트만 호출
 * 카메라 매니저 접근과 전역 배율은 여기서
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class DREAMSCAPE_API UDSScreenEffectComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDSScreenEffectComponent();

	// 꺼져 있거나 에셋이 비어 있으면 아무것도 하지 않음
	void PlayCameraShake(const FDSCameraShakeSettings& Settings);

	// DSShake 콘솔 명령. 모든 흔들림에 곱해짐 (0 = 끔)
	// static -> 에디터 세션 동안 유지
	static void SetGlobalShakeScale(float InScale) { GlobalShakeScale = FMath::Max(0.0f, InScale); }
	static float GetGlobalShakeScale() { return GlobalShakeScale; }

	// 꺼져 있으면 아무것도 하지 않음
	void PlayHitStop(const FDSHitStopSettings& Settings);

	// DSHitStop 콘솔 명령
	// 끄면 진행 중인 정지도 즉시 해제
	static void SetHitStopEnabled(bool bEnabled) { bHitStopEnabled = bEnabled; }
	static bool IsHitStopEnabled() { return bHitStopEnabled; }

	// 피격 비네팅을 피크부터 다시 재생
	UFUNCTION(BlueprintCallable, Category = "ScreenEffect")
	void PlayVignette();

	// 비네팅을 즉시 끔 (리스폰 등)
	UFUNCTION(BlueprintCallable, Category = "ScreenEffect")
	void ClearVignette();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;

	// 플레이어 피격 시 흔들림
	UPROPERTY(EditAnywhere, Category = "ScreenEffect|PlayerHit")
	FDSCameraShakeSettings PlayerHitShake;

	// 플레이어 피격 시 히트스톱 (기본 켬, 0.1초)
	UPROPERTY(EditAnywhere, Category = "ScreenEffect|PlayerHit")
	FDSHitStopSettings PlayerHitStop;

	// 포스트프로세스 머테리얼
	UPROPERTY(EditAnywhere, Category = "ScreenEffect|Vignette")
	TObjectPtr<class UMaterialInterface> VignetteMaterial;

	UPROPERTY(EditAnywhere, Category = "ScreenEffect|Vignette")
	FLinearColor VignetteColor;

	// 피격 순간의 강도 (0~1)
	UPROPERTY(EditAnywhere, Category = "ScreenEffect|Vignette", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float VignettePeakIntensity;

	// 피크에서 0까지 걸리는 시간 (실제 시간, 초)
	UPROPERTY(EditAnywhere, Category = "ScreenEffect|Vignette", meta = (ClampMin = "0.01"))
	float VignetteDuration;

	// 화면 중심에서 어두워지기 시작하는 거리 (화면 높이 기준, 0.5 = 위아래 가장자리)
	UPROPERTY(EditAnywhere, Category = "ScreenEffect|Vignette", meta = (ClampMin = "0.0"))
	float VignetteRadius;

	// 어두워지는 구간의 폭
	UPROPERTY(EditAnywhere, Category = "ScreenEffect|Vignette", meta = (ClampMin = "0.01"))
	float VignetteSoftness;

	

private:
	class APlayerCameraManager* GetCameraManager() const;

	static float GlobalShakeScale;

	static bool bHitStopEnabled;

	UFUNCTION()
	void HandleOwnerDamaged(const FDSDamageInfo& DamageInfo);

	void SetVignetteIntensity(float Intensity);

	UPROPERTY()
	TObjectPtr<class UMaterialInstanceDynamic> VignetteMID;

	UPROPERTY()
	TObjectPtr<class UCameraComponent> CachedCamera;

	// 카메라 WeightedBlendables 안에서 VignetteMID의 위치
	int32 VignetteBlendableIndex = INDEX_NONE;

	float VignetteElapsed = 0.0f;
};
