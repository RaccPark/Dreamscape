// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Character/DSCharacterBase.h"
#include "Interface/DSDamageableInterface.h"
#include "Interface/DSAttackTraceInterface.h"
#include "DSCharacterPlayer.generated.h"

/**
 *
 */

UCLASS()
class DREAMSCAPE_API ADSCharacterPlayer : public ADSCharacterBase, public IDSDamageableInterface, public IDSAttackTraceInterface
{
	GENERATED_BODY()
	
public:
	ADSCharacterPlayer();

protected:
	virtual void PostInitializeComponents() override;

	virtual void BeginPlay() override;

	virtual void Tick(float DeltaTime) override;

protected:
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

// Character Control Section
protected:
	// Character Movement Component
	UPROPERTY(EditAnywhere)
	TObjectPtr<class UCharacterMovementComponent> CharacterMovementComponent;

	void SetCharacterControl(ECharacterControlType NewCharacterControlType);
	virtual void SetCharacterControlData(const class UDSCharacterControlData* CharacterControlData) override;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UInputAction> RollAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UInputAction> MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UInputAction> CameraPeekAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UInputAction> MousePosition;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UInputAction> SwordAttackAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UInputAction> PauseAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UInputAction> InteractAction;

	// ===
	// SubAbility
	// ===
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UInputAction> SubAttackAction;

	// SubAility Slots
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UInputAction> SubAbilitySlot01Action;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UInputAction> SubAbilitySlot02Action;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UInputAction> SubAbilitySlot03Action;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UInputAction> SubAbilitySlot04Action;

	// ===

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, Meta = (AllowPrivateAccess = "true"))
	float TurnInterpSpeed;
	
	void HandleMove(const struct FInputActionValue& Value);	// 기본 움직임 Input을 받으면 처음에는 여기로

	virtual void OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode) override;

	void StartRoll(const struct FInputActionValue& Value);

	void StartFall();
	void StopFall();

	void OnPeekStarted(const struct FInputActionValue& Value);
	void OnPeekEnded(const struct FInputActionValue& Value);
	void OnMouseInput(const struct FInputActionValue& Value);

	void SwordAttack(const struct FInputActionValue& Value);

	void OnPausePressed(const struct FInputActionValue& Value);

	void OnInteractPressed(const struct FInputActionValue& Value);

	// SubAbility
	void HandleSubAttackPressed(const struct FInputActionValue& Value);
	void HandleSubAttackReleased(const struct FInputActionValue& Value);

	void OnSubAbilitySlot01(const struct FInputActionValue& Value);
	void OnSubAbilitySlot02(const struct FInputActionValue& Value);
	void OnSubAbilitySlot03(const struct FInputActionValue& Value);
	void OnSubAbilitySlot04(const struct FInputActionValue& Value);
	void SelectSubAbilitySlot(int32 SlotIndex);

	// 데이터 에셋이 지정한 기준 이동 속도. 여기에 스탯 배수를 곱해 최종 속도를 만든다.
	float DefaultMaxWalkSpeed;
	float MaxWalkSpeed;

	ECharacterControlType CurrentCharacterControlType;

	// 기준 이동 속도에 UDSPlayerStatsComponent의 이동 속도 배수를 적용한다.
	// SetCharacterControlData()가 MaxWalkSpeed를 덮어쓰므로 반드시 그 뒤에 호출되어야 한다.
	UFUNCTION()
	void ApplyMoveSpeedFromStats();

protected:
	TObjectPtr<class USkeletalMesh> DefaultSkeletonMesh;

	TSubclassOf<class UAnimInstance> DefaultAnimClass;

protected:
	// Camera Section
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UCameraComponent> FollowCamera;

	// Camera Peek Component
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UDSCameraPeekComponent> CameraPeekComponent;

	// 카메라 Yaw 회전 기믹용 보간 속도
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Camera, Meta = (AllowPrivateAccess = "true"))
	float CameraYawInterpSpeed;

	// 현재 적용 중인 카메라 Yaw (보간 결과)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, Meta = (AllowPrivateAccess = "true"))
	float CurrentCameraYaw;

	// 도달하려는 카메라 Yaw
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, Meta = (AllowPrivateAccess = "true"))
	float TargetCameraYaw;

	void UpdateCameraYaw(float DeltaTime);

	// Player FSM Component
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Player, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UDSPlayerFSMComponent> PlayerFSMComponent;

	// 스탯 컴포넌트
	// 최대 체력, 스테미나와 업그레이드 포인트의 소유자다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Player, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UDSPlayerStatsComponent> StatsComponent;

	// 현재 체력, 스테미나와 피격 상태
	// 적과 공유하는 UDSVitalityComponent의 플레이어 파생
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Player, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UDSPlayerVitalityComponent> PlayerVitalityComponent;

	// 기본 공격
	// 콤보, 히트박스 판정, 피해 계산, 무기 장착
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Player, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UDSPlayerCombatComponent> CombatComponent;

	// 보조 공격
	// 슬롯, 충전, 발동, 회복
	// 피해는 CombatComponent가 담당
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Player, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UDSPlayerSubAbilityComponent> SubAbilityComponent;

	// 피격 반짝임
	// Vitality의 OnDamaged를 셀프 구독
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Player, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UDSHitFlashComponent> HitFlashComponent;

	// 화면 연출 (카메라 흔들림, 피격 비네팅)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Player, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UDSScreenEffectComponent> ScreenEffectComponent;

	// Inventory Component
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Inventory, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UDSInventoryComponent> InventoryComponent;

	// Interaction Component
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Interaction, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UDSInteractionComponent> InteractionComponent;

public:
	UCameraComponent* GetCamera() const;

	class USpringArmComponent* GetCameraBoom() const;

	 // 화면 기준 앞의 월드 Yaw
	 // 이동 입력과 카메라 연출이 같은 값을 보도록 하는 단일 기준점
	UFUNCTION(BlueprintPure, Category = "Camera")
	float GetCameraYaw() const;

	// 카메라 회전 기믹용. bInstant면 보간 없이 즉시 적용
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void SetCameraYaw(float NewYaw, bool bInstant = false);

	UFUNCTION(BlueprintCallable, Category = "Camera")
	void AddCameraYaw(float DeltaYaw, bool bInstant = false);

	UDSPlayerFSMComponent* GetPlayerFSMComponent() const;


	UFUNCTION(BlueprintPure, Category = "Player")
	class UDSPlayerStatsComponent* GetStatsComponent() const;

	UFUNCTION(BlueprintPure, Category = "Player")
	class UDSPlayerVitalityComponent* GetVitalityComponent() const;

	UFUNCTION(BlueprintPure, Category = "Player")
	class UDSPlayerCombatComponent* GetCombatComponent() const;

	UFUNCTION(BlueprintPure, Category = "Player")
	class UDSPlayerSubAbilityComponent* GetSubAbilityComponent() const;

	class UInputMappingContext* GetDefaultMappingContext() const;

	class UDSInventoryComponent* GetInventoryComponent() const;

	class UDSInteractionComponent* GetInteractionComponent() const;

	class UDSScreenEffectComponent* GetScreenEffectComponent() const;

	void HandleInputInterrupted();

// Animation Montage Section
protected:
	
	UPROPERTY(EditAnywhere, Category = "Animation")
	TObjectPtr<class UAnimMontage> RollMontage;

	UPROPERTY(EditAnywhere, Category = "Animation")
	TObjectPtr<class UAnimMontage> HitMontage;

// Animation Montage Play Section
public:
	void PlayRollMontage();

	// 재생한 몽타주를 돌려줌
	// 재생하지 못했으면 nullptr
	UAnimMontage* PlayHitMontage();

public:
	void Move(const struct FInputActionValue& Value);

	// 공격 시작 시 마우스 커서 방향으로 즉시 회전
	// SwordAttack 상태가 부름
	void RotateCharacterToMouseCursor();

	virtual void OnDeath() override;
	void OnRollEnd();

// ==================================================
// Attack Trace Interface Section
// ==================================================
// UDSAnimNotifyState_Attack이 소유 액터를 이 인터페이스로 캐스팅하므로 캐릭터가 받음
// 실제 판정은 CombatComponent에 위임
public:
	virtual void StartAttackTrace() override;
	virtual void PerformAttackTrace() override;
	virtual void EndAttackTrace() override;

protected:
	// CombatComponent의 공격 시퀀스 종료 이벤트를 FSM으로 넘김
	UFUNCTION()
	void HandleAttackSequenceEnded();

	UFUNCTION()
	void HandleSubAbilityEnded();


// ==================================================
// Damageable Interface Section
// ==================================================
public:
	// Interface
	virtual bool ApplyDamage(const FDSDamageInfo& DamageInfo) override;

protected:
	// VitalityComponent의 이벤트를 FSM으로 넘기는 중계 지점
	// 컴포넌트가 FSM을 직접 부르지 않도록 캐릭터가 중재
	UFUNCTION()
	void HandleStaggered();

	UFUNCTION()
	void HandleVitalityDeath();

// ==================================================
// Inventory Test Section
// ==================================================
protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory", Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UDSWeaponItemData> DefaultWeaponItemData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory", Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UDSWeaponItemData> TestWeaponItemData01;


// ==================================================
// Tutorial Section
// ==================================================
public:
	// 카메라 피킹(Shift) 사용 시 브로드캐스트
	FSimpleMulticastDelegate OnCameraPeekStartedDelegate;


// ==================================================
// Camera Tuning Section (PIE 콘솔 전용)
// ==================================================
public:
	// DSCam <FOV> <ArmLength>
	// 0 이하 인자는 현재 값 유지
	// 적용 후 화면 가로 폭을 로그로 출력
	UFUNCTION(Exec)
	void DSCam(float NewFOV = 0.0f, float NewArmLength = 0.0f);

	// DSCamYaw <Yaw>
	// 카메라를 해당 월드 Yaw로 회전 (절대값)
	UFUNCTION(Exec)
	void DSCamYaw(float NewYaw);

	// DSCamRotate <DeltaYaw>
	// 현재 각도에서 상대 회전
	// 인자를 생략하면 90도씩 회전
	// 카메라가 회전해도 이동이 계속 화면 기준 앞으로 가는지 검증하는 용도
	UFUNCTION(Exec)
	void DSCamRotate(float DeltaYaw = 90.0f);

// ==================================================
// Stat / Vitality Tuning Section (PIE 콘솔 전용)
// ==================================================
public:
	// DSVital: 현재 체력, 스테미나, 무적 여부와 파생 스탯을 로그로 출력
	UFUNCTION(Exec)
	void DSVital();

	// DSDamage <Amount>: 자기 자신에게 피해를 줌
	UFUNCTION(Exec)
	void DSDamage(float Amount = 1.0f);

	// DSStamina <Amount>: 스테미나를 소모
	// 자동 회복 확인용
	UFUNCTION(Exec)
	void DSStamina(float Amount = 1.0f);

	// DSUpgrade <Attack|SubAttack|Speed|Mobility> <포인트>
	// 업그레이드 포인트를 올림
	UFUNCTION(Exec)
	void DSUpgrade(const FString& StatName, int32 Amount = 1);

// ==================================================
// Combat Tuning Section (PIE 콘솔 전용)
// ==================================================
public:
	// 현재 무기, 최종 피해, 배속, 회복 시간, 콤보 창 로그 출력
	UFUNCTION(Exec)
	void DSCombat();

	// 무기 캡슐 트레이스 디버그 드로우 토글
	UFUNCTION(Exec)
	void DSWeaponTrace(int32 bEnabled = 1);

	// 보스 공격 범위 디버그 드로우 토글
	// 경고 노랑, 판정 빨강, 맞힘 회색
	UFUNCTION(Exec)
	void DSHitbox(int32 bEnabled = 1);

	// 보조 능력 선택 슬롯, 데이터 수치, 최종 피해, 충전/회복 상태 로그 출력
	UFUNCTION(Exec)
	void DSSubAbility();

	// 카메라 흔들림 전역 배율
	// 0 = 끔, 1 = 기본
	UFUNCTION(Exec)
	void DSShake(float Scale = 1.0f);

	// 히트스톱 토글
	// 0 = 끔
	UFUNCTION(Exec)
	void DSHitStop(int32 bEnabled = 1);

// ===
// 리스폰 관련
// ===
public:
	// 게임 모드가 리스폰 시 호출
	void Respawn(const FVector& Location, const FRotator& Rotation);

// ===
// 레벨 전환 관련
// ===
public:
	struct FDSCarriedPlayerState CaptureCarriedState() const;
	void RestoreCarriedState(const struct FDSCarriedPlayerState& State);
};
