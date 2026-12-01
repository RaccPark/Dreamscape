// Fill out your copyright notice in the Description page of Project Settings.


#include "GameMode/DSMainMenuGameMode.h"
#include "GameMode/DSMainMenuPlayerController.h"

ADSMainMenuGameMode::ADSMainMenuGameMode()
{
	DefaultPawnClass = nullptr;

	PlayerControllerClass = ADSMainMenuPlayerController::StaticClass();
}

bool ADSMainMenuGameMode::PlayerCanRestart_Implementation(APlayerController* Player)
{
	return false;
}
