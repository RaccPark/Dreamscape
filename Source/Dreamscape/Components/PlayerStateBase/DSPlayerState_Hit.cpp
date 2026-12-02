// Fill out your copyright notice in the Description page of Project Settings.


#include "Components/PlayerStateBase/DSPlayerState_Hit.h"
#include "Character/DSCharacterPlayer.h"
#include "Components/DSPlayerVitalityComponent.h"
#include "Components/DSPlayerFSMComponent.h"
#include "Animation/AnimInstance.h"

void UDSPlayerState_Hit::Enter()
{
	if (!PlayerCharacter || !OwnerFSMComponent)
	{
		return;
	}

	// 경직 중에는 연속 피격을 받지 않는다.
	if (UDSVitalityComponent* VitalityComponent = PlayerCharacter->GetVitalityComponent())
	{
		VitalityComponent->SetInvincible(true);
	}

	UAnimMontage* Montage = PlayerCharacter->PlayHitMontage();
	if (!Montage)
	{
		// 몽타주가 없으면 HitEnd 노티파이도 오지 않는다 -> 바로 복귀
		OwnerFSMComponent->ChangeState(EPlayerStateType::EPS_Idle);
		return;
	}

	FOnMontageEnded EndDelegate;
	EndDelegate.BindUObject(this, &UDSPlayerState_Hit::HandleHitMontageEnded);
	PlayerCharacter->GetMesh()->GetAnimInstance()->Montage_SetEndDelegate(EndDelegate, Montage);
}

void UDSPlayerState_Hit::Update(float DeltaTime)
{
}

void UDSPlayerState_Hit::Exit()
{
	if (!PlayerCharacter)
	{
		return;
	}

	if (UDSVitalityComponent* VitalityComponent = PlayerCharacter->GetVitalityComponent())
	{
		VitalityComponent->SetInvincible(false);
	}
}

void UDSPlayerState_Hit::OnHit()
{
	UE_LOG(LogTemp, Warning, TEXT("이미 맞고 있습니다!"));
}

void UDSPlayerState_Hit::HandleHitMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	// 노티파이가 이미 Idle로 보냈거나 사망 등으로 넘어갔으면 할 일 없음
	if (!OwnerFSMComponent || OwnerFSMComponent->GetCurrentStateType() != EPlayerStateType::EPS_Hit)
	{
		return;
	}

	// 연속 피격으로 같은 몽타주가 다시 재생되어 이전 인스턴스가 끊긴 경우 -> 새 인스턴스에 맡긴다
	UAnimInstance* AnimInstance = PlayerCharacter ? PlayerCharacter->GetMesh()->GetAnimInstance() : nullptr;
	if (bInterrupted && AnimInstance && AnimInstance->Montage_IsPlaying(Montage))
	{
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("[UDSPlayerState_Hit] HitEnd 노티파이 없이 히트 몽타주가 끝남 (중단 %d) -> Idle"), bInterrupted);
	OwnerFSMComponent->ChangeState(EPlayerStateType::EPS_Idle);
}
