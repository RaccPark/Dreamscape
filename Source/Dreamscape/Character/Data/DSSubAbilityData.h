// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Types/DSSubAbilityTypes.h"
#include "Types/DSCameraShakeTypes.h"
#include "Types/DSHitStopTypes.h"
#include "DSSubAbilityData.generated.h"

/**
 * 
 */
UCLASS()
class DREAMSCAPE_API UDSSubAbilityData : public UPrimaryDataAsset
{
	GENERATED_BODY()
public:
	UDSSubAbilityData();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SubAbility")
	EDSSubAbilityType SubAbilityType;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SubAbility", Meta = (ClampMin = "0.0"))
	float DamageMultiplier;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SubAbility", Meta = (ClampMin = "0.0"))
	float StaminaCost;

	// 서브 능력 사용에 필요한 충전 타임
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SubAbility", Meta = (ClampMin = "0.0"))
	float ChargeTime;

	// 투사체를 사용하는 서브 능력에 대한 속성
	// 투사체 이동 속도
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SubAbility|Projectile", Meta = (ClampMin = "0.0"))
	float ProjectileSpeed;
	
	// 생성할 투사체
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SubAbility|Projectile")
	TSubclassOf<class ADSSubAbilityProjectile> ProjectileClass;

	// 발동 순간 항상 (약하게)
	// 각 보조 공격 타입이 발동에 성공한 지점에서 재생
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SubAbility|Feedback")
	FDSCameraShakeSettings FireShake;

	// 대상이 공격을 받아들였을 때 (강하게)
	// 적, 꿈의 수정
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SubAbility|Feedback")
	FDSCameraShakeSettings HitShake;

	// 받아들여지지 않은 충돌
	// 벽, 바닥, 무적 대상, 시체
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SubAbility|Feedback")
	FDSCameraShakeSettings MissShake;

	// 대상이 공격을 받아들였을 때 히트스톱
	// 기본 꺼짐
	// 원거리에서 쏠 때마다 멈추면 흐름이 끊기기 쉬움
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SubAbility|Feedback")
	FDSHitStopSettings HitStop;

protected:

};
