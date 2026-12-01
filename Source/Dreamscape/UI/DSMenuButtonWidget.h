// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DSMenuButtonWidget.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FOnMenuButtonEvent, class UDSMenuButtonWidget*);

/**
 *  메뉴에서 재사용하는 버튼
 */
UCLASS(Abstract)
class DREAMSCAPE_API UDSMenuButtonWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 클릭 직후
	// 메뉴가 입력을 잠그는 시점
	FOnMenuButtonEvent OnClickStarted;

	// 실제 동작 시점
	FOnMenuButtonEvent OnActivated;

	void SetClickLocked(bool bLocked) { bClickLocked = bLocked; }

protected:
	// PreConstruct는 디자이너에서도 돌아서 인스턴스 설정이 미리보기에 바로 보임
	virtual void NativePreConstruct() override;
	virtual void NativeOnInitialized() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<class UButton> Button;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<class UTextBlock> LabelText;

	// 버튼 글자
	// 인스턴스마다 지정
	UPROPERTY(EditAnywhere, Category = "MenuButton")
	FText Label;

	// 0이면 WBP_MenuButton의 기본 크기
	UPROPERTY(EditAnywhere, Category = "MenuButton", meta = (ClampMin = "0"))
	int32 LabelFontSize = 0;

	// 끄면 비활성
	// 호버, 클릭 무반응, 흐리게
	// 기능이 생기면 체크만 켠다
	UPROPERTY(EditAnywhere, Category = "MenuButton")
	bool bEnabledInitially = true;

	// 애니메이션
	UPROPERTY(Transient, meta = (BindWidgetAnimOptional))
	TObjectPtr<class UWidgetAnimation> HoverAnim;

	UPROPERTY(Transient, meta = (BindWidgetAnimOptional))
	TObjectPtr<class UWidgetAnimation> ClickAnim;

	// 애니메이션 외 연출을 BP에서 넣는 훅
	UFUNCTION(BlueprintImplementableEvent, Category = "MenuButton", meta = (DisplayName = "On Hover Started"))
	void BP_OnHoverStarted();

	UFUNCTION(BlueprintImplementableEvent, Category = "MenuButton", meta = (DisplayName = "On Hover Ended"))
	void BP_OnHoverEnded();

	UFUNCTION(BlueprintImplementableEvent, Category = "MenuButton", meta = (DisplayName = "On Clicked"))
	void BP_OnClicked();

private:
	UFUNCTION()
	void HandleClicked();

	UFUNCTION()
	void HandleHovered();

	UFUNCTION()
	void HandleUnhovered();

	UFUNCTION()
	void HandleClickAnimFinished();

	bool bClickLocked = false;
};
