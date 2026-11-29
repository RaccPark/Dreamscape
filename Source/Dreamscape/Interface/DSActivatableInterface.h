// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "DSActivatableInterface.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UDSActivatableInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class DREAMSCAPE_API IDSActivatableInterface
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
	virtual void Activate() = 0;

	// 리셋 시 레벨 시작 상태로 즉시 되돌림 (숨긴 방에서도 동작하도록 연출 없이)
	virtual void ResetActivation() {}

	// 저장된 진행을 되살릴 때: 연출 없이 발동된 상태로 바로 맞춤
	// 기본은 Activate()와 같음
	virtual void ActivateImmediate() { Activate(); }
};
