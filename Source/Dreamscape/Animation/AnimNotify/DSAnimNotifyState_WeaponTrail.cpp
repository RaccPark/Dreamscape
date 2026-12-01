// Fill out your copyright notice in the Description page of Project Settings.


#include "Animation/AnimNotify/DSAnimNotifyState_WeaponTrail.h"
#include "Components/DSPlayerCombatComponent.h"

UDSAnimNotifyState_WeaponTrail::UDSAnimNotifyState_WeaponTrail()
{
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(255, 170, 60);
#endif
}

FString UDSAnimNotifyState_WeaponTrail::GetNotifyName_Implementation() const
{
	return TEXT("Weapon Trail");
}

void UDSAnimNotifyState_WeaponTrail::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	if (UDSPlayerCombatComponent* CombatComponent = FindCombatComponent(MeshComp))
	{
		CombatComponent->BeginWeaponTrail(EventReference.GetNotifyInstanceID());
	}
}

void UDSAnimNotifyState_WeaponTrail::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (UDSPlayerCombatComponent* CombatComponent = FindCombatComponent(MeshComp))
	{
		CombatComponent->EndWeaponTrail(EventReference.GetNotifyInstanceID());
	}
}

UDSPlayerCombatComponent* UDSAnimNotifyState_WeaponTrail::FindCombatComponent(USkeletalMeshComponent* MeshComp) const
{
	// 몽타주 에디터 미리보기 액터에는 컴포넌트가 없어 아무 일도 하지 않음
	AActor* Owner = MeshComp ? MeshComp->GetOwner() : nullptr;
	return Owner ? Owner->FindComponentByClass<UDSPlayerCombatComponent>() : nullptr;
}
