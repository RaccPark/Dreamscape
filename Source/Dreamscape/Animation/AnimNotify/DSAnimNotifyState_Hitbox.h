// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "Types/DSHitShapeTypes.h"
#include "DSAnimNotifyState_Hitbox.generated.h"

/**
 * 보스 공격 범위 하나
 * 구간 시작 = 경고, WarningTime 뒤 = 판정, 구간 끝 = 사라짐
 *
 * 범위 데이터만 든다. 이 객체는 몽타주에 놓인 노티파이 하나당 하나라,
 * 그 몽타주를 재생하는 모든 액터가 공유한다 -> 멤버에 런타임 상태를 두면 안 된다
 * 런타임 상태는 소유 액터의 UDSHitboxComponent에 있다
 */
UCLASS(meta = (DisplayName = "DS Hitbox"))
class DREAMSCAPE_API UDSAnimNotifyState_Hitbox : public UAnimNotifyState
{
	GENERATED_BODY()
	
public:
	UDSAnimNotifyState_Hitbox();

	virtual FString GetNotifyName_Implementation() const override;

	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

#if WITH_EDITOR
	// 몽타주 에디터 뷰포트에 범위를 그린다 (뷰포트 Show -> Show Notification이 켜져 있을 때)
	virtual void DrawInEditor(FPrimitiveDrawInterface* PDI, USkeletalMeshComponent* MeshComp, const UAnimSequenceBase* Animation, const FAnimNotifyEvent& NotifyEvent) const override;
#endif

protected:
	UPROPERTY(EditAnywhere, Category = "Hitbox")
	FDSHitShape Shape;

	// 구간 시작부터 판정 시작까지 (애니메이션 시간, 초)
	// 0이면 경고 없이 바로 판정
	UPROPERTY(EditAnywhere, Category = "Hitbox", meta = (ClampMin = "0.0"))
	float WarningTime;

	// 이 범위만 보스 기본 색 대신 이 색을 쓰는지 여부 (강공격 강조 등)
	UPROPERTY(EditAnywhere, Category = "Hitbox")
	FDSHitboxColorOverride ColorOverride;

	class UDSHitboxComponent* FindHitboxComponent(USkeletalMeshComponent* MeshComp) const;
};
