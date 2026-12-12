// Fill out your copyright notice in the Description page of Project Settings.


#include "GameMode/DSPlayerController.h"

#include "InputMappingContext.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"

#include "Character/DSCharacterPlayer.h"

#include "Subsystem/DSUIManagerSubsystem.h"

#include "UI/DSPlayerHUDWidget.h"
#include "UI/DSResourceBarWidget.h"
#include "UI/DSMousePointerWidget.h"

#include "Kismet/GameplayStatics.h"

void ADSPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (ULocalPlayer* LP = GetLocalPlayer())
	{
		if (UDSUIManagerSubsystem* UIManager = LP->GetSubsystem<UDSUIManagerSubsystem>())
		{
			UIManager->ResetForNewLevel();
		}
	}

	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	if (LocalPlayer)
	{
		UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
		if (Subsystem)
		{
			// Subsystem->AddMappingContext(PasueInputMappingContext, 1);
		}

		// Get GamePlayInputMappingContext from Character and add it to Input Subsystem
		APawn* ControlledPawn = GetPawn();
		if (ControlledPawn)
		{
			ADSCharacterPlayer* CharacterPlayer = Cast<ADSCharacterPlayer>(ControlledPawn);
			if (CharacterPlayer && CharacterPlayer->GetDefaultMappingContext())
			{
				DefaultInputMappingContext = CharacterPlayer->GetDefaultMappingContext();
			}
		}
	}

	// UI
	if (PlayerHUDWidgetClass)
	{
		PlayerHUDWidget = CreateWidget<UDSPlayerHUDWidget>(this, PlayerHUDWidgetClass);
		if (PlayerHUDWidget)
		{
			// Controller에서 조종중인 캐릭터를 가져올 때에는 GetPawn()으로 가져온다.
			ADSCharacterPlayer* CharacterPlayer = Cast<ADSCharacterPlayer>(GetPawn());
			if (CharacterPlayer && PlayerHUDWidget)
			{
				// BindToPlayer()가 VitalityComponent에서 현재/최대 체력을 읽어 초기화까지 처리한다.
				PlayerHUDWidget->WBPResourceBar->BindToPlayer(CharacterPlayer);
			}
			else if (!CharacterPlayer)
			{
				UE_LOG(LogTemp, Warning, TEXT("CharacterPlayer was nullptr!"));
			}
			else if (!PlayerHUDWidget)
			{
				UE_LOG(LogTemp, Warning, TEXT("PlayerHUDWidget was nullptr!"));
			}

			PlayerHUDWidget->AddToViewport();
		}
	}

	// 인게임 마우스 포인터
	// 표시 여부는 ApplyCursorForMode가 결정
	if (MousePointerWidgetClass)
	{
		MousePointerWidget = CreateWidget<UDSMousePointerWidget>(this, MousePointerWidgetClass);
		if (MousePointerWidget)
		{
			MousePointerWidget->AddToViewport(50);
		}
	}

	// 시작 시점의 커서 상태를 확정
	// ChangeInputMode는 같은 모드면 조기 반환하므로 직접 적용
	// IMC는 SetCharacterControl가
	ApplyCursorForMode(CurrentInputMode);
}

void ADSPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
}

void ADSPlayerController::ApplyGameplayMode()
{
	ApplyCursorForMode(EPlayerInputMode::Gameplay);

	ADSCharacterBase* CharacterPlayer = Cast<ADSCharacterBase>(GetPawn());
	if (!CharacterPlayer)
	{
		return;
	}

	auto* Subsystem = GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
	if (!Subsystem)
	{
		return;
	}

	Subsystem->RemoveMappingContext(CinematicInputMappingContext);
	Subsystem->RemoveMappingContext(PasueInputMappingContext);

	if (DefaultInputMappingContext)
	{
		UE_LOG(LogTemp, Warning, TEXT("Adding DefaultInputMappingContext to Subsystem"));
		Subsystem->AddMappingContext(DefaultInputMappingContext, 0);
	}

	CurrentInputMode = EPlayerInputMode::Gameplay;
}

void ADSPlayerController::ApplyCinematicMode()
{
	ApplyCursorForMode(EPlayerInputMode::Cinematic);

	ADSCharacterPlayer* CharacterPlayer = Cast<ADSCharacterPlayer>(GetPawn());
	if (!CharacterPlayer)
	{
		return;
	}

	auto* Subsystem = GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
	if (!Subsystem)
	{
		return;
	}

	Subsystem->RemoveMappingContext(CharacterPlayer->GetDefaultMappingContext());
	Subsystem->RemoveMappingContext(PasueInputMappingContext);

	CurrentInputMode = EPlayerInputMode::Cinematic;
}

void ADSPlayerController::ApplyUIMode()
{
	OnPausePressed();
	ApplyCursorForMode(EPlayerInputMode::UI);

	CurrentInputMode = EPlayerInputMode::UI;
}

void ADSPlayerController::ApplyCursorForMode(EPlayerInputMode Mode)
{
	switch (Mode)
	{
	case EPlayerInputMode::UI:
		// 일시정지 메뉴: 윈도우 커서
		SetInputMode(FInputModeGameAndUI());
		SetShowMouseCursor(true);
		break;

	case EPlayerInputMode::Gameplay:
	case EPlayerInputMode::Cinematic:
		// 커서를 숨겨야 뷰포트가 마우스를 캡처해 카메라 피킹이 가능
		SetInputMode(FInputModeGameOnly());
		SetShowMouseCursor(false);
		break;
	}

	// 커스텀 포인터는 Gameplay에서만
	// 일시정지 = 윈도우 커서
	// 시네마틱 = 둘 다 없음
	if (MousePointerWidget)
	{
		MousePointerWidget->SetPointerEnabled(bUseMousePointer && Mode == EPlayerInputMode::Gameplay);
	}
}

void ADSPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent);
	if (EnhancedInputComponent)
	{
		if (ResumeAction)
		{
			ResumeAction->bTriggerWhenPaused = true;
			EnhancedInputComponent->BindAction(ResumeAction, ETriggerEvent::Started, this, &ADSPlayerController::OnPausePressed);
		}
	}
}

void ADSPlayerController::OnPausePressed()
{
	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	if (LocalPlayer)
	{
		UDSUIManagerSubsystem* UIManager = LocalPlayer->GetSubsystem<UDSUIManagerSubsystem>();
		if (UIManager)
		{
			UIManager->TogglePauseMenu();
		}
	}
}

UInputMappingContext* ADSPlayerController::GetPauseInputMappingContext() const
{
	return PasueInputMappingContext;
}

UInputMappingContext* ADSPlayerController::GetDefaultInputMappingContext() const
{
	return DefaultInputMappingContext;
}

void ADSPlayerController::ChangeInputMode(EPlayerInputMode NewInputMode)
{
	if (CurrentInputMode == NewInputMode)
	{
		return;
	}

	// Gameplay를 떠나면 IMC가 빠져 눌린 입력의 Completed가 오지 않음
	// 누르는 동안 유지되는 상태(보조 공격 충전)가 갇히지 않게 알림
	if (CurrentInputMode == EPlayerInputMode::Gameplay)
	{
		if (ADSCharacterPlayer* CharacterPlayer = Cast<ADSCharacterPlayer>(GetPawn()))
		{
			CharacterPlayer->HandleInputInterrupted();
		}
	}

	switch (NewInputMode)
	{
	case EPlayerInputMode::Gameplay:
		ApplyGameplayMode();
		break;
	case EPlayerInputMode::UI:
		ApplyUIMode();
		break;
	case EPlayerInputMode::Cinematic:
		ApplyCinematicMode();
		break;
	}
}

void ADSPlayerController::ReturnToMainMenu()
{
	if (MainMenuLevel.IsNull())
	{
		UE_LOG(LogTemp, Warning, TEXT("[ADSPlayerController] MainMenuLevel이 지정되지 않았습니다"));
		return;
	}

	UGameplayStatics::OpenLevelBySoftObjectPtr(this, MainMenuLevel);
}

void ADSPlayerController::SetHUDVisible(bool bVisible)
{
	if (PlayerHUDWidget)
	{
		PlayerHUDWidget->SetVisibility(bVisible ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}

EPlayerInputMode ADSPlayerController::GetCurrentInputMode() const
{
	return CurrentInputMode;
}

void ADSPlayerController::DSPointer(int32 bEnable)
{
	bUseMousePointer = (bEnable != 0);

	// 표시 결정은 항상 ApplyCursorForMode 한 곳에서
	ApplyCursorForMode(CurrentInputMode);

	UE_LOG(LogTemp, Log, TEXT("[DSPointer] %s"), bUseMousePointer ? TEXT("On") : TEXT("Off"));
}
