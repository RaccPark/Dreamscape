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

	// 로딩 히치가 페이드 시간을 먹지 않도록, 이 시간(초)보다 짧은 프레임이
	// ArrivalStableFrameCount번 연속으로 나온 뒤 페이드 인 시작
	UPROPERTY(EditAnywhere, Category = "LevelTransition")
	float ArrivalStableFrameTime;

	UPROPERTY(EditAnywhere, Category = "LevelTransition")
	int32 ArrivalStableFrameCount;

	// 계속 끊겨도 이 실제 시간(초)이 지나면 그냥 시작
	UPROPERTY(EditAnywhere, Category = "LevelTransition")
	float ArrivalFadeMaxWait;


private:
	void FinishArrival();
	void WaitStableFramesForFadeIn();

	TWeakObjectPtr<class ADSCharacterPlayer> ArrivingPlayer;
	bool bArrivalFade;

	int32 ArrivalStableFrames;
	float ArrivalFadeWaitTime;


};
