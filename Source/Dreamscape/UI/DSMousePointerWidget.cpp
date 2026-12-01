// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/DSMousePointerWidget.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "Camera/PlayerCameraManager.h"

#include "Character/DSCharacterPlayer.h"
#include "Components/DSPlayerVitalityComponent.h"

void UDSMousePointerWidget::SetPointerEnabled(bool bEnabled)
{
	bPointerEnabled = bEnabled;

	// 위젯 전체를 접으면 틱도 정지
	// 다시 켜는 건 PlayerController
	SetVisibility(bEnabled ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void UDSMousePointerWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// 첫 갱신 전에 잠깐 보이는 것 방지
	if (SquashBoxWidget)
	{
		SquashBoxWidget->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UDSMousePointerWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!bPointerEnabled || !SquashBoxWidget || !PointerImageWidget)
	{
		return;
	}

	// 사망 등으로 숨길 때는 안쪽만 접음
	// 위젯 자체를 접으면 틱이 멈춰 스스로 다시 켤 수 없음
	const bool bShow = UpdatePointer();
	SquashBoxWidget->SetVisibility(bShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

bool UDSMousePointerWidget::UpdatePointer()
{
	APlayerController* PlayerController = GetOwningPlayer();
	if (!PlayerController || !PlayerController->PlayerCameraManager)
	{
		return false;
	}

	ADSCharacterPlayer* Player = Cast<ADSCharacterPlayer>(PlayerController->GetPawn());
	if (!Player)
	{
		return false;
	}

	// 사망 to 리스폰 동안 숨김
	// Respawn이 Vitality를 다시 초기화하면 자동 복귀
	if (const UDSPlayerVitalityComponent* Vitality = Player->GetVitalityComponent())
	{
		if (Vitality->IsDead())
		{
			return false;
		}
	}

	// 창 포커스를 잃는 등 커서 위치가 없으면 숨김
	float MouseX = 0.f;
	float MouseY = 0.f;
	if (!PlayerController->GetMousePosition(MouseX, MouseY))
	{
		return false;
	}

	// 실제 렌더 카메라 회전
	// GetCameraYaw()는 보간 전 목표값이라 회전 도중 화면과 어긋남
	const FRotator CameraRotation = PlayerController->PlayerCameraManager->GetCameraRotation();

	// 공격(RotateCharacterToMouseCursor)과 같은 계산
	// 커서 광선 ∩ 캐릭터 높이 평면 = 가상 바닥 위 지점
	FVector RayOrigin;
	FVector RayDirection;
	if (PlayerController->DeprojectScreenPositionToWorld(MouseX, MouseY, RayOrigin, RayDirection) && !FMath::IsNearlyZero(RayDirection.Z))
	{
		const FVector PlayerLocation = Player->GetActorLocation();
		const float T = (PlayerLocation.Z - RayOrigin.Z) / RayDirection.Z;
		FVector ToCursor = (RayOrigin + RayDirection * T) - PlayerLocation;
		ToCursor.Z = 0.f;

		// 커서가 캐릭터 위면 각도가 튀므로 마지막 각도 유지
		if (ToCursor.SizeSquared2D() > FMath::Square(DeadZoneRadius))
		{
			// 카메라 기준 성분
			// 카메라가 돌아도 화면상 포인터는 그대로
			const FRotator CameraYawOnly(0.f, CameraRotation.Yaw, 0.f);
			const FRotationMatrix CameraMatrix(CameraYawOnly);
			const float Right = FVector::DotProduct(ToCursor, CameraMatrix.GetUnitAxis(EAxis::Y));
			const float Forward = FVector::DotProduct(ToCursor, CameraMatrix.GetUnitAxis(EAxis::X));

			// UMG는 Y가 아래쪽이라 Forward(화면 위)를 뒤집음
			// 0도 = 오른쪽
			LastPointerAngle = FMath::RadiansToDegrees(FMath::Atan2(-Forward, Right));
		}
	}

	// 바닥은 화면에 카메라 앞쪽 축만 sin(abs(pitch)배로 눌려 찍힌다
	const float Squash = FMath::Abs(FMath::Sin(FMath::DegreesToRadians(CameraRotation.Pitch)));

	// 바깥: 이동 + 화면 세로 누르기
	// 안쪽: 바닥 위 회전
	// 한 위젯에 둘 다 주면 Scale이 회전보다 먼저 적용돼 스프라이트 자기 축으로 눌림
	FWidgetTransform SquashTransform;
	SquashTransform.Translation = UWidgetLayoutLibrary::GetMousePositionOnViewport(this);
	SquashTransform.Scale = FVector2D(1.f, Squash);
	SquashBoxWidget->SetRenderTransform(SquashTransform);

	PointerImageWidget->SetRenderTransformAngle(LastPointerAngle);

	return true;
}
