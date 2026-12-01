// Fill out your copyright notice in the Description page of Project Settings.


#include "GameMode/DSMainMenuPlayerController.h"
#include "UI/DSMainMenuWidget.h"

void ADSMainMenuPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!MainMenuWidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("[ADSMainMenuPlayerController] MainMenuWidgetClass is Empty!"));
		return;
	}

	MainMenuWidget = CreateWidget<UDSMainMenuWidget>(this, MainMenuWidgetClass);
	if (!MainMenuWidget)
	{
		return;
	}

	MainMenuWidget->AddToViewport();

	// 메뉴는 UI 입력만 받음
	FInputModeUIOnly InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
	SetShowMouseCursor(true);
}
