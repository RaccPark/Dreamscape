// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/Enemy/DSBossCharacterBase.h"

ADSBossCharacterBase::ADSBossCharacterBase()
{
	HitboxComponent = CreateDefaultSubobject<UDSHitboxComponent>(TEXT("HitboxComponent"));
}

bool ADSBossCharacterBase::ApplyDamage(const FDSDamageInfo& DamageInfo)
{
	// 보스는 넉백되지 않음
	// 세기를 0으로 지우면 베이스의 HasKnockback()이 false가 되어 LaunchCharacter를 스킵
	FDSDamageInfo NoKnockbackInfo = DamageInfo;
	NoKnockbackInfo.KnockbackStrength = 0.0f;

	return Super::ApplyDamage(NoKnockbackInfo);
}
