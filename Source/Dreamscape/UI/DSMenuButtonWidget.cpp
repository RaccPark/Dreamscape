// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/DSMenuButtonWidget.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Animation/WidgetAnimation.h"

void UDSMenuButtonWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	
	if (LabelText)
	{
		LabelText->SetText(Label);

		if (LabelFontSize > 0)
		{
			FSlateFontInfo Font = LabelText->GetFont();
			Font.Size = LabelFontSize;
			LabelText->SetFont(Font);
		}
	}

	if (Button)
	{
		Button->SetIsEnabled(bEnabledInitially);
	}
}

void UDSMenuButtonWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (Button)
	{
		Button->OnClicked.AddUniqueDynamic(this, &UDSMenuButtonWidget::HandleClicked);
		Button->OnHovered.AddUniqueDynamic(this, &UDSMenuButtonWidget::HandleHovered);
		Button->OnUnhovered.AddUniqueDynamic(this, &UDSMenuButtonWidget::HandleUnhovered);
	}

	if (ClickAnim)
	{
		FWidgetAnimationDynamicEvent Finished;
		Finished.BindDynamic(this, &UDSMenuButtonWidget::HandleClickAnimFinished);
		BindToAnimationFinished(ClickAnim, Finished);
	}
}

void UDSMenuButtonWidget::HandleClicked()
{
	if (bClickLocked)
	{
		return;
	}

	// 메뉴가 여기서 자신을 포함한 모든 버튼을 잠금
	OnClickStarted.Broadcast(this);
	BP_OnClicked();

	if (ClickAnim)
	{
		PlayAnimationForward(ClickAnim);
		return;
	}

	OnActivated.Broadcast(this);
}

void UDSMenuButtonWidget::HandleHovered()
{
	// 재생 도중이면 현재 위치에서 방향만 바꿈
	if (HoverAnim)
	{
		PlayAnimationForward(HoverAnim);
	}
	BP_OnHoverStarted();
}

void UDSMenuButtonWidget::HandleUnhovered()
{
	if (HoverAnim)
	{
		PlayAnimationReverse(HoverAnim);
	}
	BP_OnHoverEnded();
}

void UDSMenuButtonWidget::HandleClickAnimFinished()
{
	OnActivated.Broadcast(this);
}
