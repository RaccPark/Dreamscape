// Fill out your copyright notice in the Description page of Project Settings.


#include "Components/PlayerStateBase/DSPlayerStateBase.h"
#include "Components/DSPlayerFSMComponent.h"
#include "Character/DSCharacterPlayer.h"

void UDSPlayerStateBase::Initialize(UDSPlayerFSMComponent* PlayerFSMComponent)
{
	OwnerFSMComponent = PlayerFSMComponent;

	if (OwnerFSMComponent)
	{
		PlayerCharacter = Cast<ADSCharacterPlayer>(OwnerFSMComponent->GetOwner());
	}
}

void UDSPlayerStateBase::Enter()
{
	UE_LOG(LogTemp, Log, TEXT("Entering state: %s"), *GetClass()->GetName());
}

void UDSPlayerStateBase::Update(float DeltaTime)
{

}

void UDSPlayerStateBase::Exit()
{
	UE_LOG(LogTemp, Log, TEXT("Exiting state: %s"), *GetClass()->GetName());
}

void UDSPlayerStateBase::OnMove(const struct FInputActionValue& Value)
{

}

void UDSPlayerStateBase::OnRoll()
{
	UE_LOG(LogTemp, Log, TEXT("Roll input received in state: %s"), *GetClass()->GetName());
}

void UDSPlayerStateBase::OnRollEnd()
{

}

void UDSPlayerStateBase::OnFall()
{
	UE_LOG(LogTemp, Log, TEXT("Fall event received in state: %s"), *GetClass()->GetName());
}

void UDSPlayerStateBase::OnLand()
{
}

void UDSPlayerStateBase::OnHit()
{
	if (!PlayerCharacter || !OwnerFSMComponent)
	{
		return;
	}

	if (!PlayerCharacter || !OwnerFSMComponent)
	{
		return;
	}

	OwnerFSMComponent->ChangeState(EPlayerStateType::EPS_Hit);
}

void UDSPlayerStateBase::OnSwordAttack()
{
	UE_LOG(LogTemp, Log, TEXT("Sword attack input received in state: %s"), *GetClass()->GetName());
}

void UDSPlayerStateBase::OnSubAttackPressed()
{
	UE_LOG(LogTemp, Log, TEXT("[UDSPlayerStateBase] Sub-attack pressed in state: %s"), *GetClass()->GetName());
}

void UDSPlayerStateBase::OnSubAttackReleased()
{
}

void UDSPlayerStateBase::OnSubAttackEnded()
{
}

void UDSPlayerStateBase::OnComboActionEnd()
{

}

void UDSPlayerStateBase::OnDeath()
{
	if (!PlayerCharacter || !OwnerFSMComponent)
	{
		return;
	}

	OwnerFSMComponent->ChangeState(EPlayerStateType::EPS_Death);
}

void UDSPlayerStateBase::OnInputInterrupted()
{
}
