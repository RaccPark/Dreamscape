// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Types/DSEnemyState.h"
#include "Interface/DSDamageableInterface.h"
#include "DSEnemyCharacterBase.generated.h"

DECLARE_MULTICAST_DELEGATE(FOnAttackEndedDelegate);

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDeath);

UCLASS(Abstract)
class DREAMSCAPE_API ADSEnemyCharacterBase : public ACharacter, public IDSDamageableInterface
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	ADSEnemyCharacterBase();

protected:
	virtual void PostInitializeComponents() override;

	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 스탯 컴포넌트
	// 최대 체력의 소유자
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	TObjectPtr<class UDSCharacterStatsComponent> StatsComponent;

	// 현재 체력과 피격 상태
	// 플레이어와 공유하는 컴포넌트
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	TObjectPtr<class UDSVitalityComponent> VitalityComponent;

	// 피격 반짝임
	// Vitality의 OnDamaged를 셀프 구독
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	TObjectPtr<class UDSHitFlashComponent> HitFlashComponent;

	UPROPERTY(EditAnywhere, Category = "Chase")
	float ChaseStartRange;

	UPROPERTY(EditAnywhere, Category = "Attack")
	float AttackStartRange;

	UPROPERTY(EditAnywhere, Category = "Attack")
	float AttackDamage;

	UPROPERTY(EditAnywhere, Category = "Movement")
	TObjectPtr<class UCharacterMovementComponent> CharacterMovementComponent;

	UPROPERTY(VisibleAnywhere, Category = "Animation")
	TObjectPtr<class UDSEnemyAnimInstance> EnemyAnimInstance;

	UPROPERTY(EditAnywhere, Category = "Animation")
	TObjectPtr<class UAnimMontage> AttackMontage;

	UPROPERTY(EditAnywhere, Category = "Animation")
	TObjectPtr<class UAnimMontage> HitReactMontage;

	UPROPERTY(EditAnywhere, Category = "Animation")
	TObjectPtr<class UAnimMontage> DeathMontage;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "State")
	EDSEnemyState CurrentState;

	virtual void OnDeath();
	virtual void DoRagdoll();

	// VitalityComponent의 이벤트를 받는 중계 지점
	// 컴포넌트가 상태 머신,블랙보드를 직접 건드리지 않도록 캐릭터가 중재
	UFUNCTION()
	void HandleDamaged(const FDSDamageInfo& DamageInfo);

	UFUNCTION()
	void HandleVitalityDeath();

	// 히트 리액션. 파생이 정함
	// 일반 적은 경직, 몽타주, 보스는 기획서상 경직하지 않으므로 비워 둔다.
	// 피해 종류를 통하여 특정 공격(폭발)의 경우 경직, 그 외의 보조 공격은 경직 없음 규칙을 만들 수 있음
	virtual void OnDamaged(const FDSDamageInfo& DamageInfo);

	// DSRoomSubsystem의 OnRoomChanged 수신
	void HandleRoomChanged(class ULevelStreaming* OldRoom, class ULevelStreaming* NewRoom);

	void UpdateDormancyForRoom(class ULevelStreaming* VisibleRoom);

	bool bDormant;
	FDelegateHandle RoomChangedHandle;

	// 방 전환 시에도 방을 넘어 추격
	// 플레이어를 쫓던 중 방이 바뀌면 숨겨진 채로 입구까지 걸어가 현재 방에서 나타나도록
	UPROPERTY(EditAnywhere, Category = "Room|Chase")
	bool bCanChaseAcrossRooms;

	UPROPERTY(EditAnywhere, Category = "Room|Chase", meta = (ClampMin = "0.0"))
	float MaxRoomChasePathLength;

	UPROPERTY(EditAnywhere, Category = "Room|Chase", meta = (ClampMin = "0.0"))
	float MaxRoomChaseTime;

	// 플레이어 리스폰 시 처음 상태로 되살림
	// 일반 몹은 리셋하나 보스는 유지?
	UPROPERTY(EditAnywhere, Category = "Respawn")
	uint8 bResetOnPlayerRespawn : 1;

	// BeginPlay에서 한 번만 캡처하는 처음 상태
	bool bInitialStateCaptured = false;
	FTransform InitialTransform;
	FTransform InitialMeshRelativeTransform;
	FName InitialMeshCollisionProfile;
	ECollisionEnabled::Type InitialCapsuleCollision = ECollisionEnabled::QueryAndPhysics;

	// 추적 관련
	bool TryStartRoomChase(class ULevelStreaming* OldRoom, class ULevelStreaming* NewRoom);
	void UpdateRoomChase(float DeltaTime);
	void StopRoomChase();

	bool bRoomChasing = false;
	TArray<FVector> RoomChasePath;
	int32 RoomChasePointIndex = 0;
	float RoomChaseHeightOffset = 0.f;
	float RoomChaseElapsed = 0.f;

	FTimerHandle HitTimerHandle;

	void OnStateChanged(EDSEnemyState NewState);

	// 히슽 스톱 시 레그돌이 사라지는 현상 방지
	// 사망 다음 틱에 확인해서, 정지 중이면 풀린 뒤에 켠다
	void StartRagdollWhenUnfrozen();
	void HandleHitStopEndedForRagdoll();
	void CancelPendingRagdoll();

	FDelegateHandle PendingRagdollHandle;

public:
	// IDSDamageableInterface
	virtual bool ApplyDamage(const FDSDamageInfo& DamageInfo) override;

	class UDSCharacterStatsComponent* GetStatsComponent() const { return StatsComponent; }
	class UDSVitalityComponent* GetVitalityComponent() const { return VitalityComponent; }

	void SetDormant(bool bNewDormant);
	bool IsDormant() const { return bDormant; }

	// GameMode가 플레이어 리스폰 시 호출
	// 살아 있든 죽었든 처음 위치, 체력, AI 상태로 되돌림
	// bResetOnPlayerRespawn이 false면 무시
	virtual void ResetForRespawn();

public:
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	UFUNCTION(BlueprintCallable, Category = "AI")
	virtual void Attack();

	void OnAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	FOnAttackEndedDelegate OnAttackEnded;

	float GetChaseStartRange() const;
	float GetAttackStartRange() const;

	EDSEnemyState GetState() const;
	void SetState(EDSEnemyState NewState);

	FOnDeath OnDeathDelegate;

	virtual void PlayLandingSequnce();
};
