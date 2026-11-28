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

protected:
	// 사망 후 페이드 아웃 시작까지
	UPROPERTY(EditAnywhere, Category = "Respawn")
	float RespawnDelay;

	UPROPERTY(EditAnywhere, Category = "Respawn")
	float RespawnFadeOutTime;

	UPROPERTY(EditAnywhere, Category = "Respawn")
	float RespawnFadeInTime;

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
};
