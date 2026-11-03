// Fill out your copyright notice in the Description page of Project Settings.


#include "Components/PlayerStateBase/DSPlayerState_Walk.h"
#include "Components/DSPlayerFSMComponent.h"
#include "Character/DSCharacterPlayer.h"
#include "Components/DSPlayerSubAbilityComponent.h"

void UDSPlayerState_Walk::Enter()
{
}

void UDSPlayerState_Walk::Update(float DeltaTime)
{
}

void UDSPlayerState_Walk::Exit()
{
}

void UDSPlayerState_Walk::OnMove(const FInputActionValue& Value)
{
	if (!PlayerCharacter || !OwnerFSMComponent)
	{
		return;
	}
	PlayerCharacter->Move(Value);
}

void UDSPlayerState_Walk::OnRoll()
{
	if (!PlayerCharacter || !OwnerFSMComponent)
	{
		return;
	}
	OwnerFSMComponent->PushPlayerState(EPlayerStateType::EPS_Roll);
}

void UDSPlayerState_Walk::OnFall()
{
	if (!PlayerCharacter || !OwnerFSMComponent)
	{
		return;
	}

	OwnerFSMComponent->ChangeState(EPlayerStateType::EPS_Fall);
}

void UDSPlayerState_Walk::OnSwordAttack()
{
	if (!PlayerCharacter || !OwnerFSMComponent)
	{
		return;
	}

	OwnerFSMComponent->ChangeState(EPlayerStateType::EPS_SwordAttack);
}

void UDSPlayerState_Walk::OnSubAttackPressed()
{
	if (!PlayerCharacter || !OwnerFSMComponent)
	{
		return;
	}

	// SubAbilityComponent->CanBeginCharge()가 false면 전이하지 않음(빈 슬롯, 회복 중, 스테미나 부족)
	UDSPlayerSubAbilityComponent* SubAbilityComponent = PlayerCharacter->GetSubAbilityComponent();
	if (!SubAbilityComponent || !SubAbilityComponent->CanBeginCharge())
	{
		return;
	}

	OwnerFSMComponent->ChangeState(EPlayerStateType::EPS_SubAttack);
}
