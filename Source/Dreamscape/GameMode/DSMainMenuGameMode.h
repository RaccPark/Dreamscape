// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "DSMainMenuGameMode.generated.h"

/**
 *	메인 메뉴 게임 모드
 */
UCLASS()
class DREAMSCAPE_API ADSMainMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()
	
public:
	ADSMainMenuGameMode();

protected:
	// 메뉴에서는 플레이어를 시작시키지 않으므로
	// RestartPlayer 자체를 건너뛰므로 PlayerStart가 없어도 경고가 나지 않는다
	virtual bool PlayerCanRestart_Implementation(APlayerController* Player) override;
};
