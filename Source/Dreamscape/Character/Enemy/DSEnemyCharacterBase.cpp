// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/Enemy/DSEnemyCharacterBase.h"
#include "Animation/DSEnemyAnimInstance.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Animation/DSEnemyAnimInstance.h"

#include "Components/DSCharacterStatsComponent.h"
#include "Components/DSVitalityComponent.h"
#include "Components/DSHitFlashComponent.h"

#include "Subsystem/DSRoomSubsystem.h"
#include "Subsystem/DSHitStopSubsystem.h"

#include "AIController.h"
#include "BrainComponent.h"

#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Controller/DSEnemyAIController.h"

// Sets default values
ADSEnemyCharacterBase::ADSEnemyCharacterBase()
{
	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	// 체력은 컴포넌트가 소유
	// 최대 체력은 StatsComponent의 BaseMaxHealth(기본 3).
	StatsComponent = CreateDefaultSubobject<UDSCharacterStatsComponent>(TEXT("StatsComponent"));
	VitalityComponent = CreateDefaultSubobject<UDSVitalityComponent>(TEXT("VitalityComponent"));
	HitFlashComponent = CreateDefaultSubobject<UDSHitFlashComponent>(TEXT("HitFlashComponent"));

	ChaseStartRange = 300.0f;
	AttackStartRange = 50.0f;

	bDormant = false;

	bCanChaseAcrossRooms = true;
	MaxRoomChasePathLength = 2000.f;
	MaxRoomChaseTime = 5.f;

	bResetOnPlayerRespawn = true;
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

	// 리스폰 리셋용 처음 상태
	// 다시 불려도 덮어쓰지 않음 (서브레벨의 BeginPlay 재호출 대비)
	if (!bInitialStateCaptured)
	{
		bInitialStateCaptured = true;
		InitialTransform = GetActorTransform();
		InitialMeshRelativeTransform = GetMesh()->GetRelativeTransform();
		InitialMeshCollisionProfile = GetMesh()->GetCollisionProfileName();
		InitialCapsuleCollision = GetCapsuleComponent()->GetCollisionEnabled();
	}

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
	CancelPendingRagdoll();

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

bool ADSEnemyCharacterBase::ApplyDamage(const FDSDamageInfo& DamageInfo)
{
	if (!VitalityComponent)
	{
		UE_LOG(LogTemp, Warning, TEXT("[ADSEnemyCharacterBase] VitalityComponent is nullptr!"));
		return false;
	}

	// 히트 리액션과 사망 처리는 VitalityComponent의 이벤트를 통해 일어남
	// 피해가 무시되었으면 넉백도 적용하지 않는다 ->플레이어와 같은 규칙
	const bool bApplied = VitalityComponent->ApplyDamage(DamageInfo);
	if (bApplied && DamageInfo.HasKnockback())
	{
		LaunchCharacter(DamageInfo.KnockbackDirection * DamageInfo.KnockbackStrength, true, true);
	}

	return bApplied;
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
	// 방이 바뀌면 진행 중이던 추격은 끝내고 새로 판단
	// 도착 전에 플레이어가 되돌아가거나 다른 방으로 간 경우
	StopRoomChase();

	if (TryStartRoomChase(OldRoom, NewRoom))
	{
		return;
	}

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

	// 막타의 히트 스톱은 이 함수가 끝난 뒤에 요청되므로 한 틱 뒤에 판단
	GetWorldTimerManager().SetTimerForNextTick(this, &ADSEnemyCharacterBase::StartRagdollWhenUnfrozen);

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

bool ADSEnemyCharacterBase::TryStartRoomChase(ULevelStreaming* OldRoom, ULevelStreaming* NewRoom)
{
	// 보이던 방에서 살아서 깨어 있던 적만
	if (!bCanChaseAcrossRooms || bDormant || (VitalityComponent && VitalityComponent->IsDead()))
	{
		return false;
	}

	// 플레이어를 쫓던 중이었는지
	AAIController* AIController = Cast<AAIController>(GetController());
	UBlackboardComponent* BlackboardComponent = AIController ? AIController->GetBlackboardComponent() : nullptr;
	if (!BlackboardComponent || !BlackboardComponent->GetValueAsObject(BBKeys::TargetActor))
	{
		return false;
	}

	UDSRoomSubsystem* RoomSubsystem = GetWorld()->GetSubsystem<UDSRoomSubsystem>();
	if (!RoomSubsystem || RoomSubsystem->FindRoomAt(GetActorLocation()) != OldRoom)
	{
		return false;
	}

	FVector EntryPoint;
	if (!RoomSubsystem->FindEntryPointInto(NewRoom, EntryPoint))
	{
		return false;
	}

	// 경계 지점은 바닥보다 높을 수 있으니 내비메시로 내려서 찍음
	UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	FNavLocation NavEntry;
	if (!NavSystem || !NavSystem->ProjectPointToNavigation(EntryPoint, NavEntry, FVector(100.f, 100.f, 500.f)))
	{
		return false;
	}

	// 지금은 두 방이 다 보이는 순간이라 경로를 구할 수 있다
	// 이전 방은 브로드캐스트 뒤에 숨음
	UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(this, GetActorLocation(), NavEntry.Location, this);
	if (!Path || !Path->IsValid() || Path->IsPartial() || Path->PathPoints.Num() < 2 || Path->GetPathLength() > MaxRoomChasePathLength)
	{
		return false;
	}

	RoomChasePath = Path->PathPoints;
	RoomChasePointIndex = 1;
	RoomChaseHeightOffset = GetActorLocation().Z - RoomChasePath[0].Z;	// 캡슐 중심과 내비 높이 차이 유지
	RoomChaseElapsed = 0.f;

	// 숨김, 콜리전, 이동, AI는 휴면과 같고 액터 틱만 살린다
	SetDormant(true);
	bRoomChasing = true;
	SetActorTickEnabled(true);

	UE_LOG(LogTemp, Log, TEXT("[ADSEnemyCharacterBase] %s 방 넘어 추격 시작 (경로 %.0f)"), *GetName(), Path->GetPathLength());
	return true;
}

void ADSEnemyCharacterBase::UpdateRoomChase(float DeltaTime)
{
	RoomChaseElapsed += DeltaTime;
	if (RoomChaseElapsed > MaxRoomChaseTime)
	{
		// 너무 오래 걸림 -> 이 자리에서 휴면
		StopRoomChase();
		return;
	}

	// 숨긴 방은 바닥과 내비가 없을 수 있어 엔진 이동 대신 경로를 직접 따라감
	float Remaining = GetCharacterMovement()->MaxWalkSpeed * DeltaTime;
	const FVector Start = GetActorLocation();
	FVector Location = Start;
	while (Remaining > 0.f && RoomChasePointIndex < RoomChasePath.Num())
	{
		const FVector Target = RoomChasePath[RoomChasePointIndex] + FVector(0.f, 0.f, RoomChaseHeightOffset);
		const FVector ToTarget = Target - Location;
		const float Distance = ToTarget.Size();
		if (Distance <= Remaining)
		{
			Location = Target;
			Remaining -= Distance;
			++RoomChasePointIndex;
		}
		else
		{
			Location += ToTarget / Distance * Remaining;
			Remaining = 0.f;
		}
	}

	// 나타났을 때 진행 방향을 보고 있도록
	const FVector Move = Location - Start;
	if (!Move.IsNearlyZero())
	{
		SetActorRotation(FRotator(0.f, Move.Rotation().Yaw, 0.f));
	}
	SetActorLocation(Location);

	// 현재 방에 들어섰거나 경로 끝에 도착하면 깨움
	// 방 볼륨 사이에 틈이 있어도 경로 끝에서는 깨어나도록
	UDSRoomSubsystem* RoomSubsystem = GetWorld()->GetSubsystem<UDSRoomSubsystem>();
	const bool bArrived = RoomChasePointIndex >= RoomChasePath.Num();
	if (bArrived || (RoomSubsystem && RoomSubsystem->FindRoomAt(Location) == RoomSubsystem->GetCurrentRoom()))
	{
		StopRoomChase();
		SetDormant(false);
	}
}

void ADSEnemyCharacterBase::StopRoomChase()
{
	if (!bRoomChasing)
	{
		return;
	}
	bRoomChasing = false;
	RoomChasePath.Reset();

	// 휴면 그대로면 틱도 다시 끈다
	if (bDormant)
	{
		SetActorTickEnabled(false);
	}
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

void ADSEnemyCharacterBase::StartRagdollWhenUnfrozen()
{
	// 그사이 리셋되었으면 켜지 않음
	if (!VitalityComponent || !VitalityComponent->IsDead())
	{
		return;
	}

	UDSHitStopSubsystem* HitStop = GetWorld()->GetSubsystem<UDSHitStopSubsystem>();
	if (HitStop && HitStop->IsHitStopActive())
	{
		// 정지 동안은 맞은 포즈 그대로 멈춰 있다가 풀리면 쓰러짐
		if (!PendingRagdollHandle.IsValid())
		{
			PendingRagdollHandle = HitStop->OnHitStopEnded.AddUObject(this, &ADSEnemyCharacterBase::HandleHitStopEndedForRagdoll);
		}
		return;
	}

	DoRagdoll();
}

void ADSEnemyCharacterBase::HandleHitStopEndedForRagdoll()
{
	CancelPendingRagdoll();

	if (VitalityComponent && VitalityComponent->IsDead())
	{
		DoRagdoll();
	}
}

void ADSEnemyCharacterBase::CancelPendingRagdoll()
{
	if (!PendingRagdollHandle.IsValid())
	{
		return;
	}

	if (UDSHitStopSubsystem* HitStop = GetWorld()->GetSubsystem<UDSHitStopSubsystem>())
	{
		HitStop->OnHitStopEnded.Remove(PendingRagdollHandle);
	}

	PendingRagdollHandle.Reset();
}

void ADSEnemyCharacterBase::OnAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	// Handle logic after attack montage ends, e.g., reset attack state
	if (OnAttackEnded.IsBound())
	{
		OnAttackEnded.Broadcast();
	}
}

void ADSEnemyCharacterBase::ResetForRespawn()
{
	// 리스폰 세팅
	// 순서대로 적을 것 -> 번호 표기해서 나중에 문제생기면 보기 편하게 ㅇㅇㅇㅇㅇㅇ
	// 1. 방 추격 중지 및 휴면 해제
	// 2. 레그돌 해제 및 메시를 캡슐에 다시 부착
	// 3. 처음 위치로 이동, 콜리전과 이동을 복구
	// 4. 체력 복구
	// 5. 애니메이션과 타이머 정리
	// 6. AI 재시작
	// 7. 지금 보이는 방에 따라 휴면 판정 다시

	CancelPendingRagdoll();

	if (!bResetOnPlayerRespawn || !bInitialStateCaptured)
	{
		return;
	}

	// 1
	// 살아 있는 적: 콜리전, 이동, BT, 틱 복구
	// 죽은 적: 표시, 레그돌 중력 복구만 하고 반환
	StopRoomChase();
	SetDormant(false);

	// 2
	// 시뮬레이션이 켜질 때 엔진이 메시를 캡슐에서 떼어 냈으므로 다시 붙임
	USkeletalMeshComponent* MeshComponent = GetMesh();
	MeshComponent->SetSimulatePhysics(false);
	MeshComponent->SetEnableGravity(true);
	MeshComponent->SetCollisionProfileName(InitialMeshCollisionProfile);
	MeshComponent->AttachToComponent(GetCapsuleComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	MeshComponent->SetRelativeTransform(InitialMeshRelativeTransform);

	// 3
	SetActorLocationAndRotation(InitialTransform.GetLocation(), InitialTransform.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
	GetCapsuleComponent()->SetCollisionEnabled(InitialCapsuleCollision);

	UCharacterMovementComponent* MovementComponent = GetCharacterMovement();
	MovementComponent->StopMovementImmediately();
	MovementComponent->SetDefaultMovementMode();
	MovementComponent->SetComponentTickEnabled(true);

	// 4
	if (VitalityComponent)
	{
		VitalityComponent->Initialize(StatsComponent);
	}

	// 5
	if (EnemyAnimInstance)
	{
		EnemyAnimInstance->bIsDead = false;
	}
	StopAnimMontage();
	GetWorldTimerManager().ClearTimer(HitTimerHandle);
	SetState(EDSEnemyState::ES_Idle);
	SetActorTickEnabled(true);

	// 6
	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		AIController->StopMovement();
		AIController->SetControlRotation(InitialTransform.Rotator());
		AIController->SetActorTickEnabled(true);

		if (UBlackboardComponent* BlackboardComponent = AIController->GetBlackboardComponent())
		{
			BlackboardComponent->ClearValue(BBKeys::TargetActor);
			BlackboardComponent->SetValueAsBool(BBKeys::IsInAttackRange, false);
			BlackboardComponent->SetValueAsBool(TEXT("IsHitted"), false);
			BlackboardComponent->SetValueAsEnum(BBKeys::EnemyState, (uint8)EDSEnemyState::ES_Idle);
		}

		if (UBrainComponent* BrainComponent = AIController->GetBrainComponent())
		{
			BrainComponent->RestartLogic();
		}
	}

	// 7
	if (UDSRoomSubsystem* RoomSubsystem = GetWorld()->GetSubsystem<UDSRoomSubsystem>())
	{
		UpdateDormancyForRoom(RoomSubsystem->GetCurrentRoom());
	}
}

// Called every frame
void ADSEnemyCharacterBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bRoomChasing)
	{
		UpdateRoomChase(DeltaTime);
	}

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

