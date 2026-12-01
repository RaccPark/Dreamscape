// Fill out your copyright notice in the Description page of Project Settings.


#include "Components/DSPlayerSubAbilityComponent.h"
#include "Character/DSCharacterPlayer.h"
#include "Character/Data/DSSubAbilityData.h"
#include "Components/DSPlayerStatsComponent.h"
#include "Components/DSPlayerVitalityComponent.h"
#include "Components/DSPlayerCombatComponent.h"
#include "Components/DSScreenEffectComponent.h"

#include "Components/CapsuleComponent.h"

#include "Weapon/DSSubAbilityProjectile.h"

#include "Engine/World.h"
#include "TimerManager.h"

// Sets default values for this component's properties
UDSPlayerSubAbilityComponent::UDSPlayerSubAbilityComponent()
{
	// 충전 및 회복은 타이머로 관리
	PrimaryComponentTick.bCanEverTick = false;

	SubAbilitySlots.SetNum(SubAbilitySlotCount);
	SelectedSlotIndex = 0;

	ArrowAbilityXOffset = 50.f;

	bIsCharging = false;
	bIsChargingComplete = false;
	bIsRecovering = false;
}


// Called when the game starts
void UDSPlayerSubAbilityComponent::BeginPlay()
{
	Super::BeginPlay();

	OwnerCharacter = Cast<ADSCharacterPlayer>(GetOwner());
	if (OwnerCharacter)
	{
		PlayerStatsComponent = OwnerCharacter->GetStatsComponent();
		PlayerVitalityComponent = OwnerCharacter->GetVitalityComponent();
	}
	
}


bool UDSPlayerSubAbilityComponent::SelectSlot(int32 SlotIndex)
{
	if (SlotIndex < 0 || SlotIndex >= SubAbilitySlotCount)
	{
		UE_LOG(LogTemp, Warning, TEXT("[UDSPlayerSubAbilityComponent] Invalid slot index: %d"), SlotIndex);
		return false;
	}

	if (SlotIndex == SelectedSlotIndex)
	{
		UE_LOG(LogTemp, Warning, TEXT("[UDSPlayerSubAbilityComponent] Slot index %d is already selected"), SlotIndex);
		return true;
	}

	// 충전 중이면 취소하고 슬롯 전환
	const bool bWasCharging = bIsCharging;
	if (bWasCharging)
	{
		CancelCharge();
	}

	// 슬롯 전환
	SelectedSlotIndex = SlotIndex;

	const UDSSubAbilityData* Data = GetSelectedSubAbilityData();
	if (Data)
	{
		UE_LOG(LogTemp, Log, TEXT("[UDSPlayerSubAbilityComponent] 슬롯 %d 선택: %s"), SlotIndex + 1, *Data->GetName());
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[UDSPlayerSubAbilityComponent] 슬롯 %d 선택: 비어 있음"), SlotIndex + 1);
	}

	// 충전 중단 시 서브 공격 상태가 Idle로 돌아가도록 함
	// 충전 미완료도 같음
	if (bWasCharging)
	{
		OnSubAbilityEnded.Broadcast();
	}

	return true;
}

const UDSSubAbilityData* UDSPlayerSubAbilityComponent::GetSelectedSubAbilityData() const
{
	return SubAbilitySlots.IsValidIndex(SelectedSlotIndex) ? SubAbilitySlots[SelectedSlotIndex].Get() : nullptr;
}

int32 UDSPlayerSubAbilityComponent::GetSelectedSlotIndex() const
{
	return SelectedSlotIndex;
}

bool UDSPlayerSubAbilityComponent::CanBeginCharge() const
{
	const UDSSubAbilityData* Data = GetSelectedSubAbilityData();
	if (!Data || !PlayerVitalityComponent)
	{
		return false;
	}

	if (bIsCharging || bIsRecovering)
	{
		return false;
	}

	if (!PlayerVitalityComponent->CanConsumeStamina(Data->StaminaCost))
	{
		UE_LOG(LogTemp, Log, TEXT("[UDSPlayerSubAbilityComponent] 스테미나 부족: 필요 %.1f, 현재 %.2f"),
			Data->StaminaCost, PlayerVitalityComponent->GetCurrentStamina());
		return false;
	}

	return true;
}

void UDSPlayerSubAbilityComponent::BeginCharge()
{
	if (!GetSelectedSubAbilityData())
	{
		return;
	}

	bIsCharging = true;
	bIsChargingComplete = false;

	const float ChargeTime = GetChargeTime();
	if (ChargeTime <= 0.0f)
	{
		OnChargeComplete();
		return;
	}

	GetWorld()->GetTimerManager().SetTimer(ChargeTimerHandle, this, &UDSPlayerSubAbilityComponent::OnChargeComplete, ChargeTime, false);

	UE_LOG(LogTemp, Log, TEXT("[UDSPlayerSubAbilityComponent] 충전 시작 (%.2f초)"), ChargeTime);
}

void UDSPlayerSubAbilityComponent::Release()
{
	if (!bIsCharging)
	{
		return;
	}

	// 충전이 덜 찼으면 취소
	// 스테미나 소모하지 않음
	if (!bIsChargingComplete)
	{
		CancelCharge();
		UE_LOG(LogTemp, Log, TEXT("[UDSPlayerSubAbilityComponent] 충전 미완료 - 취소"));
		OnSubAbilityEnded.Broadcast();
		return;
	}

	const UDSSubAbilityData* Data = GetSelectedSubAbilityData();
	CancelCharge();

	// 충전 시작 때 확인 후 상태가 바뀌었을 수 있으니 소모 결과(ConsumeStamina)로 한 번 더 확인
	if (!Data || !PlayerVitalityComponent || !PlayerVitalityComponent->ConsumeStamina(Data->StaminaCost))
	{
		UE_LOG(LogTemp, Warning, TEXT("[UDSPlayerSubAbilityComponent] 발동 실패 - 데이터 없음 또는 스테미나 부족"));
		OnSubAbilityEnded.Broadcast();
		return;
	}

	ActivateSubAbility(Data);
	StartRecovery();
}

void UDSPlayerSubAbilityComponent::CancelCharge()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ChargeTimerHandle);
	}

	bIsCharging = false;
	bIsChargingComplete = false;
}

bool UDSPlayerSubAbilityComponent::IsCharging() const
{
	return bIsCharging;
}

bool UDSPlayerSubAbilityComponent::IsChargingComplete() const
{
	return bIsChargingComplete;
}

bool UDSPlayerSubAbilityComponent::IsRecovering() const
{
	return bIsRecovering;
}

void UDSPlayerSubAbilityComponent::OnChargeComplete()
{
	bIsChargingComplete = true;
	ChargeTimerHandle.Invalidate();

	UE_LOG(LogTemp, Log, TEXT("[UDSPlayerSubAbilityComponent] 충전 완료"));
}

void UDSPlayerSubAbilityComponent::ActivateSubAbility(const UDSSubAbilityData* Data)
{
	if (!Data)
	{
		return;
	}

	switch (Data->SubAbilityType)
	{
	case EDSSubAbilityType::Arrow:
		ActivateArrow(Data);
		break;

		// cone

		// explosion

		// dash

	default:
		UE_LOG(LogTemp, Warning, TEXT("[UDSPlayerSubAbilityComponent] 아직 구현되지 않은 보조 공격: %s"), *Data->GetName());
		break;
	}
}

void UDSPlayerSubAbilityComponent::ActivateArrow(const UDSSubAbilityData* Data)
{
	if (!IsValid(OwnerCharacter) || !Data->ProjectileClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("[UDSPlayerSubAbilityComponent] 화살 발동 실패: 캐릭터 또는 투사체 클래스 없음"));
		return;
	}

	// SpawnActorDeferred 크래시 방지
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// 캐릭터 정면으로 캡슐 바깥에서 생성
	const FVector Forward = OwnerCharacter->GetActorForwardVector();
	const float SpawnDistance = OwnerCharacter->GetCapsuleComponent()->GetScaledCapsuleRadius() + ArrowAbilityXOffset; // 캡슐 반지름 + 여유 거리
	const FTransform SpawnTransform(Forward.Rotation(), OwnerCharacter->GetActorLocation() + Forward * SpawnDistance);

	ADSSubAbilityProjectile* Projectile = World->SpawnActorDeferred<ADSSubAbilityProjectile>(Data->ProjectileClass, SpawnTransform, OwnerCharacter, OwnerCharacter, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Projectile)
	{
		UE_LOG(LogTemp, Warning, TEXT("[UDSPlayerSubAbilityComponent] 화살 발동 실패: 투사체 생성 실패"));
		return;
	}

	Projectile->InitializeProjectile(Data->ProjectileSpeed);
	Projectile->OnSubAbilityProjectileHit.AddUObject(this, &UDSPlayerSubAbilityComponent::HandleArrowHit, Data);
	Projectile->FinishSpawning(SpawnTransform);

	// 실제로 쏜 경우에만
	if (UDSScreenEffectComponent* ScreenEffect = GetScreenEffect())
	{
		ScreenEffect->PlayCameraShake(Data->FireShake);
	}

	UE_LOG(LogTemp, Warning, TEXT("[UDSPlayerSubAbilityComponent] 화살 발동: %s"), *Data->GetName());
}

void UDSPlayerSubAbilityComponent::HandleArrowHit(AActor* HitActor, const FVector& Direction, const UDSSubAbilityData* Data)
{
	if (!Data || !IsValid(OwnerCharacter))
	{
		return;
	}

	// 받아들여지면 히트
	// 벽, 바닥, 무적 대상 등은 미스
	// 수명이 다해 사라지면 이 이벤트가 오지 않으므로 흔들지 않음
	bool bAccepted = false;

	if (IsValid(HitActor))
	{
		// 피해는 CombatComponent에서 처리하도록 함
		if (UDSPlayerCombatComponent* CombatComp = OwnerCharacter->GetCombatComponent())
		{
			bAccepted = CombatComp->ApplySubAbilityDamage(HitActor, Data, Direction);
		}
	}

	UDSScreenEffectComponent* ScreenEffect = GetScreenEffect();
	if (!ScreenEffect)
	{
		return;
	}

	ScreenEffect->PlayCameraShake(bAccepted ? Data->HitShake : Data->MissShake);

	// 히트스톱은 받아들여졌을 때만 (기본 꺼짐, DA에서 켬)
	if (bAccepted)
	{
		ScreenEffect->PlayHitStop(Data->HitStop);
	}
}

UDSScreenEffectComponent* UDSPlayerSubAbilityComponent::GetScreenEffect() const
{
	return IsValid(OwnerCharacter) ? OwnerCharacter->GetScreenEffectComponent() : nullptr;
}

void UDSPlayerSubAbilityComponent::StartRecovery()
{
	bIsRecovering = true;

	const float RecoveryTime = GetRecoveryTime();
	if (RecoveryTime <= 0.0f)
	{
		OnRecoveryComplete();
		return;
	}

	GetWorld()->GetTimerManager().SetTimer(RecoveryTimerHandle, this, &UDSPlayerSubAbilityComponent::OnRecoveryComplete, RecoveryTime, false);
}

void UDSPlayerSubAbilityComponent::OnRecoveryComplete()
{
	bIsRecovering = false;
	RecoveryTimerHandle.Invalidate();

	OnSubAbilityEnded.Broadcast();
}

float UDSPlayerSubAbilityComponent::GetChargeTime() const
{
	const UDSSubAbilityData* Data = GetSelectedSubAbilityData();
	if (!Data || !PlayerStatsComponent)
	{
		return Data ? Data->ChargeTime : 0.0f;
	}

	// 배수가 0 이하인 경우는 Stats getter가 1.0으로 막는다
	return Data->ChargeTime / PlayerStatsComponent->GetSubAttackChargeRateMultiplier();
}

float UDSPlayerSubAbilityComponent::GetRecoveryTime() const
{
	return PlayerStatsComponent ? PlayerStatsComponent->GetSubAttackRecoveryTime() : 0.0f;
}



