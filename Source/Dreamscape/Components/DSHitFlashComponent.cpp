// Fill out your copyright notice in the Description page of Project Settings.


#include "Components/DSHitFlashComponent.h"
#include "Components/DSVitalityComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkinnedMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Curves/CurveFloat.h"

namespace DSHitFlash
{
	// M_HitFlash의 파라미터 이름과 일치
	const FName ColorParam(TEXT("FlashColor"));
	const FName AlphaParam(TEXT("FlashAlpha"));
}

// Sets default values for this component's properties
UDSHitFlashComponent::UDSHitFlashComponent()
{
	// 반짝이는 동안에만 킴
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	FlashColor = FLinearColor(1.0f, 0.25f, 0.25f, 1.0f);
	Duration = 0.15f;
	MaxOpacity = 0.85f;
	bFadeOut = false;
	bIncludeAttachedActors = false;

	ElapsedTime = 0.0f;
	bFlashing = false;
}

void UDSHitFlashComponent::PlayFlash()
{
	if (!FlashMaterial)
	{
		return;
	}

	if (!FlashMID)
	{
		FlashMID = UMaterialInstanceDynamic::Create(FlashMaterial, this);
	}

	// 색은 매번 넣는다
	// PIE 중 디테일 패널에서 바꾼 값이 다음 피격에 반영
	FlashMID->SetVectorParameterValue(DSHitFlash::ColorParam, FlashColor);

	// 이미 반짝이는 중이면 오버레이는 그대로 두고 시간만 처음으로
	if (!bFlashing)
	{
		ApplyOverlay();
	}

	bFlashing = true;
	ElapsedTime = 0.0f;
	SetFlashAlpha(MaxOpacity);
	SetComponentTickEnabled(true);
}

void UDSHitFlashComponent::StopFlash()
{
	RemoveOverlay();

	bFlashing = false;
	ElapsedTime = 0.0f;
	SetComponentTickEnabled(false);
}


// Called when the game starts
void UDSHitFlashComponent::BeginPlay()
{
	Super::BeginPlay();

	// 플레이어의 UDSPlayerVitalityComponent
	UDSVitalityComponent* Vitality = GetOwner()->FindComponentByClass<UDSVitalityComponent>();
	if (!Vitality)
	{
		UE_LOG(LogTemp, Warning, TEXT("[UDSHitFlashComponent] %s: VitalityComponent가 없습니다."), *GetNameSafe(GetOwner()));
		return;
	}

	// 중복 바인딩 방지
	Vitality->OnDamaged.AddUniqueDynamic(this, &UDSHitFlashComponent::HandleDamaged);
	
}

void UDSHitFlashComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopFlash();

	Super::EndPlay(EndPlayReason);
}

// Called every frame
void UDSHitFlashComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bFlashing)
	{
		SetComponentTickEnabled(false);
		return;
	}

	// 실제 시간으로
	// 히트스톱 동안 월드 시간은 멈추지만 반짝임은 정해진 시간에 꺼짐
	// 반짝임 = 정지 구간
	ElapsedTime += GetWorld()->DeltaRealTimeSeconds;

	const float Normalized = ElapsedTime / Duration;
	if (Normalized >= 1.0f)
	{
		StopFlash();
		return;
	}

	// 깜빡임: 시간만 재고 밝기는 그대로
	if (!bFadeOut)
	{
		return;
	}

	const float Strength = FadeCurve ? FadeCurve->GetFloatValue(Normalized) : 1.0f - Normalized;
	SetFlashAlpha(MaxOpacity * FMath::Clamp(Strength, 0.0f, 1.0f));
}

void UDSHitFlashComponent::HandleDamaged(const FDSDamageInfo& DamageInfo)
{
	// 피해 종류와 무관하게 반짝임
	// 경직이 없는 보조 공격도
	PlayFlash();
}

void UDSHitFlashComponent::ApplyOverlay()
{
	ActiveTargets.Reset();

	TArray<UMeshComponent*> Meshes;
	CollectMeshes(GetOwner(), Meshes);

	if (bIncludeAttachedActors)
	{
		TArray<AActor*> AttachedActors;
		GetOwner()->GetAttachedActors(AttachedActors, true, true);

		for (const AActor* Attached : AttachedActors)
		{
			CollectMeshes(Attached, Meshes);
		}
	}

	for (UMeshComponent* Mesh : Meshes)
	{
		FFlashTarget& Target = ActiveTargets.AddDefaulted_GetRef();
		Target.Mesh = Mesh;
		Target.PreviousOverlay = Mesh->GetOverlayMaterial();

		Mesh->SetOverlayMaterial(FlashMID);
	}
}

void UDSHitFlashComponent::RemoveOverlay()
{
	for (const FFlashTarget& Target : ActiveTargets)
	{
		UMeshComponent* Mesh = Target.Mesh.Get();

		// 그사이 다른 쪽이 오버레이를 바꿨으면 건드리지 않음
		if (Mesh && Mesh->GetOverlayMaterial() == FlashMID)
		{
			Mesh->SetOverlayMaterial(Target.PreviousOverlay.Get());
		}
	}

	ActiveTargets.Reset();
}

void UDSHitFlashComponent::CollectMeshes(const AActor* Actor, TArray<UMeshComponent*>& OutMeshes) const
{
	if (!Actor)
	{
		return;
	}

	TArray<UMeshComponent*> Components;
	Actor->GetComponents<UMeshComponent>(Components);

	for (UMeshComponent* Mesh : Components)
	{
		// UWidgetComponent도 UMeshComponent라 걸러낸다
		if (Mesh->IsA<UStaticMeshComponent>() || Mesh->IsA<USkinnedMeshComponent>())
		{
			OutMeshes.Add(Mesh);
		}
	}
}

void UDSHitFlashComponent::SetFlashAlpha(float Alpha)
{
	if (FlashMID)
	{
		FlashMID->SetScalarParameterValue(DSHitFlash::AlphaParam, Alpha);
	}
}


