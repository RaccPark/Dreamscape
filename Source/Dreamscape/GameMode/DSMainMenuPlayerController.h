// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "DSMainMenuPlayerController.generated.h"

/**
 * 메인 메뉴 전용 컨트롤러
 */
UCLASS()
class DREAMSCAPE_API ADSMainMenuPlayerController : public APlayerController
{
	GENERATED_BODY()
	
protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<class UDSMainMenuWidget> MainMenuWidgetClass;

	UPROPERTY()
	TObjectPtr<class UDSMainMenuWidget> MainMenuWidget;
};
