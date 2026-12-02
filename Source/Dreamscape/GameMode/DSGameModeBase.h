// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "DSGameModeBase.generated.h"

/**
 * 
 */
UCLASS()
class DREAMSCAPE_API ADSGameModeBase : public AGameModeBase
{
	GENERATED_BODY()
	
public:
	ADSGameModeBase();
	
	// 플레이어가 죽으면 캐릭터가 호출
	void HandlePlayerDeath(class ADSCharacterPlayer* Player);

	bool ShouldRunTutorial() const { return bRunTutorial; }

protected:
	// 사망 후 페이드 아웃 시작까지
	UPROPERTY(EditAnywhere, Category = "Respawn")
	float RespawnDelay;

	UPROPERTY(EditAnywhere, Category = "Respawn")
	float RespawnFadeOutTime;

	UPROPERTY(EditAnywhere, Category = "Respawn")
	float RespawnFadeInTime;

	// 이 레벨에서 튜토리얼을 진행할지. 튜토리얼 레벨의 GameMode BP에서만 켠다
	UPROPERTY(EditAnywhere, Category = "Tutorial")
	bool bRunTutorial;

private:
	void BeginRespawnFade();
	void ExecuteRespawn();
	void FinishRespawn();

	// 체크포인트가 있으면 그 지점, 없으면 PlayerStart와 그 위치의 방
	// OutRoom은 방 볼륨 밖이면 null
	bool ResolveRespawnPoint(FTransform& OutTransform, ULevelStreaming*& OutRoom) const;

	TWeakObjectPtr<class ADSCharacterPlayer> RespawningPlayer;
	FTransform PendingRespawnTransform;
	FTimerHandle RespawnTimerHandle;
	bool bRespawnInProgress;

// ===
// 레벨 전환 관련
// ===
public:
	// 레벨 전환 시
	void HandlePlayerArrived(class ADSCharacterPlayer* Player);

	// 언리얼에서 플레이어가 스폰될 위치를 결정하기 위해 AGameModeBase의 FindPlayerStart 함수를 오버라이드
	virtual AActor* FindPlayerStart_Implementation(AController* Player, const FString& IncomingName) override;

protected:
	UPROPERTY(EditAnywhere, Category = "LevelTransition")
	float ArrivalFadeInTime;

private:
	void FinishArrival();

	TWeakObjectPtr<class ADSCharacterPlayer> ArrivingPlayer;
	bool bArrivalFade;

	// 학교 전시 준비하다가 그냥 너무 현타온다
	// 차피 다 AI라고 지적할게 뻔한데 수작업으로 시간 지체할 바에
	// 내가 구조짜고 AI한테 확인하면서 만드는게 훨 빠르지
	// 뭐만하면 이거 AI로 만들었죠, 이거 어떻게 하는지 알아요? -> 이거 신경쓰느라 시간날림;;
	// 그리고 애초에 공지를 일주일 전에 빌드뽑아오라고 하는게 말이됨?
};
