// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/PlayerStateBase/DSPlayerStateBase.h"
#include "DSPlayerState_Hit.generated.h"

/**
 * 
 */
UCLASS()
class DREAMSCAPE_API UDSPlayerState_Hit : public UDSPlayerStateBase
{
	GENERATED_BODY()
	
public:
	virtual void Enter() override;
	virtual void Update(float DeltaTime) override;
	virtual void Exit() override;

	virtual void OnHit() override;

protected:
	// HitEnd 노티파이를 못 받고 몽타주가 끝났을 때의 안전망
	void HandleHitMontageEnded(class UAnimMontage* Montage, bool bInterrupted);
};
