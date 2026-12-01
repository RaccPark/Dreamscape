// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/Inventory/DSItemData.h"
#include "Types/DSWeaponTrailTypes.h"
#include "../DSSwordWeaponBase.h"
#include "Types/DSCameraShakeTypes.h"
#include "Types/DSHitStopTypes.h"
#include "DSWeaponItemData.generated.h"

/**
 * 기본 공격 무기 한 종의 데이터.
 * 기획서 "공격 시스템"의 무기 공통 스탯 5개(콤보 수 · 공격 속도 · 공격력 배수 · 회복 시간 · 사거리)를 전부 담는다.
 * 콤보 수는 ComboActionData->MaxComboCount가 맡는다.
 *
 * 실제 피해·배속·사거리는 UDSPlayerCombatComponent가 여기 값에 플레이어 스탯을 곱해 계산한다.
 */
UCLASS()
class DREAMSCAPE_API UDSWeaponItemData : public UDSItemData
{
	GENERATED_BODY()

public:
	UDSWeaponItemData();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Data")
	TSubclassOf<class ADSSwordWeaponBase> SwordWeaponClass;

	// 공격력 배수
	// 플레이어 최종 피해 = 플레이어 공격력 * 해당 값
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Data", Meta = (ClampMin = "0.0"))
	float DamageMultiplier;

	// 스탯 없이 무기 단독으로 내는 절대 피해
	// 적 캐릭터(보스)가 이 무기를 들고 ADSSwordWeaponBase의 소켓 트레이스로 때릴 때만 사용
	// 플레이어 경로는 이 값을 읽지 않는다
	// 추후 적 전용 데이터로 분리 예정.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Data|Enemy", Meta = (ClampMin = "0.0"))
	float DamageAmount;

	// 공격 속도 = 애니메이션 배속
	// 플레이어의 공격 속도 배수가 여기에 다시 곱해진다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Data", Meta = (ClampMin = "0.01"))
	float AttackRate;

	// 공격 후 다음 행동까지의 회복 시간
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Data", Meta = (ClampMin = "0.0"))
	float RecoveryTime;

	// 사거리
	// **미구현** - 판정이 무기 소켓 트레이스라 사거리를 어떻게 반영할지 추후 결정
	// 참조 없음
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Data", Meta = (ClampMin = "0.0"))
	float AttackRange;

	// 공격 시작 시 전방으로 미는 힘
	// 0이면 런치 없음
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Data", Meta = (ClampMin = "0.0"))
	float LungeImpulse;

	// 이 무기를 휘두르는 플레이어 몽타주
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Data")
	TObjectPtr<class UAnimMontage> AttackMontage;

	// 콤보 수, 섹션 이름, 선입력 유효 프레임
	// MaxComboCount는 휘두르는 횟수
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Data")
	TObjectPtr<class UDSCharacterComboActionData> ComboActionData;

	// 휘두를 때 칼날 트레일
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Data|Trail")
	FDSWeaponTrailSettings Trail;

	// 기본 공격이 대상에 받아들여졌을 때 카메라 흔들림
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Data|Feedback")
	FDSCameraShakeSettings HitShake;

	// 기본 공격이 대상에 받아들여졌을 때 히트 스톱
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Data|Feedback")
	FDSHitStopSettings HitStop;

	virtual void UseItem(class ACharacter* Character) override;
};
