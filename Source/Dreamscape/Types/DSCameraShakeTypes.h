// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraShakeBase.h"
#include "DSCameraShakeTypes.generated.h"

/**
 * 카메라 흔들림 한 종류의 설정
 * 정도, 시간은 쉐이크 에셋에, 여기서는 켜고 끄기와 배율만
 *
 * 쉐이크 에셋은 위치(Y/Z)만 흔들고 회전, FOV 진폭은 0으로
 */
USTRUCT(BlueprintType)
struct FDSCameraShakeSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CameraShake")
	bool bEnabled = true;

	// 비어 있으면 흔들지 안ㅇㅎ음
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CameraShake", meta = (EditCondition = "bEnabled"))
	TSubclassOf<UCameraShakeBase> ShakeClass;

	// 에셋 진폭에 곱
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CameraShake", meta = (EditCondition = "bEnabled", ClampMin = "0.0"))
	float Scale = 1.0f;
};
