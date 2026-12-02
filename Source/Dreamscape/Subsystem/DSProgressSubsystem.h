// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Types/DSPlayerStatTypes.h"
#include "Components/Inventory/DSInventorySlot.h"
#include "DSProgressSubsystem.generated.h"

// 플레이어의 스탯, 체력, 스테미나 유지 목적의 구조체
USTRUCT()
struct FDSCarriedPlayerState
{
	GENERATED_BODY()

	UPROPERTY()
	FDSPlayerStatsSnapshot Stats;

	UPROPERTY()
	float CurrentHealth = 0.f;

	UPROPERTY()
	float CurrentStamina = 0.f;

	UPROPERTY()
	FDSInventorySnapshot Inventory;

	// 인벤토리가 없는 플레이어에게서 캡처한 경우 빈 인벤토리로 덮지 않게
	UPROPERTY()
	bool bHasInventory = false;
};

USTRUCT()
struct FDSStageCrystalProgress
{
	GENERATED_BODY()

	UPROPERTY()
	TSet<FString> DestroyedCrystalIds;
};

/**
 *  메인 레벨 전환 간 유지되는 플레이어 상태
 *  현재는 플레이어의 스탯, 체력, 스테미나를 유지한다
 */
UCLASS()
class DREAMSCAPE_API UDSProgressSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	UDSProgressSubsystem();

	// 레벨 전환 직전에 호출
	// 다음 레벨의 게임모드가 사용
	void StorePlayerState(const FDSCarriedPlayerState& State);
	bool ConsumePlayerState(FDSCarriedPlayerState& OutState);

	// 다음 레벨에서 고를 PlayerStart의 태그
	void SetPendingEntryTag(FName Tag) { PendingEntryTag = Tag; };
	FName GetPendingEntryTag() const { return PendingEntryTag; };

	void SetArrivalFadePending() { bArrivalFadePending = true; };
	bool ConsumeArrivalFade();

	// 새 게임 시작 시 (메인 메뉴 Start) 모든 진행 상태를 지운다
	// 도착 페이드 플래그·입구 태그도 지우므로 그 설정보다 먼저 호출할 것
	void ResetProgress();

	// 레벨에 배치된 액터의 ID
	// 레벨 + 액터 이름
	static FString MakePersistentId(const AActor* Actor);

	// 크리스탈
	bool IsCrystalDestroyed(FName StageId, const FString& CrystalId) const;
	void MarkCrystalDestroyed(FName StageId, const FString& CrystalId);
	int32 GetDestroyedCrystalCount(FName StageId) const;

	// 보스
	// 처치 상태는 유지
	bool IsBossDefeated(const FString& EncounterId) const;
	void MarkBossDefeated(const FString& EncounterId);

	// 튜토리얼
	// 새 게임마다 1회
	bool IsTutorialCompleted() const { return bTutorialCompleted; }
	void MarkTutorialCompleted() { bTutorialCompleted = true; }

private:
	UPROPERTY()
	FDSCarriedPlayerState CarriedPlayerState;

	UPROPERTY()
	TMap<FName, FDSStageCrystalProgress> CrystalProgress;

	UPROPERTY()
	TSet<FString> DefeatedBossIds;

	bool bHasCarriedPlayerState;
	FName PendingEntryTag;
	bool bArrivalFadePending;

	bool bTutorialCompleted = false;
};
