// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Character/Enemy/DSEnemyCharacterBase.h"
#include "Components/DSHitboxComponent.h"
#include "DSBossCharacterBase.generated.h"

/**
 * 
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnBossLandingFinished);

UCLASS()
class DREAMSCAPE_API ADSBossCharacterBase : public ADSEnemyCharacterBase
{
	GENERATED_BODY()

public:
	ADSBossCharacterBase();

	virtual void ApplyDamage(const FDSDamageInfo& DamageInfo) override;

	FOnBossLandingFinished OnBossLandingFinishedDelegate;

	class UDSHitboxComponent* GetHitboxComponent() const { return HitboxComponent; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hitbox")
	TObjectPtr<class UDSHitboxComponent> HitboxComponent;
};
