// Fill out your copyright notice in the Description page of Project Settings.


#include "Components/DSHitboxComponent.h"
#include "Components/DSVitalityComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/DecalComponent.h"

#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Interface/DSDamageableInterface.h"
#include "Types/DSDamageTypes.h"
#include "Materials/MaterialInstanceDynamic.h"

#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Controller/DSEnemyAIController.h"

bool UDSHitboxComponent::bDrawDebug = false;

UDSHitboxComponent::UDSHitboxComponent()
{
	// 판정은 노티파이 틱
	// 자체 틱 필요 X
	PrimaryComponentTick.bCanEverTick = false;

	BaseDamage = 0.0f;
	bHitboxEnabled = true;

	DefaultWarningColor = FLinearColor(1.0f, 0.6f, 0.0f, 1.0f);
	DefaultActiveColor = FLinearColor(1.0f, 0.05f, 0.0f, 1.0f);
	WarningDecalHalfDepth = 100.0f;
}

void UDSHitboxComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CloseAllWindows();

	Super::EndPlay(EndPlayReason);
}

void UDSHitboxComponent::OpenWindow(int32 WindowId, const FDSHitShape& Shape, float WarningTime, const FDSHitboxColorOverride& ColorOverride)
{
	if (!bHitboxEnabled)
	{
		return;
	}

	// 같은 ID가 닫히기 전에 다시 열리면 새로 연 쪽으로 덮음
	// 이전 데칼은 제거
	FHitboxWindow* Window = FindWindow(WindowId);
	if (Window)
	{
		DestroyWarningDecal(*Window);
	}
	else
	{
		Window = &ActiveWindows.AddDefaulted_GetRef();
	}

	Window->Id = WindowId;
	Window->Shape = Shape;
	// 고정 모드
	// 경고가 뜬 순간의 위치, 방향에 남는다
	Window->WorldTransform = Shape.MakeWorldTransform(GetBasisTransform(Shape));
	Window->WarningTime = FMath::Max(0.0f, WarningTime);
	Window->bHasHit = false;
	Window->bJudging = false;
	Window->WarningColor = ColorOverride.bOverride ? ColorOverride.WarningColor : DefaultWarningColor;
	Window->ActiveColor = ColorOverride.bOverride ? ColorOverride.ActiveColor : DefaultActiveColor;

	CreateWarningDecal(*Window);
	SetWarningDecalColor(*Window, Window->WarningColor);
}

void UDSHitboxComponent::TickWindow(int32 WindowId, float ElapsedTime)
{
	FHitboxWindow* Window = FindWindow(WindowId);
	if (!Window)
	{
		return;
	}

	// 따라감 모드: 매 틱 기준점을 다시 잰다. 공격 대상 기준은 항상 고정
	if (Window->Shape.bFollowBasis && Window->Shape.Basis != EDSHitBasis::Target)
	{
		Window->WorldTransform = Window->Shape.MakeWorldTransform(GetBasisTransform(Window->Shape));

		UpdateWarningDecal(*Window);
	}

	const bool bJudging = ElapsedTime >= Window->WarningTime;
	// 경고 -> 판정 전환 순간에 한 번만 색을 바꾼다
	if (bJudging && !Window->bJudging)
	{
		Window->bJudging = true;
		SetWarningDecalColor(*Window, Window->ActiveColor);
	}

	if (bDrawDebug)
	{
		// 경고 노랑, 판정 빨강, 이미 맞힌 창 회색
		const FColor Color = !bJudging ? FColor::Yellow : (Window->bHasHit ? FColor::Silver : FColor::Red);
		Window->Shape.DrawDebug(GetWorld(), Window->WorldTransform, Color);
	}

	if (bJudging && !Window->bHasHit)
	{
		TryHitPlayer(*Window);
	}
}

void UDSHitboxComponent::CloseWindow(int32 WindowId)
{
	for (int32 Index = ActiveWindows.Num() - 1; Index >= 0; --Index)
	{
		if (ActiveWindows[Index].Id == WindowId)
		{
			DestroyWarningDecal(ActiveWindows[Index]);
			ActiveWindows.RemoveAt(Index);
		}
	}
}

void UDSHitboxComponent::CloseAllWindows()
{
	for (FHitboxWindow& Window : ActiveWindows)
	{
		DestroyWarningDecal(Window);
	}

	ActiveWindows.Empty();
}

void UDSHitboxComponent::SetHitboxEnabled(bool bEnabled)
{
	bHitboxEnabled = bEnabled;

	if (!bHitboxEnabled)
	{
		CloseAllWindows();
	}
}

UDSHitboxComponent::FHitboxWindow* UDSHitboxComponent::FindWindow(int32 WindowId)
{
	return ActiveWindows.FindByPredicate([WindowId](const FHitboxWindow& Window)
		{
			return Window.Id == WindowId;
		});
}

FTransform UDSHitboxComponent::GetBasisTransform(const FDSHitShape& Shape) const
{
	const ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner());
	if (!OwnerCharacter)
	{
		return GetOwner() ? GetOwner()->GetActorTransform() : FTransform::Identity;
	}

	FVector BasisLocation = OwnerCharacter->GetActorLocation();
	BasisLocation.Z -= OwnerCharacter->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	float BasisYaw = OwnerCharacter->GetActorRotation().Yaw;

	switch (Shape.Basis)
	{
	case EDSHitBasis::Socket:
	{
		const USkeletalMeshComponent* Mesh = OwnerCharacter->GetMesh();
		if (Mesh && Mesh->DoesSocketExist(Shape.SocketName))
		{
			const FVector SocketLocation = Mesh->GetSocketLocation(Shape.SocketName);
			BasisLocation.X = SocketLocation.X;
			BasisLocation.Y = SocketLocation.Y;
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("[UDSHitboxComponent] 소켓 %s가 없어 보스 발밑을 기준으로 씁니다."), *Shape.SocketName.ToString());
		}
		break;
	}

	case EDSHitBasis::Target:
	{
		const AActor* Target = FindAttackTarget();
		if (!Target)
		{
			UE_LOG(LogTemp, Warning, TEXT("[UDSHitboxComponent] 공격 대상이 없어 보스 발밑을 기준으로 씁니다."));
			break;
		}

		FVector TargetLocation = Target->GetActorLocation();
		if (const ACharacter* TargetCharacter = Cast<ACharacter>(Target))
		{
			TargetLocation.Z -= TargetCharacter->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		}

		// 방향 = 보스 -> 대상. 대상 발밑의 사각형
		// 부채꼴이 보스 쪽에서 뻗어 나오는 방향으로 놓임
		const FVector ToTarget = TargetLocation - BasisLocation;
		if (!ToTarget.IsNearlyZero())
		{
			BasisYaw = ToTarget.Rotation().Yaw;
		}
		BasisLocation = TargetLocation;
		break;
	}

	default:
		break;
	}

	return FTransform(FRotator(0.0f, BasisYaw, 0.0f), BasisLocation);
}

AActor* UDSHitboxComponent::FindAttackTarget() const
{
	if (const APawn* OwnerPawn = Cast<APawn>(GetOwner()))
	{
		if (const AAIController* AIController = Cast<AAIController>(OwnerPawn->GetController()))
		{
			if (const UBlackboardComponent* Blackboard = AIController->GetBlackboardComponent())
			{
				if (AActor* Target = Cast<AActor>(Blackboard->GetValueAsObject(BBKeys::TargetActor)))
				{
					return Target;
				}
				else
				{
					return nullptr;
				}
			}
			else
			{
				return nullptr;
			}
		}
		else
		{
			return nullptr;
		}
	}
	else
	{
		return nullptr;
	}
}

void UDSHitboxComponent::TryHitPlayer(FHitboxWindow& Window)
{
	ACharacter* Player = UGameplayStatics::GetPlayerCharacter(this, 0);
	if (!Player)
	{
		return;
	}

	// 발 위치 = 캡슐 중심에서 반높이만큼 아래
	const FVector FootLocation = Player->GetActorLocation() - FVector(0.0f, 0.0f, Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	if (!Window.Shape.ContainsPoint(Window.WorldTransform, FootLocation))
	{
		return;
	}

	// 무적, 사망이면 맞힌 것으로 치지 않음!
	// 구르기 무적이 판정 구간 중간에 끝나면 그때 맞음
	const UDSVitalityComponent* Vitality = Player->FindComponentByClass<UDSVitalityComponent>();
	if (Vitality && (Vitality->IsInvincible() || Vitality->IsDead()))
	{
		return;
	}

	IDSDamageableInterface* Damageable = Cast<IDSDamageableInterface>(Player);
	if (!Damageable)
	{
		return;
	}

	Window.bHasHit = true;

	FDSDamageInfo DamageInfo(BaseDamage * Window.Shape.DamageMultiplier, EDSDamageType::EnemyAttack, GetOwner());
	if (Window.Shape.KnockbackDirection == EDSKnockbackDirection::ShapeForward)
	{
		// 범위가 향한 방향으로 민다 (돌진, 휘두르기)
		DamageInfo.SetKnockback(Window.WorldTransform.GetRotation().GetForwardVector(), Window.Shape.KnockbackStrength);
	}
	else
	{
		// 범위 중심에서 바깥으로 (원, 폭발)
		DamageInfo.SetKnockbackFrom(Window.WorldTransform.GetLocation(), Player, Window.Shape.KnockbackStrength);
	}

	UE_LOG(LogTemp, Log, TEXT("[UDSHitboxComponent] %s -> %s 피해 %.2f (기본 %.2f * %.2f)"),
		*GetNameSafe(GetOwner()), *GetNameSafe(Player), DamageInfo.Amount, BaseDamage, Window.Shape.DamageMultiplier);

	Damageable->ApplyDamage(DamageInfo);
}

void UDSHitboxComponent::CreateWarningDecal(FHitboxWindow& Window)
{
	AActor* Owner = GetOwner();
	if (!WarningDecalMaterial || !Owner)
	{
		return;
	}

	UDecalComponent* Decal = NewObject<UDecalComponent>(Owner);
	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(WarningDecalMaterial, Decal);

	Decal->SetDecalMaterial(Material);
	Decal->SetFadeScreenSize(0.0f);
	Decal->RegisterComponent();

	Window.Decal = Decal;
	Window.DecalMaterial = Material;

	// 모양 값은 창이 열려 있는 동안 바뀌지 않음
	// 위치, 방향만 UpdateWarningDecal이 갱신
	const FDSHitShape& Shape = Window.Shape;
	Material->SetScalarParameterValue(TEXT("ShapeType"), static_cast<float>(Shape.ShapeType));
	Material->SetScalarParameterValue(TEXT("Radius"), Shape.Radius);
	Material->SetVectorParameterValue(TEXT("HalfExtent"), FLinearColor(Shape.BoxHalfExtent.X, Shape.BoxHalfExtent.Y, 0.0f, 0.0f));
	Material->SetScalarParameterValue(TEXT("SectorHalfAngle"), Shape.SectorAngle * 0.5f);

	UpdateWarningDecal(Window);
}

void UDSHitboxComponent::UpdateWarningDecal(FHitboxWindow& Window)
{
	UDecalComponent* Decal = Window.Decal.Get();
	UMaterialInstanceDynamic* Material = Window.DecalMaterial.Get();
	if (!Decal || !Material)
	{
		return;
	}

	const FDSHitShape& Shape = Window.Shape;
	const FVector Center = Window.WorldTransform.GetLocation();
	const FVector Forward = Window.WorldTransform.GetRotation().GetForwardVector();

	// 데칼은 로컬 X 방향으로 투영
	// Pitch -90이면 바닥을 향해
	Decal->SetWorldLocationAndRotation(Center, FRotator(-90.0f, Window.WorldTransform.Rotator().Yaw, 0.0f));

	// 모양을 다 덮는 정사각 상자
	// 실제 모양은 머티리얼이 월드 좌표로 자름
	const float Extent = (Shape.ShapeType == EDSHitShapeType::Box) ? Shape.BoxHalfExtent.GetMax() : Shape.Radius;
	Decal->DecalSize = FVector(WarningDecalHalfDepth, Extent, Extent);
	Decal->MarkRenderStateDirty();

	Material->SetVectorParameterValue(TEXT("Center"), FLinearColor(Center.X, Center.Y, Center.Z, 0.0f));
	Material->SetVectorParameterValue(TEXT("Forward"), FLinearColor(Forward.X, Forward.Y, 0.0f, 0.0f));
}

void UDSHitboxComponent::SetWarningDecalColor(FHitboxWindow& Window, const FLinearColor& Color)
{
	if (UMaterialInstanceDynamic* Material = Window.DecalMaterial.Get())
	{
		Material->SetVectorParameterValue(TEXT("Color"), Color);
	}
}

void UDSHitboxComponent::DestroyWarningDecal(FHitboxWindow& Window)
{
	if (UDecalComponent* Decal = Window.Decal.Get())
	{
		Decal->DestroyComponent();
	}

	Window.Decal.Reset();
	Window.DecalMaterial.Reset();
}
