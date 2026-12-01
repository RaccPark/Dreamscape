// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "DSAnimNotifyState_WeaponTrail.generated.h"

/**
 * 플레이어 무기 트레일 구간
 * 판정(DS Attack)과 따로 놓아 보이는 구간을 판정 구간과 다르게 맞출 수 있음
 * 트레일 모양과 색은 노티파이가 아니라 무기 데이터(UDSWeaponItemData::Trail)에 존재
 * -> 검마다 다르기 때문
 * 노티파이 객체는 몽타주를 재생하는 모든 액터가 공유하므로 멤버에 런타임 상태를 두지 않음
 */
UCLASS(meta = (DisplayName = "DS Weapon Trail"))
class DREAMSCAPE_API UDSAnimNotifyState_WeaponTrail : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	UDSAnimNotifyState_WeaponTrail();

	virtual FString GetNotifyName_Implementation() const override;

	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

protected:
	class UDSPlayerCombatComponent* FindCombatComponent(USkeletalMeshComponent* MeshComp) const;
};
