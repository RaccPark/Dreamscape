// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/DSMainMenuWidget.h"
#include "UI/DSMenuButtonWidget.h"
#include "Components/Image.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Subsystem/DSProgressSubsystem.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"

void UDSMainMenuWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	// 디자이너 미리보기에서도 바로 전환
	const bool bUseImage = (TitleTexture != nullptr);

	if (TitleImage)
	{
		if (bUseImage)
		{
			// 크기는 브러시가 아니라 레이아웃이 결정
			TitleImage->SetBrushFromTexture(TitleTexture, false);
		}
		TitleImage->SetVisibility(bUseImage ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	if (TitleText)
	{
		TitleText->SetVisibility(bUseImage ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
}

void UDSMainMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	for (UDSMenuButtonWidget* MenuButton : GetMenuButtons())
	{
		MenuButton->OnClickStarted.AddUObject(this, &UDSMainMenuWidget::HandleButtonClickStarted);
		MenuButton->OnActivated.AddUObject(this, &UDSMainMenuWidget::HandleButtonActivated);
	}

	if (FadeOverlay)
	{
		FadeOverlay->SetRenderOpacity(0.f);
	}
}

void UDSMainMenuWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!bFadingOut)
	{
		return;
	}

	FadeElapsed += InDeltaTime;
	const float Alpha = (StartFadeOutTime > 0.f) ? FMath::Clamp(FadeElapsed / StartFadeOutTime, 0.f, 1.f) : 1.f;

	if (FadeOverlay)
	{
		FadeOverlay->SetRenderOpacity(Alpha);
	}

	if (Alpha >= 1.f)
	{
		bFadingOut = false;
		ExecuteStart();
	}
}

TArray<class UDSMenuButtonWidget*> UDSMainMenuWidget::GetMenuButtons() const
{
	TArray<UDSMenuButtonWidget*> Result;
	for (UDSMenuButtonWidget* MenuButton : { StartButton.Get(), LoadButton.Get(), SettingsButton.Get(), ExitButton.Get() })
	{
		if (MenuButton)
		{
			Result.Add(MenuButton);
		}
	}
	return Result;
}

void UDSMainMenuWidget::SetButtonsLocked(bool bLocked)
{
	for (UDSMenuButtonWidget* MenuButton : GetMenuButtons())
	{
		MenuButton->SetClickLocked(bLocked);
	}
}

void UDSMainMenuWidget::HandleButtonClickStarted(UDSMenuButtonWidget* Button)
{
	// 클릭 애니메이션, 페이드 중 다른 버튼 차단
	SetButtonsLocked(true);
}

void UDSMainMenuWidget::HandleButtonActivated(UDSMenuButtonWidget* Button)
{
	if (Button == StartButton)
	{
		BeginStartFadeOut();
	}
	else if (Button == ExitButton)
	{
		UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
	}
	else
	{
		// Load, Settings: 기능 추가 전
		SetButtonsLocked(false);
	}
}

void UDSMainMenuWidget::BeginStartFadeOut()
{
	if (StartLevel.IsNull())
	{
		UE_LOG(LogTemp, Warning, TEXT("[UDSMainMenuWidget] StartLevel is Empty!"));
		SetButtonsLocked(false);
		return;
	}

	FadeElapsed = 0.f;
	bFadingOut = true;
}

void UDSMainMenuWidget::ExecuteStart()
{
	// ResetProgress가 입구 태그, 도착 페이드 플래그도 지움
	if (UDSProgressSubsystem* Progress = GetGameInstance()->GetSubsystem<UDSProgressSubsystem>())
	{
		Progress->ResetProgress();
		Progress->SetPendingEntryTag(StartEntryTag);
		Progress->SetArrivalFadePending();	// 도착 레벨의 HandlePlayerArrived가 페이드 인
	}

	// 실제 레벨 이동은 다음 프레임
	// 완전히 검은 프레임이 한 번 그려진 뒤 로딩
	UGameplayStatics::OpenLevelBySoftObjectPtr(this, StartLevel);
}
