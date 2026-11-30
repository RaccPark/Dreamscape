// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Types/DSHitShapeTypes.h"
#include "DSHitboxComponent.generated.h"

/**
 * 보스 공격 범위 판정
 * UDSAnimNotifyState_Hitbox가 구간 시작/틱/끝을 넘기면 창(범위 하나)을 열고, 판정하고, 닫는다
 * 노티파이는 모양 데이터만 들고, 창의 런타임 상태(월드 위치, 맞힘 여부)는 전부 여기에 있다
 * 플레이어만 맞는다. 맞는 기준은 플레이어 발 위치
 */
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class DREAMSCAPE_API UDSHitboxComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UDSHitboxComponent();

	// 보스가 BeginPlay에서 넣는다. 당분간 UDSWeaponItemData::DamageAmount
	void SetBaseDamage(float InBaseDamage) { BaseDamage = InBaseDamage; }

	// 노티파이 구간 시작. 이 순간의 기준점으로 범위 위치를 고정
	void OpenWindow(int32 WindowId, const FDSHitShape& Shape, float WarningTime, const FDSHitboxColorOverride& ColorOverride);

	// 노티파이 틱
	// ElapsedTime = 구간 시작부터 흐른 애니메이션 시간(초)
	void TickWindow(int32 WindowId, float ElapsedTime);

	// 노티파이 구간 끝
	void CloseWindow(int32 WindowId);

	// 열린 창 전부 닫기
	void CloseAllWindows();

	// 끄면 열린 창을 모두 닫고 새 창도 열지 않는다 (보스 사망)
	void SetHitboxEnabled(bool bEnabled);

	bool IsHitboxEnabled() const { return bHitboxEnabled; }

	// DSHitbox 콘솔 명령
	// 모든 보스에 한 번에 적용
	static void SetDrawDebug(bool bEnabled) { bDrawDebug = bEnabled; }

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 바닥 공격 경고 데칼 머테리얼
	UPROPERTY(EditAnywhere, Category = "Hitbox|Warning")
	TObjectPtr<class UMaterialInterface> WarningDecalMaterial;

	// 기본 경고 색
	UPROPERTY(EditAnywhere, Category = "Hitbox|Warning")
	FLinearColor DefaultWarningColor;

	// 기본 판정 색
	UPROPERTY(EditAnywhere, Category = "Hitbox|Warning")
	FLinearColor DefaultActiveColor;

	// 데칼 투영 깊이의 절반
	// 바닥 높이가 달라도 닿을 수 있도록 하기 위함
	UPROPERTY(EditAnywhere, Category = "Hitbox|Warning", meta = (ClampMin = "1.0"))
	float WarningDecalHalfDepth;

private:
	struct FHitboxWindow
	{
		// 노티파이 인스턴스 ID
		// Begin/Tick/End가 같은 값을 줌
		int32 Id = INDEX_NONE;
		FDSHitShape Shape;
		FTransform WorldTransform;
		float WarningTime = 0.0f;
		bool bHasHit = false;
		// 판정 색으로 바꿨는지 확인
		bool bJudging = false;

		FLinearColor WarningColor;
		FLinearColor ActiveColor;

		// 창이 열려 있는 동안만 경고 데칼이 살 수 있도록
		TWeakObjectPtr<class UDecalComponent> Decal;
		TWeakObjectPtr<class UMaterialInstanceDynamic> DecalMaterial;
	};

	FHitboxWindow* FindWindow(int32 WindowId);


	FTransform GetBasisTransform(const FDSHitShape& Shape) const;

	// AI의 블랙보드 TargetActor
	// 없을 시 플레이어 반환
	AActor* FindAttackTarget() const;

	// 판정 구간에서 호출
	// 플레이어 발 위치가 범위 안이면 피해
	void TryHitPlayer(FHitboxWindow& Window);

	// 경고 데칼
	void CreateWarningDecal(FHitboxWindow& Window);
	void UpdateWarningDecal(FHitboxWindow& Window);
	void SetWarningDecalColor(FHitboxWindow& Window, const FLinearColor& Color);
	void DestroyWarningDecal(FHitboxWindow& Window);

	UPROPERTY(VisibleAnywhere, Category = "Hitbox")
	float BaseDamage;

	UPROPERTY(VisibleAnywhere, Category = "Hitbox")
	bool bHitboxEnabled;

	TArray<FHitboxWindow> ActiveWindows;

	static bool bDrawDebug;
};
