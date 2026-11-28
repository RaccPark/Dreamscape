// Fill out your copyright notice in the Description page of Project Settings.


#include "Subsystem/DSRoomSubsystem.h"
#include "Engine/LevelStreaming.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "TimerManager.h"

#include "Level/DSRoomBoundary.h"
#include "Level/DSRoomVolume.h"

UDSRoomSubsystem::UDSRoomSubsystem()
{
	TransitionPhase = EDSRoomTransitionPhase::Idle;
	SwapState = EDSRoomSwapState::None;

	// bTargetShowRequested = false;

	bPlayerExited = false;
	PendingFadeInTime = 0.f;
	PendingFadeOutTime = 0.f;
}

void UDSRoomSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	int32 VisibleRoomCount = 0;
	for (ULevelStreaming* StreamingLevel : InWorld.GetStreamingLevels())
	{
		if (Cast<ULevelStreamingDynamic>(StreamingLevel) && StreamingLevel->GetShouldBeVisibleFlag())
		{
			if (!CurrentRoom)
			{
				CurrentRoom = StreamingLevel;
			}
			VisibleRoomCount++;
		}
	}

	if (VisibleRoomCount > 1)
	{
		UE_LOG(LogTemp, Warning, TEXT("[UDSRoomSubsystem] 처음부터 보이는 방이 %d개입니다. 시작 방 하나만 Initially Visible로 두세요"), VisibleRoomCount);
	}
}

bool UDSRoomSubsystem::BeginBoundaryTransition(ADSRoomBoundary* Boundary, const TSoftObjectPtr<UWorld>& FromRoom, const TSoftObjectPtr<UWorld>& ToRoom, float FadeOutTime, float FadeInTime)
{
	if (TransitionPhase != EDSRoomTransitionPhase::Idle)
	{
		// 나간 뒤 교체가 끝나기 전에 같은 경계로 다시 들어왔다면 이어받음
		if (bPlayerExited && PendingBoundary.Get() == Boundary)
		{
			ULevelStreaming* FromLevel = FindRoomLevel(FromRoom);
			ULevelStreaming* ToLevel = FindRoomLevel(ToRoom);
			if (!FromLevel || !ToLevel)
			{
				return false;
			}
			// 이번에 들어온 쪽 기준으로 다시 잡아야 End의 bExitedToTarget과 맞음
			PendingFrom = FromLevel;
			PendingTo = ToLevel;
			bPlayerExited = false;
			SetTargetRoom(PendingTo);
			return true;
		}

		UE_LOG(LogTemp, Warning, TEXT("[UDSRoomSubsystem] 이미 전환 중입니다. 다른 전환을 시작할 수 없습니다."));
		return false;
	}

	ULevelStreaming* FromLevel = FindRoomLevel(FromRoom);
	ULevelStreaming* ToLevel = FindRoomLevel(ToRoom);
	if (!FromLevel || !ToLevel)
	{
		return false;
	}

	if (FromLevel != CurrentRoom)
	{
		UE_LOG(LogTemp, Warning, TEXT("[UDSRoomSubsystem] 문 %s의 출발 방 %s가 현재 방과 다릅니다"), *GetNameSafe(Boundary), *FromRoom.GetAssetName());
	}

	PendingBoundary = Boundary;
	PendingFrom = FromLevel;
	PendingTo = ToLevel;
	PendingFadeOutTime = FadeOutTime;
	PendingFadeInTime = FadeInTime;
	bPlayerExited = false;
	TransitionPhase = EDSRoomTransitionPhase::InDoor;

	SetTargetRoom(PendingTo);
	return true;

	// const float FadeDuration = StartScreenFade(1.f, FadeOutTime);
	// GetWorld()->GetTimerManager().SetTimer(FadeOutTimerHandle, this, &UDSRoomSubsystem::HandleFadeOutFinished, FMath::Max(FadeDuration, KINDA_SMALL_NUMBER), false);

	// 일단 들어오자마자 키고, 추후 추가 작업
	// 화면이 완전히 페이드인되는 순간으로 옮김
	// PendingTo->SetShouldBeVisible(true); // 페이드 효과 적용 전 테스트 코드
}

void UDSRoomSubsystem::EndBoundaryTransition(ADSRoomBoundary* Boundary, bool bExitedToTarget)
{
	if (TransitionPhase != EDSRoomTransitionPhase::InDoor || PendingBoundary.Get() != Boundary)
	{
		return;
	}

	bPlayerExited = true;

	// 나간 쪽 방이 최종 목표
	// 되돌아 나갔다면 원래 방으로 다시 바꿈
	SetTargetRoom(bExitedToTarget ? PendingTo : PendingFrom);

	// legacy
	/*
	if (!bExitedToTarget)
	{
		if (bTargetShowRequested)
		{
			// 원래 방으로 돌아간다면 커 둔 방을 다시 숨긴다
			PendingTo->SetShouldBeVisible(false);
		}
		StartScreenFade(0.f, PendingFadeInTime);
		ResetTransition();
		return;
	}

	// 완전히 검어지기 전에 나갔으면(구르기 등) 지금 켠다
	// 발밑 바닥이 없으면 낙하 상태로 빠지므로 검어질 때까지 기다리지 않는다
	GetWorld()->GetTimerManager().ClearTimer(FadeOutTimerHandle);
	RequestShowTarget();

	if (PendingTo->IsLevelVisible())
	{
		CompleteTransition();
	}
	else
	{
		// 다음 방이 월드에 올라오지 않았다면 올라올 때 마무리
		TransitionPhase = EDSRoomTransitionPhase::Awaiting;
		PendingTo->OnLevelShown.AddUniqueDynamic(this, &UDSRoomSubsystem::HandleTargetRoomShown);
	}
	*/
}

ULevelStreaming* UDSRoomSubsystem::FindRoomAt(const FVector& Location) const
{
	for (TActorIterator<ADSRoomVolume> It(GetWorld()); It; ++It)
	{
		if (It->ContainsPoint(Location))
		{
			// UE_LOG(LogTemp, Log, TEXT("[UDSRoomSubsystem] FindRoomAt(): %s"), It->GetRoom().GetAssetName());
			return FindRoomLevel(It->GetRoom());
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("[UDSRoomSubsystem] Failed FindRoomAt(): There is no level in the position."))
	return nullptr;
}

bool UDSRoomSubsystem::FindEntryPointInto(ULevelStreaming* Room, FVector& OutPoint) const
{
	const ADSRoomBoundary* Boundary = PendingBoundary.Get();
	if (!Boundary || !Room)
	{
		return false;
	}

	for (const bool bSideA : {true, false})
	{
		const FVector Point = Boundary->GetSidePoint(bSideA);
		if (FindRoomAt(Point) == Room)
		{
			OutPoint = Point;
			return true;
		}
	}

	return false;
}

void UDSRoomSubsystem::SetRoomImmediate(ULevelStreaming* Room, FOnRoomReady OnReady)
{
	if (!Room)
	{
		return;
	}

	// 진행 중인 경계 전환 정리
	// CancelSwap: 켜려던 방 숨김, 타이머, OnLevelShown 구독 해제
	// ResetTransition: 경계 상태 초기화 -> PendingBoundary가 비므로 적의 RoomChase도 시작되지 않음
	CancelSwap();
	ResetTransition();

	// 앞선 즉시 지정이 아직 기다리는 중이면 그 구독을 끊고 이번 요청으로 덮어씀
	if (ImmediateRoom)
	{
		ImmediateRoom->OnLevelShown.RemoveDynamic(this, &UDSRoomSubsystem::HandleImmediateRoomShown);
	}
	else
	{
		ImmediateOldRoom = CurrentRoom;
	}

	ImmediateRoom = Room;
	PendingRoomReady = MoveTemp(OnReady);

	ShowRoom(Room);
	if (Room->IsLevelVisible())
	{
		HandleImmediateRoomShown();
	}
	else
	{
		Room->OnLevelShown.AddUniqueDynamic(this, &UDSRoomSubsystem::HandleImmediateRoomShown);
	}
}

void UDSRoomSubsystem::SetRespawnPoint(const FTransform& InTransform, ULevelStreaming* InRoom)
{
	if (!InRoom)
	{
		UE_LOG(LogTemp, Warning, TEXT("[UDSRoomSubsystem] 리스폰 지점의 방이 없습니다"));
		return;
	}

	RespawnTransform = InTransform;
	RespawnRoom = InRoom;
	UE_LOG(LogTemp, Log, TEXT("[UDSRoomSubsystem] 리스폰 지점 등록: %s @ %s"), *GetNameSafe(InRoom), *InTransform.GetLocation().ToString());
}

bool UDSRoomSubsystem::GetRespawnPoint(FTransform& OutTransform, ULevelStreaming*& OutRoom) const
{
	if (!RespawnRoom)
	{
		return false;
	}

	OutTransform = RespawnTransform;
	OutRoom = RespawnRoom;
	return true;
}

bool UDSRoomSubsystem::DoesSupportWorldType(EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

ULevelStreaming* UDSRoomSubsystem::FindRoomLevel(const TSoftObjectPtr<UWorld>& Room) const
{
	if (Room.IsNull())
	{
		UE_LOG(LogTemp, Warning, TEXT("[UDSRoomSubsystem] 문에 방 레벨이 지정되지 않았습니다"));
		return nullptr;
	}

	ULevelStreaming* StreamingLevel = UGameplayStatics::GetStreamingLevel(GetWorld(), FName(*Room.GetLongPackageName()));
	if (!StreamingLevel)
	{
		UE_LOG(LogTemp, Warning, TEXT("[UDSRoomSubsystem] 방 서브레벨을 찾지 못했습니다: %s"), *Room.ToString());
	}
	return StreamingLevel;
}

void UDSRoomSubsystem::HandleTargetRoomShown()
{
	if (TargetRoom)
	{
		TargetRoom->OnLevelShown.RemoveDynamic(this, &UDSRoomSubsystem::HandleTargetRoomShown);
	}

	if (SwapState == EDSRoomSwapState::AwaitingShown)
	{
		CompleteSwap();
	}

	/*
	if (PendingTo)
	{
		PendingTo->OnLevelShown.RemoveDynamic(this, &UDSRoomSubsystem::HandleTargetRoomShown);
	}

	if (TransitionPhase == EDSRoomTransitionPhase::Awaiting)
	{
		CompleteTransition();
	}
	*/
}

void UDSRoomSubsystem::ResetTransition()
{
	GetWorld()->GetTimerManager().ClearTimer(FadeOutTimerHandle);

	PendingBoundary.Reset();
	PendingFrom = nullptr;
	PendingTo = nullptr;
	TargetRoom = nullptr;
	SwapState = EDSRoomSwapState::None;
	bPlayerExited = false;
	PendingFadeOutTime = 0.f;
	PendingFadeInTime = 0.f;
	TransitionPhase = EDSRoomTransitionPhase::Idle;

	// bTargetShowRequested = false;
}

void UDSRoomSubsystem::HandleFadeOutFinished()
{
	// 박스 안에서 완전히 페이드 인 되면 다음 방을 킴
	if (SwapState != EDSRoomSwapState::FadingOut || !TargetRoom)
	{
		return;
	}

	ShowRoom(TargetRoom);
	if (TargetRoom->IsLevelVisible())
	{
		CompleteSwap();
	}
	else
	{
		SwapState = EDSRoomSwapState::AwaitingShown;
		TargetRoom->OnLevelShown.AddUniqueDynamic(this, &UDSRoomSubsystem::HandleTargetRoomShown);
	}
}



float UDSRoomSubsystem::StartScreenFade(float ToAlpha, float FullDuration)
{
	APlayerCameraManager* CameraManager = UGameplayStatics::GetPlayerCameraManager(GetWorld(), 0);
	if (!CameraManager)
	{
		UE_LOG(LogTemp, Warning, TEXT("[UDSRoomSubsystem] There is NO CameraManager."))
		return 0.f;
	}

	// 
	const float CurrentAlpha = CameraManager->bEnableFading ? CameraManager->FadeAmount : 0.f;
	const float Duration = FMath::Max(FullDuration * FMath::Abs(ToAlpha - CurrentAlpha), KINDA_SMALL_NUMBER);

	//
	const bool bHoldWhenFinished = ToAlpha > 0.f;
	CameraManager->StartCameraFade(CurrentAlpha, ToAlpha, Duration, FLinearColor::Black, false, bHoldWhenFinished);

	return Duration;
}

void UDSRoomSubsystem::SetTargetRoom(ULevelStreaming* Room)
{
	if (!Room)
	{
		return;
	}

	if (Room == CurrentRoom)
	{
		CancelSwap();
		TargetRoom = Room;
		StartScreenFade(0.f, PendingFadeInTime);
		TryFinishTransition();
		return;
	}

	// 이미 바뀌는 중
	if (Room == TargetRoom && SwapState != EDSRoomSwapState::None)
	{
		return;
	}

	TargetRoom = Room;
	SwapState = EDSRoomSwapState::FadingOut;

	const float FadeDuration = StartScreenFade(1.f, PendingFadeOutTime);
	GetWorld()->GetTimerManager().SetTimer(FadeOutTimerHandle, this, &UDSRoomSubsystem::HandleFadeOutFinished, FMath::Max(FadeDuration, KINDA_SMALL_NUMBER), false);
}

void UDSRoomSubsystem::CancelSwap()
{
	GetWorld()->GetTimerManager().ClearTimer(FadeOutTimerHandle);

	if (TargetRoom)
	{
		TargetRoom->OnLevelShown.RemoveDynamic(this, &UDSRoomSubsystem::HandleTargetRoomShown);

		if (TargetRoom != CurrentRoom)
		{
			// 켜려던 방을 되돌림
			HideRoom(TargetRoom);
		}
	}
	SwapState = EDSRoomSwapState::None;
}

void UDSRoomSubsystem::CompleteSwap()
{
	ULevelStreaming* OldRoom = CurrentRoom;	// 숨길 방
	SwapState = EDSRoomSwapState::None;
	CurrentRoom = TargetRoom;

	// 이전 방을 숨기기 전에 알려 이전 방의 적을 바닥이 사라지기 전에 멈출 수 있도록 함
	// 추후 기획 고려 사항(이전 방의 적들의 동작 방식)에서 수정될 수 있음
	OnRoomChanged.Broadcast(OldRoom, CurrentRoom);

	HideRoom(OldRoom);
	StartScreenFade(0.f, PendingFadeInTime);
	TryFinishTransition();
}

void UDSRoomSubsystem::TryFinishTransition()
{
	if (bPlayerExited && SwapState == EDSRoomSwapState::None)
	{
		ResetTransition();
	}
}

void UDSRoomSubsystem::ShowRoom(ULevelStreaming* Room)
{
	if (Room && !Room->GetShouldBeVisibleFlag())
	{
		Room->SetShouldBeVisible(true);
	}
}

void UDSRoomSubsystem::HideRoom(ULevelStreaming* Room)
{
	if (Room && Room->GetShouldBeVisibleFlag())
	{
		Room->SetShouldBeVisible(false);
	}
}

void UDSRoomSubsystem::HandleImmediateRoomShown()
{
	ULevelStreaming* Room = ImmediateRoom;
	if (!Room)
	{
		return;
	}
	Room->OnLevelShown.RemoveDynamic(this, &UDSRoomSubsystem::HandleImmediateRoomShown);

	ULevelStreaming* OldRoom = ImmediateOldRoom;
	ImmediateRoom = nullptr;
	ImmediateOldRoom = nullptr;
	CurrentRoom = Room;

	// 새 방이 올라온 뒤, 다른 방을 숨긱기 전에 알림
	// 같은 방에서 리스폰해도 보냄 -> 적이 휴면을 다시 판정
	OnRoomChanged.Broadcast(OldRoom, Room);

	for (ULevelStreaming* StreamingLevel : GetWorld()->GetStreamingLevels())
	{
		if (StreamingLevel != Room && Cast<ULevelStreamingDynamic>(StreamingLevel))
		{
			HideRoom(StreamingLevel);
		}
	}

	FOnRoomReady ReadyCallback = MoveTemp(PendingRoomReady);
	PendingRoomReady.Unbind();
	ReadyCallback.ExecuteIfBound();
}

/*
void UDSRoomSubsystem::CompleteTransition()
{
	ULevelStreaming* OldRoom = PendingFrom;
	ULevelStreaming* NewRoom = PendingTo;
	const float FadeInTime = PendingFadeInTime;

	CurrentRoom = NewRoom;
	ResetTransition();

	// 이전 방 숨기기 전 브로드캐스트를 하여 이전 방 적을 바닥이 사라지기 전에 멈춤
	OnRoomChanged.Broadcast(OldRoom, NewRoom);

	OldRoom->SetShouldBeVisible(false);
	StartScreenFade(0.f, FadeInTime);
}

void UDSRoomSubsystem::RequestShowTarget()
{
	if (bTargetShowRequested || !PendingTo)
	{
		return;
	}
	bTargetShowRequested = true;
	PendingTo->SetShouldBeVisible(true);
}
*/