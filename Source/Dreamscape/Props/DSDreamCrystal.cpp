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
}

// Called when the game starts or when spawned
void ADSDreamCrystal::BeginPlay()
{
	Super::BeginPlay();
	
	// 이전 방문에서 이미 부쉈으면 연출·카운트 없이 제거
	if (UDSProgressSubsystem* Progress = GetGameInstance()->GetSubsystem<UDSProgressSubsystem>())
	{
		if (Progress->IsCrystalDestroyed(StageId, UDSProgressSubsystem::MakePersistentId(this)))
		{
			bDestroyed = true;
			CrystalState = ECrystalState::Destroyed;
			Destroy();
		}
	}
}

// Called every frame
void ADSDreamCrystal::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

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

