// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Types/DSDamageTypes.h"
#include "DSHitFlashComponent.generated.h"

/**
 * 피격 반짝임
 * 소유자의 UDSVitalityComponent::OnDamaged를 받아 메시 위에 Overlay Material을 잠깐 덮음
 * 기존 머테리얼은 건드리지 않음
 * 반짝이는 동안에만 오버레이 붙이고 틱 킴
 *
 * 머테리얼 파라미터 이름: FlashColor(Vector), FlashAlpha(Scalar)
 */
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class DREAMSCAPE_API UDSHitFlashComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDSHitFlashComponent();

	// 처음부터 다시 재생. 반짝이는 중이면 최대 밝기로 되돌린다
	UFUNCTION(BlueprintCallable, Category = "HitFlash")
	void PlayFlash();

	// 즉시 끄고 오버레이를 뗀다
	UFUNCTION(BlueprintCallable, Category = "HitFlash")
	void StopFlash();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	// 반투명, Unlit 오버레이 머테리얼 (M_HitFlash)
	UPROPERTY(EditAnywhere, Category = "HitFlash")
	TObjectPtr<class UMaterialInterface> FlashMaterial;

	UPROPERTY(EditAnywhere, Category = "HitFlash")
	FLinearColor FlashColor;

	// 반짝임 전체 길이
	UPROPERTY(EditAnywhere, Category = "HitFlash", meta = (ClampMin = "0.01"))
	float Duration;

	// 시작 순간의 불투명도
	UPROPERTY(EditAnywhere, Category = "HitFlash", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MaxOpacity;

	// 끄면 Duration 동안 MaxOpacity를 유지하다가 한 번에 꺼짐
	// 켜면 FadeCurve(없으면 선형)로 서서히 사라짐
	UPROPERTY(EditAnywhere, Category = "HitFlash")
	bool bFadeOut;

	// X = 정규화 시간(0~1), Y = 강도(0~1)
	// 비우면 선형으로 1 to 0
	UPROPERTY(EditAnywhere, Category = "HitFlash", meta = (EditCondition = "bFadeOut"))
	TObjectPtr<class UCurveFloat> FadeCurve;

	// 붙어 있는 액터(무기 등)의 메시도 함께 반짝일지
	UPROPERTY(EditAnywhere, Category = "HitFlash")
	bool bIncludeAttachedActors;

private:
	UFUNCTION()
	void HandleDamaged(const FDSDamageInfo& DamageInfo);

	void ApplyOverlay();
	void RemoveOverlay();
	void CollectMeshes(const AActor* Actor, TArray<class UMeshComponent*>& OutMeshes) const;
	void SetFlashAlpha(float Alpha);

	UPROPERTY()
	TObjectPtr<class UMaterialInstanceDynamic> FlashMID;

	struct FFlashTarget
	{
		TWeakObjectPtr<class UMeshComponent> Mesh;
		// 반짝임 전에 붙어 있던 오버레이
		// 끝나면 되돌림
		TWeakObjectPtr<class UMaterialInterface> PreviousOverlay;
	};

	TArray<FFlashTarget> ActiveTargets;

	float ElapsedTime;
	bool bFlashing;
		
};
