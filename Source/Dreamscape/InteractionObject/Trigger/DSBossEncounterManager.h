// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Types/DSBossEncounterState.h"
#include "DSBossEncounterManager.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnBossEncounterReset);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBossEncounterFinished, class ADSBossCharacterBase*, Boss);

UCLASS()
class DREAMSCAPE_API ADSBossEncounterManager : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ADSBossEncounterManager();

	UFUNCTION()
	void StartEncounter();

	// 보스전 도중 플레이어가 죽으면 GameMode가 호출
	// 시작 전(Idle), 클리어(Finished)면 무시
	// 클리어한 보스는 유지
	void ResetEncounter();

	// 트리거, BP 연출(음악 정지 등)이 구독
	UPROPERTY(BlueprintAssignable, Category = "Boss Encounter")
	FOnBossEncounterReset OnEncounterReset;

	// 보스 처치 후 연출(엔딩 디렉터)이 구독
	UPROPERTY(BlueprintAssignable, Category = "Boss Encounter")
	FOnBossEncounterFinished OnEncounterFinished;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	// State
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Boss Encounter")
	EDSBossEncounterState CurrentEncounterState;

	// 
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Encounter")
	TArray<TSoftObjectPtr<AActor>> InteractionTargets;

	void CloseDoors();
	void OnDoorsClosed();

	// Boss
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Encounter")
	TSubclassOf<AActor> BossClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Encounter")
	TObjectPtr<class USceneComponent> BossSpawnPoint;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Encounter")
	TObjectPtr<class UArrowComponent> BossFacingDirection;

	// Camera
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Encounter|Camera")
	TObjectPtr<class ADSCameraDirector> BossIntroCameraDirector;

	UPROPERTY()
	TObjectPtr<class ADSBossCharacterBase> SpawnedBoss;

	void SpawnBoss();
	void SetupBoss();
	void StartCameraTransition();

	UFUNCTION()
	void OnBossLandingFinished();

	void StartCombat();
	UFUNCTION()
	void OnBossDead();

	void FinishEncounter();
	void OpenDoors();

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;


protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Encounter|TimerSetting")
	float DelayAfterDoorClose;

	// Timer Handles
	FTimerHandle BossSetupTimerHandle;
	FTimerHandle DelayAfterDoorCloseTimerHandle;

};
