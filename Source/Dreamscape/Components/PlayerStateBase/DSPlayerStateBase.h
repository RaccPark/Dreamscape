// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "DSPlayerStateBase.generated.h"

/**
 * 
 */
UCLASS(Abstract, Blueprintable)
class DREAMSCAPE_API UDSPlayerStateBase : public UObject
{
	GENERATED_BODY()

public:
	virtual void Initialize(class UDSPlayerFSMComponent* PlayerFSMComponent);

	virtual void Enter();
	virtual void Update(float DeltaTime);
	virtual void Exit();

	virtual void OnMove(const struct FInputActionValue& Value);
	virtual void OnRoll();
	virtual void OnRollEnd();
	virtual void OnFall();
	virtual void OnLand();
	virtual void OnHit();
	virtual void OnSwordAttack();

	virtual void OnSubAttackPressed();
	virtual void OnSubAttackReleased();
	virtual void OnSubAttackEnded();


	virtual void OnComboActionEnd();
	virtual void OnDeath();

	// 입력 모드가 Gameplay를 떠나 눌린 입력의 Completed가 오지 않을 때
	virtual void OnInputInterrupted();

protected:
	UPROPERTY()
	TObjectPtr<class UDSPlayerFSMComponent> OwnerFSMComponent;

	UPROPERTY()
	TObjectPtr<class ADSCharacterPlayer> PlayerCharacter;

};

