// Fill out your copyright notice in the Description page of Project Settings.


#include "Components/PlayerStateBase/DSPlayerState_SubAttack.h"
#include "Components/DSPlayerFSMComponent.h"
#include "Character/DSCharacterPlayer.h"
#include "Components/DSPlayerSubAbilityComponent.h"

void UDSPlayerState_SubAttack::Enter()
{
	UE_LOG(LogTemp, Warning, TEXT("[UDSPlayerState_SubAttack] SubAttack State Entered"));

	// 서브 공격 충전 로직
	if (!PlayerCharacter || !OwnerFSMComponent)
	{
		UE_LOG(LogTemp, Warning, TEXT("[UDSPlayerState_SubAttack] PlayerCharacter or OwnerFSMComponent is null"));
		return;
	}

	// 충전 시작
	UDSPlayerSubAbilityComponent* SubAbilityComponent = PlayerCharacter->GetSubAbilityComponent();
	if (SubAbilityComponent)
	{
		SubAbilityComponent->BeginCharge();
	}

	// 충전이 시작되지 않았으면 상태에 남아있지 않아도 됨
	// Idle로 바꾸지 않으면 SubAttack 상태에 갇힘
	// 이벤트(OnSubAbilityEnded)가 오지 않으므로 여기서 직접 돌려보냄
	if(!SubAbilityComponent || !SubAbilityComponent->IsCharging())
	{
		UE_LOG(LogTemp, Warning, TEXT("[UDSPlayerState_SubAttack] 충전 시작 실패, Idle로 상태 전환"));
		OwnerFSMComponent->ChangeState(EPlayerStateType::EPS_Idle);
	}
}

void UDSPlayerState_SubAttack::Exit()
{
	UE_LOG(LogTemp, Warning, TEXT("[UDSPlayerState_SubAttack] SubAttack State Exited"));

	// 충전 취소
	// 피격 등으로 상태가 끊길 때 충전 타이머 정리
	// 회복 타이머는 피격으로 끊겨도 건드리지 않음
	if (PlayerCharacter)
	{
		UDSPlayerSubAbilityComponent* SubAbilityComponent = PlayerCharacter->GetSubAbilityComponent();
		if (SubAbilityComponent)
		{
			SubAbilityComponent->CancelCharge();
		}
	}
}

void UDSPlayerState_SubAttack::OnSubAttackReleased()
{
	if (!PlayerCharacter || !OwnerFSMComponent)
	{
		UE_LOG(LogTemp, Warning, TEXT("[UDSPlayerState_SubAttack] PlayerCharacter or OwnerFSMComponent is null"));
		return;
	}

	UDSPlayerSubAbilityComponent* SubAbilityComponent = PlayerCharacter->GetSubAbilityComponent();
	if (!SubAbilityComponent)
	{
		UE_LOG(LogTemp, Warning, TEXT("[UDSPlayerState_SubAttack] SubAbilityComponent is null"));
		return;
	}

	// 충전이 덜 되어서 취소되는 경우는 안되게
	if (SubAbilityComponent->IsChargingComplete())
	{
		// 발동 방향 -> 마우스 버튼을 뗀 커서 방향
		PlayerCharacter->RotateCharacterToMouseCursor();
	}

	// 반드시 마지막 부분에서 호출
	// Release()가 OnSubAbilityEnded를 호출하면, 그 자리에서 Idle로 전환되어 탈출할 수 있으므로 뒤에 코드를 적지 않음.
	SubAbilityComponent->Release();
}

void UDSPlayerState_SubAttack::OnSubAttackEnded()
{
	if (!PlayerCharacter || !OwnerFSMComponent)
	{
		UE_LOG(LogTemp, Warning, TEXT("[UDSPlayerState_SubAttack] PlayerCharacter or OwnerFSMComponent is null"));
		return;
	}
	
	// 회복 시간까지 끝난 뒤에 호출(OnSubAbilityEnded -> 캐릭터 -> FSM)
	OwnerFSMComponent->ChangeState(EPlayerStateType::EPS_Idle);
}

void UDSPlayerState_SubAttack::OnInputInterrupted()
{
	if (!PlayerCharacter || !OwnerFSMComponent)
	{
		return;
	}

	// 충전 중일 때만 끊음
	// 이미 발사해서 회복 중이면 OnSubAttackEnded가 정상적으로 옴
	UDSPlayerSubAbilityComponent* SubAbilityComponent = PlayerCharacter->GetSubAbilityComponent();
	if (SubAbilityComponent && SubAbilityComponent->IsCharging())
	{
		// Exit()가 CancelCharge() 호출
		OwnerFSMComponent->ChangeState(EPlayerStateType::EPS_Idle);
	}
}
