// Fill out your copyright notice in the Description page of Project Settings.


#include "GameMode/DSGameModeBase.h"
#include "GameMode/DSGameState.h"

#include "Character/DSCharacterPlayer.h"
#include "Character/Enemy/DSEnemyCharacterBase.h"
#include "Subsystem/DSRoomSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/LevelStreaming.h"

#include "InteractionObject/Trigger/DSBossEncounterManager.h"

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

	bRespawnInProgress = false;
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
