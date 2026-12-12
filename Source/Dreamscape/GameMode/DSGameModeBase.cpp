// Fill out your copyright notice in the Description page of Project Settings.


#include "GameMode/DSGameModeBase.h"
#include "GameMode/DSGameState.h"

#include "Character/DSCharacterPlayer.h"
#include "Character/Enemy/DSEnemyCharacterBase.h"

#include "Subsystem/DSRoomSubsystem.h"
#include "Subsystem/DSProgressSubsystem.h"

#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/LevelStreaming.h"

#include "InteractionObject/Trigger/DSBossEncounterManager.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "EngineUtils.h"
#include "TimerManager.h"

ADSGameModeBase::ADSGameModeBase()
{
	static ConstructorHelpers::FClassFinder<APawn> DefaultPawnClassRef(TEXT("/Game/Character/BP_CharacterTest.BP_CharacterTest_C"));
	if (DefaultPawnClassRef.Class)
	{
		DefaultPawnClass = DefaultPawnClassRef.Class;
	}

	static ConstructorHelpers::FClassFinder<APlayerController> PlayerControllerClassRef(TEXT("/Game/Character/BP_PlayerController.BP_PlayerController_C"));
	if (PlayerControllerClassRef.Class)
	{
		PlayerControllerClass = PlayerControllerClassRef.Class;
	}

	static ConstructorHelpers::FClassFinder<ADSGameState> GameStateClassRef(TEXT("/Game/Levels/BP_GameState.BP_GameState_C"));
	if (GameStateClassRef.Class)
	{
		GameStateClass = GameStateClassRef.Class;
	}

	RespawnDelay = 2.0f;
	RespawnFadeOutTime = 0.5f;
	RespawnFadeInTime = 0.5f;

	bRunTutorial = false;

	bRespawnInProgress = false;

	ArrivalFadeInTime = 0.5f;
	ArrivalStableFrameTime = 1.f / 30.f;
	ArrivalStableFrameCount = 3;
	ArrivalFadeMaxWait = 2.f;
	ArrivalStableFrames = 0;
	ArrivalFadeWaitTime = 0.f;
	bArrivalFade = false;
}

void ADSGameModeBase::HandlePlayerDeath(ADSCharacterPlayer* Player)
{
	if (!Player || bRespawnInProgress)
	{
		return;
	}

	bRespawnInProgress = true;
	RespawningPlayer = Player;
	GetWorldTimerManager().SetTimer(RespawnTimerHandle, this, &ADSGameModeBase::BeginRespawnFade, FMath::Max(RespawnDelay, KINDA_SMALL_NUMBER), false);
}

void ADSGameModeBase::BeginRespawnFade()
{
	if (APlayerCameraManager* CameraManager = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		// 경계 전환 페이드 도중일 수 있으므로 현재 알파에서 시작, 검은 화면 유지
		const float CurrentAlpha = CameraManager->bEnableFading ? CameraManager->FadeAmount : 0.f;
		CameraManager->StartCameraFade(CurrentAlpha, 1.f, RespawnFadeOutTime, FLinearColor::Black, false, true);
	}

	GetWorldTimerManager().SetTimer(RespawnTimerHandle, this, &ADSGameModeBase::ExecuteRespawn, FMath::Max(RespawnFadeOutTime, KINDA_SMALL_NUMBER), false);
}

void ADSGameModeBase::ExecuteRespawn()
{
	// 보스전 리셋
	// 보스전 도중 패배만
	// 클리어한 보스전은 ResetEncounter가 무시
	// SetRoomImmediate가 보스방을 숨기기 전에 해야 이터레이터에 잡힘
	for (TActorIterator<ADSBossEncounterManager> It(GetWorld()); It; ++It)
	{
		It->ResetEncounter();
	}

	ULevelStreaming* Room = nullptr;
	if (!ResolveRespawnPoint(PendingRespawnTransform, Room))
	{
		UE_LOG(LogTemp, Warning, TEXT("[ADSGameModeBase] 리스폰 지점을 찾지 못했습니다. 제자리에서 복구합니다"));
		if (ADSCharacterPlayer* Player = RespawningPlayer.Get())
		{
			PendingRespawnTransform = Player->GetActorTransform();
		}
		FinishRespawn();
		return;
	}

	UDSRoomSubsystem* RoomSubsystem = GetWorld()->GetSubsystem<UDSRoomSubsystem>();
	if (RoomSubsystem && Room)
	{
		// 방이 월드에 올라온 뒤에 플레이어를 옮김 (바닥 없는 곳으로 텔레포트 방지)
		RoomSubsystem->SetRoomImmediate(Room, FOnRoomReady::CreateUObject(this, &ADSGameModeBase::FinishRespawn));
	}
	else
	{
		// 방 시스템이 없는 맵
		FinishRespawn();
	}
}

void ADSGameModeBase::FinishRespawn()
{
	if (ADSCharacterPlayer* Player = RespawningPlayer.Get())
	{
		Player->Respawn(PendingRespawnTransform.GetLocation(), PendingRespawnTransform.Rotator());
	}

	// 일반 적 리셋
	// 적은 퍼시스턴트라 숨긴 방의 적도 순회됨
	for (TActorIterator<ADSEnemyCharacterBase> It(GetWorld()); It; ++It)
	{
		It->ResetForRespawn();
	}

	if (APlayerCameraManager* CameraManager = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		CameraManager->StartCameraFade(1.f, 0.f, RespawnFadeInTime, FLinearColor::Black, false, false);
	}

	RespawningPlayer.Reset();
	bRespawnInProgress = false;
}

bool ADSGameModeBase::ResolveRespawnPoint(FTransform& OutTransform, ULevelStreaming*& OutRoom) const
{
	OutRoom = nullptr;

	UDSRoomSubsystem* RoomSubsystem = GetWorld()->GetSubsystem<UDSRoomSubsystem>();
	if (RoomSubsystem && RoomSubsystem->GetRespawnPoint(OutTransform, OutRoom))
	{
		return true;
	}

	// 체크포인트를 아직 누르지 않았으면 PlayerStart
	const ADSCharacterPlayer* Player = RespawningPlayer.Get();
	AActor* Start = const_cast<ADSGameModeBase*>(this)->FindPlayerStart(Player ? Player->GetController() : nullptr);
	if (!Start)
	{
		return false;
	}

	OutTransform = Start->GetActorTransform();
	if (RoomSubsystem)
	{
		OutRoom = RoomSubsystem->FindRoomAt(OutTransform.GetLocation());
	}
	return true;
}

void ADSGameModeBase::HandlePlayerArrived(ADSCharacterPlayer* Player)
{
	if (!Player)
	{
		return;
	}

	UDSProgressSubsystem* Progress = GetGameInstance()->GetSubsystem<UDSProgressSubsystem>();

	// 이전 레벨에서 가져온 스탯, 체력, 스태미나 등 바이탈리티 정보
	FDSCarriedPlayerState Carried;
	if (Progress && Progress->ConsumePlayerState(Carried))
	{
		Player->RestoreCarriedState(Carried);
	}

	// 레벨 전환 후 첫 프레임
	bArrivalFade = Progress && Progress->ConsumeArrivalFade();
	if (bArrivalFade)
	{
		if (APlayerCameraManager* CameraManager = UGameplayStatics::GetPlayerCameraManager(this, 0))
		{
			// 시간 0인 StartCameraFade는 FadeAmount를 갱신하지 않으므로 수동 페이드로 고정
			CameraManager->SetManualCameraFade(1.f, FLinearColor::Black, false);
		}
	}

	// 도착 지점이 시작 방이 아니면 바닥이 없음
	// 방을 올릴 때 까지 이동을 통제
	UDSRoomSubsystem* RoomSubsystem = GetWorld()->GetSubsystem<UDSRoomSubsystem>();
	ULevelStreaming* ArrivalRoom = RoomSubsystem ? RoomSubsystem->FindRoomAt(Player->GetActorLocation()) : nullptr;

	ArrivingPlayer = Player;
	if (ArrivalRoom && ArrivalRoom != RoomSubsystem->GetCurrentRoom())
	{
		Player->GetCharacterMovement()->DisableMovement();
		RoomSubsystem->SetRoomImmediate(ArrivalRoom, FOnRoomReady::CreateUObject(this, &ADSGameModeBase::FinishArrival));
	}
	else
	{
		FinishArrival();
	}
}

AActor* ADSGameModeBase::FindPlayerStart_Implementation(AController* Player, const FString& IncomingName)
{
	// 다른 메인 레벨에서 넘어왔으면 그 입구 (PlayerStartTag == 입구 태그)
	// 리스폰 폴백(ResolveRespawnPoint)도 이 경로를 타므로 체크포인트 전에는 입구에서 다시 시작
	if (IncomingName.IsEmpty())
	{
		if (const UDSProgressSubsystem* Progress = GetGameInstance()->GetSubsystem<UDSProgressSubsystem>())
		{
			const FName EntryTag = Progress->GetPendingEntryTag();
			if (!EntryTag.IsNone())
			{
				return Super::FindPlayerStart_Implementation(Player, EntryTag.ToString());
			}
		}
	}
	return Super::FindPlayerStart_Implementation(Player, IncomingName);
}

void ADSGameModeBase::FinishArrival()
{
	if (ADSCharacterPlayer* Player = ArrivingPlayer.Get())
	{
		Player->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	}
	ArrivingPlayer.Reset();

	if (bArrivalFade)
	{
		bArrivalFade = false;

		// 화면은 HandlePlayerArrived의 수동 페이드(검정)로 유지 중
		// 로딩 직후 프레임은 길어서 바로 시작하면 페이드가 한두 프레임에 끝남
		ArrivalStableFrames = 0;
		ArrivalFadeWaitTime = 0.f;
		GetWorldTimerManager().SetTimerForNextTick(this, &ADSGameModeBase::WaitStableFramesForFadeIn);
	}
}

void ADSGameModeBase::WaitStableFramesForFadeIn()
{
	// 히트스톱 등 시간 배율과 무관하게 실제 프레임 시간으로 판단
	const float RealDelta = GetWorld()->DeltaRealTimeSeconds;
	ArrivalFadeWaitTime += RealDelta;
	ArrivalStableFrames = (RealDelta <= ArrivalStableFrameTime) ? ArrivalStableFrames + 1 : 0;

	if (ArrivalStableFrames < ArrivalStableFrameCount && ArrivalFadeWaitTime < ArrivalFadeMaxWait)
	{
		GetWorldTimerManager().SetTimerForNextTick(this, &ADSGameModeBase::WaitStableFramesForFadeIn);
		return;
	}

	if (APlayerCameraManager* CameraManager = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		CameraManager->StartCameraFade(1.f, 0.f, ArrivalFadeInTime, FLinearColor::Black, false, false);
	}
}
