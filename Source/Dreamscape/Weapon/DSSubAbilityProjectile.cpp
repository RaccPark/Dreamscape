// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapon/DSSubAbilityProjectile.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"

// Sets default values
ADSSubAbilityProjectile::ADSSubAbilityProjectile()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	// 투사체 수명
	InitialLifeSpan = 3.0f;

	// CollisionComponent
	// 충돌은 벽, 문, 장치, 캐릭터
	CollisionComponent = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionComponent"));
	CollisionComponent->InitSphereRadius(8.0f);
	CollisionComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	CollisionComponent->SetCollisionObjectType(ECC_WorldDynamic);
	CollisionComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	CollisionComponent->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	CollisionComponent->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
	CollisionComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	SetRootComponent(CollisionComponent);

	// MeshComponent
	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
	MeshComponent->SetupAttachment(CollisionComponent);
	MeshComponent->SetCollisionProfileName(TEXT("NoCollision"));

	// ProjectileMovementComponent
	// 기본 초기화 세팅(Arrow SubAbility 기준)
	ProjectileMovementComponent = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovementComponent"));
	ProjectileMovementComponent->InitialSpeed = 2000.0f;
	ProjectileMovementComponent->MaxSpeed = 0.0f;
	ProjectileMovementComponent->ProjectileGravityScale = 0.0f;
	ProjectileMovementComponent->bRotationFollowsVelocity = true;
	ProjectileMovementComponent->bShouldBounce = false;
}

void ADSSubAbilityProjectile::InitializeProjectile(float Speed)
{
	// 초기 속도는 컴포넌트 초기화 때 한 번 읽힘
	ProjectileMovementComponent->InitialSpeed = Speed;
}

// Called when the game starts or when spawned
void ADSSubAbilityProjectile::BeginPlay()
{
	Super::BeginPlay();
	
	if (AActor* OwnerCharacter = GetOwner())
	{
		// 투사체가 소유한 액터를 무시하도록 설정
		CollisionComponent->IgnoreActorWhenMoving(OwnerCharacter, true);
	}

	CollisionComponent->OnComponentHit.AddDynamic(this, &ADSSubAbilityProjectile::HandleProjectileHit);
}

void ADSSubAbilityProjectile::HandleProjectileHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	// 진행 방향
	// bRotationFollowsVelocity가 true이므로 액터 정면이 날아가는 방향
	const FVector Direction = GetActorForwardVector();

	UE_LOG(LogTemp, Log, TEXT("[ADSSubAbilityProjectile] HandleProjectileHit: %s, Direction: %s"), *GetNameSafe(OtherActor), *Direction.ToString());

	OnSubAbilityProjectileHit.Broadcast(OtherActor, Direction);

	Destroy();
}

