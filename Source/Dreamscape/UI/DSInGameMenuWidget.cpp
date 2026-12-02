// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/DSInGameMenuWidget.h"
#include "Components/WidgetSwitcher.h"
#include "Components/Button.h"
#include "GameMode/DSPlayerController.h"

void UDSInGameMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (WidgetSwitcher)
	{
		SwitchWidget(EPauseMenuType::PMT_Weapon);
	}

	if (MainMenuButton)
	{
		MainMenuButton->OnClicked.AddUniqueDynamic(this, &UDSInGameMenuWidget::HandleMainMenuClicked);
	}
}

void UDSInGameMenuWidget::HandleMainMenuClicked()
{
	if (ADSPlayerController* PC = Cast<ADSPlayerController>(GetOwningPlayer()))
	{
		PC->ReturnToMainMenu();
	}
}

void UDSInGameMenuWidget::SwitchWidget(EPauseMenuType MenuType)
{
	if (WidgetSwitcher)
	{
		WidgetSwitcher->SetActiveWidgetIndex(static_cast<int32>(MenuType));
	}
}
