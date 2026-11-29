// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DSSubAbilityProjectile.generated.h"

// 투사체가 어딘가에 닿았을 때
// 벽, 바닥, 캐릭터 등
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnSubAbilityProjectileHit, AActor* /*HitActor*/, const FVector& /*Direction*/);

/*
* 보조 능력의 투사체 기본 액터
* 판정만 하고 피해는 실질적으로 받는 쪽에서 처리해야될듯?
* 닿으면 위 FOnSubAbilityProjectileHit로 알리고 제거
* 피해는 SubAbility -> CombatComponent에서 처리
*/
UCLASS()
class DREAMSCAPE_API ADSSubAbilityProjectile : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ADSSubAbilityProjectile();

	// SpawnActorDeferred 직후, FinishSpawning 직전에 호출
	void InitializeProjectile(float Speed);

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleProjectileHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	// 충돌 판정
	UPROPERTY(VisibleAnywhere, Category = "Projectile")
	TObjectPtr<class USphereComponent> CollisionComponent;

	// 스태틱 메쉬
	// 충돌을 일으키진 않음
	UPROPERTY(VisibleAnywhere, Category = "Projectile")
	TObjectPtr<class UStaticMeshComponent> MeshComponent;

	// 투사체 움직임 컴포넌트
	UPROPERTY(VisibleAnywhere, Category = "Projectile")
	TObjectPtr<class UProjectileMovementComponent> ProjectileMovementComponent;

// ===
// 델리게이트
// ===
public:
	FOnSubAbilityProjectileHit OnSubAbilityProjectileHit;

};
