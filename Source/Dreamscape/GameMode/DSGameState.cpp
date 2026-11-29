// Fill out your copyright notice in the Description page of Project Settings.


#include "GameMode/DSGameState.h"
#include "Subsystem/DSProgressSubsystem.h"

ADSGameState::ADSGameState()
{
	PrimaryActorTick.bCanEverTick = true;

	DestroyedCrystalCount = 0;
	TotalCrystalCount = 3;
}

void ADSGameState::OnCrystalDestroyed(FName StageId)
{
	// 개수의 출처는 GameInstance (레벨을 넘어 누적)
	UDSProgressSubsystem* Progress = GetGameInstance()->GetSubsystem<UDSProgressSubsystem>();
	DestroyedCrystalCount = Progress ? Progress->GetDestroyedCrystalCount(StageId) : DestroyedCrystalCount + 1;

	UE_LOG(LogTemp, Warning, TEXT("[ADSGameState] Crystal Destroyed: %s %d"), *StageId.ToString(), DestroyedCrystalCount);
	OnCrystalDestroyedDelegate.Broadcast(DestroyedCrystalCount);

	if (DestroyedCrystalCount >= TotalCrystalCount)
	{
		OnAllCrystalsDestroyedDelegate.Broadcast(StageId);
	}
}
