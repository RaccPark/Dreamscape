// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "DSPlayerController.generated.h"

/**
 * 
 */
UENUM(BlueprintType)
enum class EPlayerInputMode : uint8
{
	Gameplay    UMETA(DisplayName = "Gameplay"),	// 일반 조작
	Cinematic   UMETA(DisplayName = "Cinematic"),   // 카메라 연출 - 입력 차단
	UI          UMETA(DisplayName = "UI"),          // UI만 입력
};

UCLASS()
class DREAMSCAPE_API ADSPlayerController : public APlayerController
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UInputMappingContext> PasueInputMappingContext;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Input, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UInputMappingContext> DefaultInputMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UInputMappingContext> CinematicInputMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UInputAction> ResumeAction;

	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<class UDSPlayerHUDWidget> PlayerHUDWidgetClass;

	UPROPERTY()
	TObjectPtr<class UDSPlayerHUDWidget> PlayerHUDWidget;

	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<class UDSMousePointerWidget> MousePointerWidgetClass;

	UPROPERTY()
	TObjectPtr<class UDSMousePointerWidget> MousePointerWidget;

	// 커스텀 포인터 사용 여부
	// BP_PlayerController에서 편집
	UPROPERTY(EditAnywhere, Category = "UI")
	bool bUseMousePointer = true;

	EPlayerInputMode CurrentInputMode = EPlayerInputMode::Gameplay;

	void ApplyGameplayMode();
	void ApplyCinematicMode();
	void ApplyUIMode();

	// 커서 표시와 Slate 입력 모드를 모드별로 결정하는 유일한 곳
	// 다른 클래스는 bShowMouseCursor / SetInputMode를 직접 건드리지 않는다
	void ApplyCursorForMode(EPlayerInputMode Mode);

	UPROPERTY(EditAnywhere, Category = "Level")
	TSoftObjectPtr<UWorld> MainMenuLevel;

protected:
	void SetupInputComponent() override;

public:
	void OnPausePressed();

	class UInputMappingContext* GetPauseInputMappingContext() const;
	class UInputMappingContext* GetDefaultInputMappingContext() const;

	UFUNCTION()
	void ChangeInputMode(EPlayerInputMode NewInputMode);

	// 일시정지 메뉴 버튼
	// 엔딩이 호출
	UFUNCTION(BlueprintCallable, Category = "Level")
	void ReturnToMainMenu();

	void SetHUDVisible(bool bVisible);

	EPlayerInputMode GetCurrentInputMode() const;

	// PIE 콘솔
	// DSPointer 0 or 1
	UFUNCTION(Exec)
	void DSPointer(int32 bEnable);

};
