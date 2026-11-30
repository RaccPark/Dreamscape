// Fill out your copyright notice in the Description page of Project Settings.


#include "Animation/AnimNotify/DSAnimNotifyState_Hitbox.h"
#include "Animation/AnimNotifyLibrary.h"
#include "Components/DSHitboxComponent.h"

#if WITH_EDITOR
#include "PrimitiveDrawInterface.h"
#include "Animation/AnimSingleNodeInstance.h"
#endif

namespace DSHitboxPreview
{
	// 캐릭터 BP는 보통 메시를 Yaw -90으로 붙인다. 미리보기 메시는 회전 없이 놓이므로 되돌려 정면(+X)을 맞춘다
	constexpr float MeshForwardYaw = 90.0f;

	// 공격 대상 기준 범위를 미리보기에서 그릴 위치 (보스 정면 거리)
	constexpr float TargetDistance = 400.0f;
}

UDSAnimNotifyState_Hitbox::UDSAnimNotifyState_Hitbox()
{
	WarningTime = 0.5f;

#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(255, 80, 80);
#endif
}

FString UDSAnimNotifyState_Hitbox::GetNotifyName_Implementation() const
{
	const FString ShapeName = StaticEnum<EDSHitShapeType>()->GetDisplayNameTextByValue(static_cast<int64>(Shape.ShapeType)).ToString();
	return FString::Printf(TEXT("Hitbox %s (Warning %.2f)"), *ShapeName, WarningTime);
}

void UDSAnimNotifyState_Hitbox::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	UDSHitboxComponent* HitboxComponent = FindHitboxComponent(MeshComp);
	if (!HitboxComponent)
	{
		return;
	}

	if (WarningTime >= TotalDuration)
	{
		UE_LOG(LogTemp, Warning, TEXT("[UDSAnimNotifyState_Hitbox] %s: 경고 시간(%.2f)이 구간 길이(%.2f) 이상이라 판정이 나지 않습니다."), *GetNameSafe(Animation), WarningTime, TotalDuration);
	}

	HitboxComponent->OpenWindow(EventReference.GetNotifyInstanceID(), Shape, WarningTime, ColorOverride);
}

void UDSAnimNotifyState_Hitbox::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
	UDSHitboxComponent* HitboxComponent = FindHitboxComponent(MeshComp);
	if (!HitboxComponent)
	{
		return;
	}

	// FrameDeltaTime은 몽타주 재생 속도가 곱해지지 않은 실제 초
	// 애니메이션 시간으로 재야 배속이 올라도 휘두르는 타이밍과 경고가 맞음
	const float ElapsedTime = UAnimNotifyLibrary::GetCurrentAnimationNotifyStateTime(EventReference);
	HitboxComponent->TickWindow(EventReference.GetNotifyInstanceID(), ElapsedTime);
}

void UDSAnimNotifyState_Hitbox::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	UDSHitboxComponent* HitboxComponent = FindHitboxComponent(MeshComp);
	if (!HitboxComponent)
	{
		return;
	}

	HitboxComponent->CloseWindow(EventReference.GetNotifyInstanceID());
}

#if WITH_EDITOR
void UDSAnimNotifyState_Hitbox::DrawInEditor(FPrimitiveDrawInterface* PDI, USkeletalMeshComponent* MeshComp, const UAnimSequenceBase* Animation, const FAnimNotifyEvent& NotifyEvent) const
{
	if (!PDI || !MeshComp)
	{
		return;
	}

	// 엔진은 시간과 상관없이 모든 노티파이에 대해 매 프레임 부른다
	// 현재 스크럽 시간이 이 구간 안일 때만 그린다
	const UAnimSingleNodeInstance* PreviewInstance = MeshComp->GetSingleNodeInstance();
	if (!PreviewInstance)
	{
		return;
	}

	const float CurrentTime = PreviewInstance->GetCurrentTime();
	const float StartTime = NotifyEvent.GetTriggerTime();
	if (CurrentTime < StartTime || CurrentTime > NotifyEvent.GetEndTriggerTime())
	{
		return;
	}

	// PIE 디버그
	const bool bJudgingPreview = (CurrentTime - StartTime >= WarningTime);
	const FLinearColor Color = ColorOverride.bOverride
		? (bJudgingPreview ? ColorOverride.ActiveColor : ColorOverride.WarningColor)
		: (bJudgingPreview ? FLinearColor::Red : FLinearColor::Yellow);

	// 미리보기 기준점: 메시 원점(발 밑) + 정면 보정
	const FTransform MeshTransform = MeshComp->GetComponentTransform();
	const float BasisYaw = MeshTransform.Rotator().Yaw + DSHitboxPreview::MeshForwardYaw;
	FVector BasisLocation = MeshTransform.GetLocation();

	if (Shape.Basis == EDSHitBasis::Socket && MeshComp->DoesSocketExist(Shape.SocketName))
	{
		const FVector SocketLocation = MeshComp->GetSocketLocation(Shape.SocketName);
		BasisLocation.X = SocketLocation.X;
		BasisLocation.Y = SocketLocation.Y;
	}
	else if (Shape.Basis == EDSHitBasis::Target)
	{
		// 미리보기에는 대상이 없으므로 보스 정면 일정 거리에 대상이 있다고 보고 그림
		BasisLocation += FRotator(0.0f, BasisYaw, 0.0f).Vector() * DSHitboxPreview::TargetDistance;
	}

	const FTransform ShapeWorld = Shape.MakeWorldTransform(FTransform(FRotator(0.0f, BasisYaw, 0.0f), BasisLocation));

	TArray<FVector> Outline;
	Shape.GetOutline(ShapeWorld, Outline);

	for (int32 Index = 1; Index < Outline.Num(); ++Index)
	{
		PDI->DrawLine(Outline[Index - 1], Outline[Index], Color, SDPG_Foreground, 2.0f);
	}
}
#endif

UDSHitboxComponent* UDSAnimNotifyState_Hitbox::FindHitboxComponent(USkeletalMeshComponent* MeshComp) const
{
	if (!MeshComp)
	{
		return nullptr;
	}

	AActor* Owner = MeshComp->GetOwner();
	if (!Owner)
	{
		return nullptr;
	}

	return Owner->FindComponentByClass<UDSHitboxComponent>();
}
