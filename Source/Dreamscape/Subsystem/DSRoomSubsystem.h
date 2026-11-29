// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "DSRoomSubsystem.generated.h"

/**
 * 
 */

// 방이 바뀜을 알림
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnRoomChanged, ULevelStreaming* /*OldRoom*/, ULevelStreaming* /*NewRoom*/);
// SetRoomImmediate로 지정한 방이 월드에 올라온 뒤 호출
DECLARE_DELEGATE(FOnRoomReady);

enum class EDSRoomTransitionPhase : uint8
{
	Idle,		// 전환 없음
	InDoor,		// 플레이어가 전환 문 박스 트리거 안
	Awaiting, 
};

enum class EDSRoomSwapState : uint8
{
	None,
	FadingOut,		// 목표 방으로 바꾸려고 페이드 중
	AwaitingShown,	// 페이드가 되었고 목표 방이 월드에 올라오길 기다림
};

UCLASS()
class DREAMSCAPE_API UDSRoomSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()
	
public:
	UDSRoomSubsystem();

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

	// 트랜지션 박스 진입
	// 다른 전환이 이미 진행 중이면 false를 반환
	bool BeginBoundaryTransition(class ADSRoomBoundary* Boundary, const TSoftObjectPtr<UWorld>& FromRoom, const TSoftObjectPtr<UWorld>& ToRoom, float FadeOutTime, float FadeInTime);

	// 트랜지션 박스 퇴장
	// bExitedToTarget 플레이어가 목표 방으로 나갔는지
	void EndBoundaryTransition(class ADSRoomBoundary* Boundary, bool bExitedToTarget);

	ULevelStreaming* GetCurrentRoom() const { return CurrentRoom; }
	bool IsTransitioning() const { return TransitionPhase != EDSRoomTransitionPhase::Idle; }

	ULevelStreaming* FindRoomAt(const FVector& Location) const;

	// 지금 트랜지션 중인 경계에서 방 쪽 바로 바깥 지점
	// OnRoomChanged 브로드캐스트 동안에만 유효
	bool FindEntryPointInto(ULevelStreaming* Room, FVector& OutPoint) const;

	// 페이드 연출 없이 즉시 방을 지정
	// 진행 중인 경계 전환은 취소 및 지정한 방이 아닌 방은 모두 숨김 처리
	// FOnRoomReady는 방이 월드에 올라오고 OnRoomChanged 브로드캐스트까지 끝난 뒤 호출
	void SetRoomImmediate(ULevelStreaming* Room, FOnRoomReady OnReady);

	// 리스폰 지점 --. > 체크포인트가 등록
	// 값으로만 보관: 체크포인트가 있는 방이 숨겨져 있어도 쓸 수 있도록
	void SetRespawnPoint(const FTransform& InTransform, ULevelStreaming* InRoom);

	// 등록된 리스폰 지점이 없으면 false
	bool GetRespawnPoint(FTransform& OutTransform, ULevelStreaming*& OutRoom) const;

	FOnRoomChanged OnRoomChanged;

protected:
	virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;

private:
	ULevelStreaming* FindRoomLevel(const TSoftObjectPtr<UWorld>& Room) const;

	UFUNCTION()
	void HandleTargetRoomShown();

	// legacy
	/*
	void CompleteTransition();
	// 다음 방 요청
	void RequestShowTarget();
	*/

	void ResetTransition();

	// 화면이 완전히 페이드인 된 후
	void HandleFadeOutFinished();
	
	// 현재 투명도에서 ToAlpha까지 페이드
	// 실제 전환 시간 리턴
	float StartScreenFade(float ToAlpha, float FullDuration);

	// 보여야 할 방 지정
	// 지금 보이는 방이면 진행 중인 교체를 취소
	// 아니면 페이드 아웃부터 시작
	void SetTargetRoom(ULevelStreaming* Room);

	// 진행 중인 교체 취소 (켜려던 방은 다시 숨김)
	void CancelSwap();

	// 검은 화면에서 목표 방으로 교체와 페이드 인
	void CompleteSwap();

	// 플레이어가 나갔고 교체도 끝났으면 전환 종료
	void TryFinishTransition();

	void ShowRoom(ULevelStreaming* Room);
	void HideRoom(ULevelStreaming* Room);

	// 현재 방
	UPROPERTY()
	TObjectPtr<ULevelStreaming> CurrentRoom;

	// 보여야 할 방
	UPROPERTY()
	TObjectPtr<ULevelStreaming> TargetRoom;

	UPROPERTY()
	TObjectPtr<ULevelStreaming> PendingFrom;

	UPROPERTY()
	TObjectPtr<ULevelStreaming> PendingTo;

	UFUNCTION()
	void HandleImmediateRoomShown();

	UPROPERTY()
	TObjectPtr<ULevelStreaming> ImmediateRoom;

	// 즉시 지정 직전의 방 (브로드캐스트용)
	UPROPERTY()
	TObjectPtr<ULevelStreaming> ImmediateOldRoom;

	UPROPERTY()
	TObjectPtr<ULevelStreaming> RespawnRoom;

	FOnRoomReady PendingRoomReady;

	TWeakObjectPtr<class ADSRoomBoundary> PendingBoundary;

	FTimerHandle FadeOutTimerHandle;

	// legacy
	// 현재 전환에서 다음 방을 이미 켰는지
	// bool bTargetShowRequested;

	bool bPlayerExited;
	float PendingFadeOutTime;

	float PendingFadeInTime;

	EDSRoomTransitionPhase TransitionPhase;
	EDSRoomSwapState SwapState;

	FTransform RespawnTransform;
};
