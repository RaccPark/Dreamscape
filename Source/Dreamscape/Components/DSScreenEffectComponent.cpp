// Fill out your copyright notice in the Description page of Project Settings.

#include "Components/DSScreenEffectComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Subsystem/DSHitStopSubsystem.h"
#include "Components/DSVitalityComponent.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace DSHitVignette
{
	// M_PP_HitVignette의 파라미터 이름과 일치
	const FName ColorParam(TEXT("VignetteColor"));
	const FName IntensityParam(TEXT("Intensity"));
	const FName RadiusParam(TEXT("Radius"));
	const FName SoftnessParam(TEXT("Softness"));
}

float UDSScreenEffectComponent::GlobalShakeScale = 1.0f;
bool UDSScreenEffectComponent::bHitStopEnabled = true;

UDSScreenEffectComponent::UDSScreenEffectComponent()
{
	// 비네팅이 재생되는 동안에만 켬
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	PlayerHitStop.bEnabled = true;
	PlayerHitStop.Duration = 0.1f;

	VignetteColor = FLinearColor(0.2f, 0.0f, 0.02f, 1.0f);
	VignettePeakIntensity = 0.6f;
	VignetteDuration = 0.4f;
	VignetteRadius = 0.45f;
	VignetteSoftness = 0.35f;
}

void UDSScreenEffectComponent::PlayCameraShake(const FDSCameraShakeSettings& Settings)
{
	if (!Settings.bEnabled || !Settings.ShakeClass)
	{
		return;
	}

	const float FinalScale = Settings.Scale * GlobalShakeScale;
	if (FinalScale <= 0.0f)
	{
		return;
	}

	if (APlayerCameraManager* CameraManager = GetCameraManager())
	{
		CameraManager->StartCameraShake(Settings.ShakeClass, FinalScale);
	}
}

void UDSScreenEffectComponent::PlayHitStop(const FDSHitStopSettings& Settings)
{
	if (!bHitStopEnabled || !Settings.bEnabled || Settings.Duration <= 0.0f)
	{
		return;
	}

	if (UDSHitStopSubsystem* HitStop = GetWorld()->GetSubsystem<UDSHitStopSubsystem>())
	{
		HitStop->RequestHitStop(Settings.Duration, Settings.TimeDilation);
	}
}

void UDSScreenEffectComponent::PlayVignette()
{
	if (!VignetteMID)
	{
		return;
	}

	// PIE 중 디테일 패널에서 바꾼 값이 다음 피격에 반영
	VignetteMID->SetVectorParameterValue(DSHitVignette::ColorParam, VignetteColor);
	VignetteMID->SetScalarParameterValue(DSHitVignette::RadiusParam, VignetteRadius);
	VignetteMID->SetScalarParameterValue(DSHitVignette::SoftnessParam, VignetteSoftness);

	// 연속 피격은 누적하지 않고 피크부터 다시
	VignetteElapsed = 0.0f;
	SetVignetteIntensity(VignettePeakIntensity);
	SetComponentTickEnabled(true);
}

void UDSScreenEffectComponent::ClearVignette()
{
	SetVignetteIntensity(0.0f);
	SetComponentTickEnabled(false);
}

void UDSScreenEffectComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// 실제 시간
	// 히트스톱 중에도 비네팅은 보이고 정해진 시간에 사라짐
	VignetteElapsed += GetWorld()->DeltaRealTimeSeconds;

	const float Normalized = VignetteElapsed / VignetteDuration;
	if (Normalized >= 1.0f)
	{
		ClearVignette();
		return;
	}

	SetVignetteIntensity(VignettePeakIntensity * (1.0f - Normalized));
}

void UDSScreenEffectComponent::BeginPlay()
{
	Super::BeginPlay();

	// 플레이어 피격
	if (UDSVitalityComponent* Vitality = GetOwner()->FindComponentByClass<UDSVitalityComponent>())
	{
		Vitality->OnDamaged.AddUniqueDynamic(this, &UDSScreenEffectComponent::HandleOwnerDamaged);
	}

	// 비네팅 MID를 카메라 포스트프로세스에 붙임
	// 쉬는 동안 가중치 0 -> 패스 생략
	CachedCamera = GetOwner()->FindComponentByClass<UCameraComponent>();
	if (CachedCamera && VignetteMaterial && VignetteBlendableIndex == INDEX_NONE)
	{
		VignetteMID = UMaterialInstanceDynamic::Create(VignetteMaterial, this);
		VignetteBlendableIndex = CachedCamera->PostProcessSettings.WeightedBlendables.Array.Add(FWeightedBlendable(0.0f, VignetteMID));
	}
}

APlayerCameraManager* UDSScreenEffectComponent::GetCameraManager() const
{
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	const APlayerController* PlayerController = OwnerPawn ? Cast<APlayerController>(OwnerPawn->GetController()) : nullptr;

	return PlayerController ? PlayerController->PlayerCameraManager : nullptr;
}

void UDSScreenEffectComponent::HandleOwnerDamaged(const FDSDamageInfo& DamageInfo)
{
	PlayCameraShake(PlayerHitShake);
	PlayHitStop(PlayerHitStop);
	PlayVignette();

	// 추후 사운드 이펙트
}

void UDSScreenEffectComponent::SetVignetteIntensity(float Intensity)
{
	if (!VignetteMID)
	{
		return;
	}

	VignetteMID->SetScalarParameterValue(DSHitVignette::IntensityParam, Intensity);

	// 0이면 가중치도 0 → 포스트프로세스 패스 자체를 건너뜀
	if (CachedCamera && CachedCamera->PostProcessSettings.WeightedBlendables.Array.IsValidIndex(VignetteBlendableIndex))
	{
		CachedCamera->PostProcessSettings.WeightedBlendables.Array[VignetteBlendableIndex].Weight = Intensity > 0.0f ? 1.0f : 0.0f;
	}
}
