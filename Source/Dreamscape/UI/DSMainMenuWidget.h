// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DSMainMenuWidget.generated.h"

/**
 * 메인 메뉴 화면
 */
UCLASS()
class DREAMSCAPE_API UDSMainMenuWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<class UDSMenuButtonWidget> StartButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<class UDSMenuButtonWidget> LoadButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<class UDSMenuButtonWidget> SettingsButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<class UDSMenuButtonWidget> ExitButton;

	// 화면 전체를 덮는 검은 이미지
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<class UImage> FadeOverlay;

	// Start로 이동할 레벨
	UPROPERTY(EditAnywhere, Category = "MainMenu")
	TSoftObjectPtr<UWorld> StartLevel;

	// 도착 레벨에서 고를 PlayerStart의 태그
	// 비우면 기본 PlayerStart
	UPROPERTY(EditAnywhere, Category = "MainMenu")
	FName StartEntryTag;

	UPROPERTY(EditAnywhere, Category = "MainMenu", meta = (ClampMin = "0.0"))
	float StartFadeOutTime = 0.5f;

private:
	TArray<class UDSMenuButtonWidget*> GetMenuButtons() const;
	void SetButtonsLocked(bool bLocked);

	void HandleButtonClickStarted(class UDSMenuButtonWidget* Button);
	void HandleButtonActivated(class UDSMenuButtonWidget* Button);

	void BeginStartFadeOut();
	void ExecuteStart();

	bool bFadingOut = false;
	float FadeElapsed = 0.f;
	
};
