// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/Enemy/DSEnemyCharacterBase.h"
#include "Animation/DSEnemyAnimInstance.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Animation/DSEnemyAnimInstance.h"

#include "Components/DSCharacterStatsComponent.h"
#include "Components/DSVitalityComponent.h"
#include "Subsystem/DSRoomSubsystem.h"

#include "AIController.h"
#include "BrainComponent.h"

// Sets default values
ADSEnemyCharacterBase::ADSEnemyCharacterBase()
{
	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	// 체력은 컴포넌트가 소유
	// 최대 체력은 StatsComponent의 BaseMaxHealth(기본 3).
	StatsComponent = CreateDefaultSubobject<UDSCharacterStatsComponent>(TEXT("StatsComponent"));
	VitalityComponent = CreateDefaultSubobject<UDSVitalityComponent>(TEXT("VitalityComponent"));

	ChaseStartRange = 300.0f;
	AttackStartRange = 50.0f;

	bDormant = false;
}

void ADSEnemyCharacterBase::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	// 스탯 -> 체력 순서. Vitality가 Stats의 최대치를 읽어가므로 순서가 중요하다.
	// ADSCharacterPlayer와 같은 흐름이다.
	if (StatsComponent)
	{
		StatsComponent->InitializeStats();
	}

	if (VitalityComponent)
	{
		VitalityComponent->Initialize(StatsComponent);
	}
}

// Called when the game starts or when spawned
void ADSEnemyCharacterBase::BeginPlay()
{
	Super::BeginPlay();

	EnemyAnimInstance = Cast<UDSEnemyAnimInstance>(GetMesh()->GetAnimInstance());

	if (VitalityComponent)
	{
		VitalityComponent->OnDamaged.AddDynamic(this, &ADSEnemyCharacterBase::HandleDamaged);
		VitalityComponent->OnDeath.AddDynamic(this, &ADSEnemyCharacterBase::HandleVitalityDeath);
	}

	// 방 전환 구독 및 시작 시점 판정
	// 시작 시 보이지 않는 방에 있으면 바닥이 로드가 안되어있으므로 첫 틱 전 휴면시키기
	UDSRoomSubsystem* RoomSubsystem = GetWorld()->GetSubsystem<UDSRoomSubsystem>();
	if (RoomSubsystem)
	{
		if (!RoomChangedHandle.IsValid())
		{
			RoomChangedHandle = RoomSubsystem->OnRoomChanged.AddUObject(this, &ADSEnemyCharacterBase::HandleRoomChanged);
		}
		UpdateDormancyForRoom(RoomSubsystem->GetCurrentRoom());
	}
}

void ADSEnemyCharacterBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UWorld* World = GetWorld();
	if (World)
	{
		UDSRoomSubsystem* RoomSubsystem = World->GetSubsystem<UDSRoomSubsystem>();
		if (RoomSubsystem)
		{
			RoomSubsystem->OnRoomChanged.Remove(RoomChangedHandle);
		}
	}
	RoomChangedHandle.Reset();

	Super::EndPlay(EndPlayReason);
}

void ADSEnemyCharacterBase::ApplyDamage(const FDSDamageInfo& DamageInfo)
{
	if (!VitalityComponent)
	{
		UE_LOG(LogTemp, Warning, TEXT("[ADSEnemyCharacterBase] VitalityComponent is nullptr!"));
		return;
	}

	// 히트 리액션과 사망 처리는 VitalityComponent의 이벤트를 통해 일어난다.
	// 피해가 무시되었으면 넉백도 적용하지 않는다. 플레이어와 같은 규칙.
	// 넉백 저항치는 EnemyStatsComponent를 만들 때 얹는다.
	if (VitalityComponent->ApplyDamage(DamageInfo) && DamageInfo.HasKnockback())
	{
		LaunchCharacter(DamageInfo.KnockbackDirection * DamageInfo.KnockbackStrength, true, true);
	}
}

void ADSEnemyCharacterBase::SetDormant(bool bNewDormant)
{
	if (bDormant == bNewDormant)
	{
		return;
	}
	bDormant = bNewDormant;

	// 
	TArray<AActor*> AttachedActors;
	GetAttachedActors(AttachedActors);

	SetActorHiddenInGame(bDormant);
	for (AActor* Attached : AttachedActors)
	{
		if (Attached)
		{
			Attached->SetActorHiddenInGame(bDormant);
		}
	}

	// 애니메이션 정지
	GetMesh()->SetComponentTickEnabled(!bDormant);

	if (VitalityComponent && VitalityComponent->IsDead())
	{
		// 죽은 적은 이미 이동, AI, 틱이 꺼져있음
		// 다시 깨울 때 되살리지 않도록 여기서 종료
		// 레그돌이 바닥이 없는 방에서 떨어지지 않도록 방지
		USkeletalMeshComponent* MeshComponent = GetMesh();
		if (bDormant)
		{

			MeshComponent->SetAllPhysicsLinearVelocity(FVector::ZeroVector);
			MeshComponent->SetAllPhysicsAngularVelocityInRadians(FVector::ZeroVector);
			MeshComponent->SetEnableGravity(false);
			MeshComponent->PutAllRigidBodiesToSleep();
		}
		else
		{
			MeshComponent->SetEnableGravity(true);
			MeshComponent->WakeAllRigidBodies();
		}
		return;
	}

	// 콜리전 조정으로 숨긴 적에게 막히거나 맞지 않게
	SetActorEnableCollision(!bDormant);
	for (AActor* Attached : AttachedActors)
	{
		if (Attached)
		{
			Attached->SetActorEnableCollision(!bDormant);
		}
	}

	// 이동
	UCharacterMovementComponent* MovementComponent = GetCharacterMovement();
	if (bDormant)
	{
		MovementComponent->StopMovementImmediately();
		MovementComponent->DisableMovement();
	}
	else
	{
		MovementComponent->SetDefaultMovementMode();
	}
	MovementComponent->SetComponentTickEnabled(!bDormant);

	// AI(BT)
	AAIController* AIController = Cast<AAIController>(GetController());
	if (AIController)
	{
		if (bDormant)
		{
			AIController->StopMovement();
		}
		UBrainComponent* BrainComponent = AIController->GetBrainComponent();
		if (BrainComponent)
		{
			if (bDormant)
			{
				BrainComponent->PauseLogic(TEXT("RoomDormant"));
			}
			else
			{
				BrainComponent->ResumeLogic(TEXT("RoomDormant"));
			}
		}
		AIController->SetActorTickEnabled(!bDormant);
	}

	SetActorTickEnabled(!bDormant);
}

void ADSEnemyCharacterBase::HandleDamaged(const FDSDamageInfo& DamageInfo)
{
	OnDamaged(DamageInfo);
}

void ADSEnemyCharacterBase::HandleVitalityDeath()
{
	OnDeath();
}

void ADSEnemyCharacterBase::OnDamaged(const FDSDamageInfo& DamageInfo)
{
	// 베이스는 아무것도 하지 않움
	// 파생이 히트 리액션을 정함
}

void ADSEnemyCharacterBase::HandleRoomChanged(ULevelStreaming* OldRoom, ULevelStreaming* NewRoom)
{
	UpdateDormancyForRoom(NewRoom);
}

void ADSEnemyCharacterBase::UpdateDormancyForRoom(ULevelStreaming* VisibleRoom)
{
	UDSRoomSubsystem* RoomSubsystem = GetWorld()->GetSubsystem<UDSRoomSubsystem>();
	if (!RoomSubsystem)
	{
		UE_LOG(LogTemp, Warning, TEXT("[ADSEnemyCharacterBase] UpdateDormancyForRoom: There is no RoomSubsystem!"));
		return;
	}

	// 방 볼륨 밖 = 방 시스템 대상이 아님
	ULevelStreaming* MyRoom = RoomSubsystem->FindRoomAt(GetActorLocation());
	if (!MyRoom)
	{
		return;
	}

	SetDormant(MyRoom != VisibleRoom);
}

void ADSEnemyCharacterBase::Attack()
{

}

void ADSEnemyCharacterBase::OnDeath()
{
	// Disable character movement & collision
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	DoRagdoll();

	// Set death flag in animation instance
	if (EnemyAnimInstance)
	{
		EnemyAnimInstance->bIsDead = true;
	}
}

void ADSEnemyCharacterBase::DoRagdoll()
{
	GetMesh()->SetCollisionProfileName(TEXT("Ragdoll"));
	GetMesh()->SetSimulatePhysics(true);
}

void ADSEnemyCharacterBase::OnStateChanged(EDSEnemyState NewState)
{
	switch (NewState)
	{
	case EDSEnemyState::ES_Idle:
		break;
	case EDSEnemyState::ES_Chase:
		break;
	case EDSEnemyState::ES_Attack:
		break;
	case EDSEnemyState::ES_Dead:
		break;
	default:
		break;
	}
}

void ADSEnemyCharacterBase::OnAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	// Handle logic after attack montage ends, e.g., reset attack state
	if (OnAttackEnded.IsBound())
	{
		OnAttackEnded.Broadcast();
	}
}

// Called every frame
void ADSEnemyCharacterBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

// Called to bind functionality to input
void ADSEnemyCharacterBase::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}

float ADSEnemyCharacterBase::GetChaseStartRange() const
{
	return ChaseStartRange;
}

float ADSEnemyCharacterBase::GetAttackStartRange() const
{
	return AttackStartRange;
}

EDSEnemyState ADSEnemyCharacterBase::GetState() const
{
	return CurrentState;
}

void ADSEnemyCharacterBase::SetState(EDSEnemyState NewState)
{
	if (CurrentState == NewState)
	{
		return;
	}

	CurrentState = NewState;
}

void ADSEnemyCharacterBase::PlayLandingSequnce()
{
	
}

