// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapon/DSSwordWeaponBase.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Interface/DSDamageableInterface.h"
#include "Weapon/Data/DSWeaponItemData.h"

#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"

namespace DSWeaponTrail
{
	// NS_WeaponTrail의 User 파라미터 이름과 동일
	static const FName ColorParam(TEXT("TrailColor"));
	static const FName LifetimeParam(TEXT("TrailLifetime"));
	static const FName WidthParam(TEXT("TrailWidth"));
	static const FName BladeAxisParam(TEXT("BladeAxis"));
}

ADSSwordWeaponBase::ADSSwordWeaponBase()
{
	// 판정은 소유자가 애님 노티파이 타이밍에 직접 부름
	PrimaryActorTick.bCanEverTick = false;

	SwordWeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SwordWeaponMesh"));
	SetRootComponent(SwordWeaponMesh);
	SwordWeaponMesh->SetCollisionProfileName(TEXT("NoCollision"));

	// 종전 하드코딩 값 그대로
	TraceRadius = 12.0f;
	TraceHalfHeight = 30.0f;
	bDrawTrace = false;

	DamageAmount = 0.0f;

	ActiveTrailId = INDEX_NONE;
}

void ADSSwordWeaponBase::InitializeWeapon(const UDSWeaponItemData* WeaponData)
{
	if (WeaponData)
	{
		WeaponItemData = WeaponData;
		DamageAmount = WeaponData->DamageAmount;
		UE_LOG(LogTemp, Log, TEXT("[ADSSwordWeaponBase] 초기화: %s"), *WeaponData->GetName());
	}
}

// ==================================================
// 판정
// ==================================================

void ADSSwordWeaponBase::StartAttackTrace()
{
	HitActors.Empty();
}

void ADSSwordWeaponBase::EndAttackTrace()
{
	HitActors.Empty();
}

void ADSSwordWeaponBase::CollectHits(TArray<AActor*>& OutNewHits)
{
	if (!SwordWeaponMesh->DoesSocketExist("Start") || !SwordWeaponMesh->DoesSocketExist("End"))
	{
		UE_LOG(LogTemp, Warning, TEXT("[ADSSwordWeaponBase] 무기 메시에 Start/End 소켓이 없습니다."));
		return;
	}

	const FVector Start = SwordWeaponMesh->GetSocketLocation("Start");
	const FVector End = SwordWeaponMesh->GetSocketLocation("End");

	TArray<FHitResult> Hits;
	UKismetSystemLibrary::CapsuleTraceMulti(
		GetWorld(), Start, End, TraceRadius, TraceHalfHeight,
		UEngineTypes::ConvertToTraceType(ECC_GameTraceChannel1),
		false, HitActors,
		bDrawTrace ? EDrawDebugTrace::ForDuration : EDrawDebugTrace::None,
		Hits, true);

	AActor* OwnerActor = GetOwner();

	// 한 스윙에 같은 액터는 한 번만
	// 칼이 지나가는 순서대로 쌓임
	for (const FHitResult& Hit : Hits)
	{
		AActor* HitActor = Hit.GetActor();
		if (!HitActor || HitActor == OwnerActor || HitActors.Contains(HitActor))
		{
			continue;
		}

		HitActors.Add(HitActor);
		OutNewHits.Add(HitActor);
	}
}

void ADSSwordWeaponBase::PerformTrace()
{
	TArray<AActor*> NewHits;
	CollectHits(NewHits);

	for (AActor* HitActor : NewHits)
	{
		if (IDSDamageableInterface* Damageable = Cast<IDSDamageableInterface>(HitActor))
		{
			// 보스 전용 경로
			// 공격자는 무기가 아니라 무기를 든 보스
			FDSDamageInfo DamageInfo(DamageAmount, EDSDamageType::EnemyAttack, GetOwner());
			DamageInfo.SetKnockbackFrom(GetActorLocation(), HitActor, 250.f);

			Damageable->ApplyDamage(DamageInfo);
		}
	}
}

void ADSSwordWeaponBase::BeginTrail(int32 TrailId, float LifetimeScale)
{
	// 이전 스윙 꼬리는 남긴 채 새로 그리기만 멈춤 -> 콤보 연타에서 꼬리가 이어지지 않음
	if (UNiagaraComponent* PrevTrail = ActiveTrail.Get())
	{
		PrevTrail->Deactivate();
	}
	ActiveTrail.Reset();
	ActiveTrailId = INDEX_NONE;

	const FDSWeaponTrailSettings* Settings = WeaponItemData ? &WeaponItemData->Trail : nullptr;
	if (!Settings || !Settings->TrailSystem)
	{
		return;
	}

	if (!SwordWeaponMesh->DoesSocketExist("Start") || !SwordWeaponMesh->DoesSocketExist("End"))
	{
		UE_LOG(LogTemp, Warning, TEXT("[ADSSwordWeaponBase] 트레일: 무기 메시에 Start/End 소켓이 없습니다."));
		return;
	}

	// 칼날 축은 메시 기준으로 고정
	// 스윙 시작에 한 번만 넘기면 틱이 필요 X
	const FVector StartLocal = SwordWeaponMesh->GetSocketTransform("Start", RTS_Component).GetLocation();
	const FVector EndLocal = SwordWeaponMesh->GetSocketTransform("End", RTS_Component).GetLocation();
	const float CoverageMin = FMath::Min(Settings->CoverageStart, Settings->CoverageEnd);
	const float CoverageMax = FMath::Max(Settings->CoverageStart, Settings->CoverageEnd);
	const FVector CenterLocal = FMath::Lerp(StartLocal, EndLocal, (CoverageMin + CoverageMax) * 0.5f);
	const FVector BladeAxisLocal = (EndLocal - StartLocal).GetSafeNormal();

	// 폭은 월드 길이로 잰다
	// 무기 BP의 메시 스케일까지 반영
	const float BladeLength = FVector::Dist(SwordWeaponMesh->GetSocketLocation("Start"), SwordWeaponMesh->GetSocketLocation("End"));
	const float Width = BladeLength * (CoverageMax - CoverageMin) * Settings->WidthScale;

	// 스윙마다 새 시스템 = 새 리본
	// 다 사라지면 풀로 돌아간다 (AutoRelease)
	UNiagaraComponent* Trail = UNiagaraFunctionLibrary::SpawnSystemAttached(
		Settings->TrailSystem, SwordWeaponMesh, NAME_None,
		CenterLocal, FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset,
		/*bAutoDestroy=*/false, /*bAutoActivate=*/false, ENCPoolMethod::AutoRelease);
	if (!Trail)
	{
		return;
	}

	// 알파는 밝기 배율에서 뺌
	FLinearColor GlowColor = Settings->Color * Settings->GlowIntensity;
	GlowColor.A = Settings->Color.A;

	Trail->SetVariableLinearColor(DSWeaponTrail::ColorParam, GlowColor);
	Trail->SetVariableFloat(DSWeaponTrail::LifetimeParam, Settings->Lifetime * LifetimeScale);
	Trail->SetVariableFloat(DSWeaponTrail::WidthParam, Width);
	Trail->SetVariableVec3(DSWeaponTrail::BladeAxisParam, BladeAxisLocal);
	Trail->Activate(true);

	ActiveTrail = Trail;
	ActiveTrailId = TrailId;
}

void ADSSwordWeaponBase::EndTrail(int32 TrailId)
{
	// 늦게 도착한 이전 스윙의 End는 무시
	// 콤보 재시작 경로에서 새 Begin 뒤에 올 수 있음
	if (TrailId != ActiveTrailId)
	{
		return;
	}

	if (UNiagaraComponent* Trail = ActiveTrail.Get())
	{
		Trail->Deactivate();
	}
	ActiveTrail.Reset();
	ActiveTrailId = INDEX_NONE;
}

void ADSSwordWeaponBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 풀 컴포넌트의 outer는 월드라 무기가 파괴돼도 같이 사라지지 않음
	// 즉시 풀로 돌려보낸다
	if (UNiagaraComponent* Trail = ActiveTrail.Get())
	{
		Trail->DeactivateImmediate();
	}
	ActiveTrail.Reset();
	ActiveTrailId = INDEX_NONE;

	Super::EndPlay(EndPlayReason);
}
