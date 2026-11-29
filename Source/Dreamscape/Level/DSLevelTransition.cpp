// Fill out your copyright notice in the Description page of Project Settings.


#include "Level/DSLevelTransition.h"
#include "Components/BoxComponent.h"
#include "Character/DSCharacterPlayer.h"
#include "Components/DSPlayerVitalityComponent.h"
#include "Subsystem/DSProgressSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "TimerManager.h"


// Sets default values
ADSLevelTransition::ADSLevelTransition()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	SetRootComponent(TriggerBox);
	TriggerBox->SetCollisionProfileName(TEXT("Trigger"));
	TriggerBox->SetBoxExtent(FVector(100.f, 150.f, 100.f));

	FadeOutTime = 0.3f;
	bTransitionStarted = false;
}

// Called when the game starts or when spawned
void ADSLevelTransition::BeginPlay()
{
	Super::BeginPlay();
	
	// 재바운딩 방지 유니크
	TriggerBox->OnComponentBeginOverlap.AddUniqueDynamic(this, &ADSLevelTransition::OnTriggerBeginOverlap);
}

void ADSLevelTransition::OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	ADSCharacterPlayer* Player = Cast<ADSCharacterPlayer>(OtherActor);
	if (!Player || OtherComp != Player->GetRootComponent() /* 무기 겹침 방지*/ || bTransitionStarted)
	{
		return;
	}

	if (TargetLevel.IsNull())
	{
		UE_LOG(LogTemp, Warning, TEXT("[ADSLevelTransition] %s: TargetLevel is Empty!"), *GetName());
		return;
	}

	bTransitionStarted = true;
	TransitioningPlayer = Player;

	if (APlayerCameraManager* CameraManager = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		const float CurrentAlpha = CameraManager->bEnableFading ? CameraManager->FadeAmount : 0.f;
		CameraManager->StartCameraFade(CurrentAlpha, 1.f, FadeOutTime, FLinearColor::Black, false, true);
	}

	GetWorldTimerManager().SetTimer(TransitionTimerHandle, this, &ADSLevelTransition::ExecuteTransition, FMath::Max(FadeOutTime, KINDA_SMALL_NUMBER), false);

}

void ADSLevelTransition::ExecuteTransition()
{
	ADSCharacterPlayer* Player = TransitioningPlayer.Get();
	UDSProgressSubsystem* Progress = GetGameInstance()->GetSubsystem<UDSProgressSubsystem>();

	// 페이드 중 죽으면 전환 취소
	// 이 때 리스폰이 화면 전환을 맡음
	if (!Player || !Progress || (Player->GetVitalityComponent() && Player->GetVitalityComponent()->IsDead()))
	{
		bTransitionStarted = false;
		return;
	}

	Progress->StorePlayerState(Player->CaptureCarriedState());
	Progress->SetPendingEntryTag(TargetEntryTag);
	Progress->SetArrivalFadePending();

	UGameplayStatics::OpenLevelBySoftObjectPtr(this, TargetLevel);
}

// Called every frame
void ADSLevelTransition::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

