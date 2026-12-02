// Fill out your copyright notice in the Description page of Project Settings.


#include "Subsystem/DSProgressSubsystem.h"
#include "DSProgressSubsystem.h"

UDSProgressSubsystem::UDSProgressSubsystem()
{
	bHasCarriedPlayerState = false;
	bArrivalFadePending = false;
}

void UDSProgressSubsystem::StorePlayerState(const FDSCarriedPlayerState& State)
{
	CarriedPlayerState = State;
	bHasCarriedPlayerState = true;
}

bool UDSProgressSubsystem::ConsumePlayerState(FDSCarriedPlayerState& OutState)
{
	if (!bHasCarriedPlayerState)
	{
		return false;
	}
	OutState = CarriedPlayerState;
	bHasCarriedPlayerState = false;

	return true;
}

bool UDSProgressSubsystem::ConsumeArrivalFade()
{
	const bool bPending = bArrivalFadePending;
	bArrivalFadePending = false;
	return bPending;
}

void UDSProgressSubsystem::ResetProgress()
{
	CarriedPlayerState = FDSCarriedPlayerState();
	bHasCarriedPlayerState = false;

	CrystalProgress.Empty();
	DefeatedBossIds.Empty();

	bTutorialCompleted = false;

	PendingEntryTag = NAME_None;
	bArrivalFadePending = false;

	UE_LOG(LogTemp, Log, TEXT("[UDSProgressSubsystem] ResetProgress"));
}

FString UDSProgressSubsystem::MakePersistentId(const AActor* Actor)
{
	if (!Actor)
	{
		return FString();
	}

	// PIE에서는 패키지 이름에 UEDPIE_0_ 이 붙으므로 떼야 에디터, 빌드에서 같은 ID
	return UWorld::RemovePIEPrefix(FSoftObjectPath(Actor).ToString());
}

bool UDSProgressSubsystem::IsCrystalDestroyed(FName StageId, const FString& CrystalId) const
{
	const FDSStageCrystalProgress* Stage = CrystalProgress.Find(StageId);
	return Stage && Stage->DestroyedCrystalIds.Contains(CrystalId);
}

void UDSProgressSubsystem::MarkCrystalDestroyed(FName StageId, const FString& CrystalId)
{
	CrystalProgress.FindOrAdd(StageId).DestroyedCrystalIds.Add(CrystalId);
	UE_LOG(LogTemp, Log, TEXT("[UDSProgressSubsystem] 수정 기록 %s : %s (%d)"), *StageId.ToString(), *CrystalId, GetDestroyedCrystalCount(StageId));
}

int32 UDSProgressSubsystem::GetDestroyedCrystalCount(FName StageId) const
{
	const FDSStageCrystalProgress* Stage = CrystalProgress.Find(StageId);
	return Stage ? Stage->DestroyedCrystalIds.Num() : 0;
}

bool UDSProgressSubsystem::IsBossDefeated(const FString& EncounterId) const
{
	return DefeatedBossIds.Contains(EncounterId);
}

void UDSProgressSubsystem::MarkBossDefeated(const FString& EncounterId)
{
	DefeatedBossIds.Add(EncounterId);
	UE_LOG(LogTemp, Log, TEXT("[UDSProgressSubsystem] 보스 처치 기록 %s"), *EncounterId);
}
