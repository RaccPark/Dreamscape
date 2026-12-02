// Fill out your copyright notice in the Description page of Project Settings.


#include "Props/DSDreamCrystal.h"
#include "GameMode/DSGameState.h"
#include "Subsystem/DSProgressSubsystem.h"
#include "GeometryCollection/GeometryCollectionComponent.h"

// Sets default values
ADSDreamCrystal::ADSDreamCrystal()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	StaticMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DreamCrystalMesh"));
	SetRootComponent(StaticMeshComponent);


	CrystalState = ECrystalState::Unlocked;
	StageId = TEXT("Default");
	bDestroyed = false;

	FloatAmplitude = 15.f;
	FloatPeriod = 2.5f;
	FloatTime = 0.f;
	bFloatBaseCaptured = false;
}

// Called when the game starts or when spawned
void ADSDreamCrystal::BeginPlay()
{
	Super::BeginPlay();
	
	// 이전 방문에서 이미 부쉈으면 연출, 카운트 없이 제거
	if (UDSProgressSubsystem* Progress = GetGameInstance()->GetSubsystem<UDSProgressSubsystem>())
	{
		if (Progress->IsCrystalDestroyed(StageId, UDSProgressSubsystem::MakePersistentId(this)))
		{
			bDestroyed = true;
			CrystalState = ECrystalState::Destroyed;
			Destroy();
		}
	}

	// 서브레벨이 다시 보일 때 BeginPlay가 재호출됨
	// 떠 있던 위치를 기준점으로 다시 잡지 않도록 1회만
	if (!bDestroyed && !bFloatBaseCaptured)
	{
		FloatBaseLocation = GetActorLocation();
		FloatTime = FMath::FRandRange(0.f, FloatPeriod);	// 수정끼리 박자가 맞지 않게
		bFloatBaseCaptured = true;
	}
}

// Called every frame
void ADSDreamCrystal::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bDestroyed || FloatAmplitude <= 0.f || FloatPeriod <= 0.f)
	{
		return;
	}

	FloatTime += DeltaTime;
	const float Offset = FloatAmplitude * FMath::Sin(UE_TWO_PI * FloatTime / FloatPeriod);
	SetActorLocation(FloatBaseLocation + FVector(0.f, 0.f, Offset));
}

bool ADSDreamCrystal::ApplyDamage(const FDSDamageInfo& DamageInfo)
{
	// 크리스탈은 피해량, 종류, 넉백과 무관하게 한 대에 파괴
	if (bDestroyed)
	{
		return false;
	}

	// 잠긴 수정은 부서지지 않지만 단단한 것을 친 것으로 -> 적중 흔들림
	if (CrystalState == ECrystalState::Locked)
	{
		return true;
	}

	DestroyCrystal();
	return true;
}

void ADSDreamCrystal::DestroyCrystal()
{
	UE_LOG(LogTemp, Warning, TEXT("Crystal Destroyed!"));
	bDestroyed = true;
	CrystalState = ECrystalState::Destroyed;

	if (UDSProgressSubsystem* Progress = GetGameInstance()->GetSubsystem<UDSProgressSubsystem>())
	{
		Progress->MarkCrystalDestroyed(StageId, UDSProgressSubsystem::MakePersistentId(this));
	}

	ADSGameState* GameState = GetWorld()->GetGameState<ADSGameState>();
	if (GameState)
	{
		GameState->OnCrystalDestroyed(StageId);
	}

	// FX
	// ...

	// 제거
	// 나중에 조각나게 할 예정
	Destroy();
}

