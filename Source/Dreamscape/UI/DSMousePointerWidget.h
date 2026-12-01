// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DSMousePointerWidget.generated.h"

/**
 * 인게임 마우스 포인터
 */
UCLASS()
class DREAMSCAPE_API UDSMousePointerWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
	void SetPointerEnabled(bool bEnabled);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	// 바깥
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<class UWidget> SquashBoxWidget;

	// 안쪽
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<class UWidget> PointerImageWidget;

	// 커서가 캐릭터에서 일정 거리 안이면 마지막 각도를 유지
	UPROPERTY(EditAnywhere, Category = "Pointer")
	float DeadZoneRadius = 10.0f;

private:
	// 포인터 갱신 및 필요 시 true
	bool UpdatePointer();

	bool bPointerEnabled = false;
	float LastPointerAngle = 0.f;
};
