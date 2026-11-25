// Fill out your copyright notice in the Description page of Project Settings.


#include "InteractionObject/Trigger/DSLevelEventTrigger.h"
#include "GameMode/DSGameState.h"
#include "Interface/DSActivatableInterface.h"

// Sets default values
ADSLevelEventTrigger::ADSLevelEventTrigger()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void ADSLevelEventTrigger::BeginPlay()
{
	Super::BeginPlay();

	ADSGameState* GameState = GetWorld()->GetGameState<ADSGameState>();
	if (!GameState)
	{
		UE_LOG(LogTemp, Warning, TEXT("[ADSLevelEventTrigger] GameState was nullptr!"))
		return;
	}

	GameState->OnAllCrystalsDestroyedDelegate.AddUniqueDynamic(this, &ADSLevelEventTrigger::HandleAllCrystalsDestroyed);
}

void ADSLevelEventTrigger::HandleAllCrystalsDestroyed()
{
	UE_LOG(LogTemp, Warning, TEXT("LevelEventTrigger Activated"));

	ActivateTargets();
}

void ADSLevelEventTrigger::ActivateTargets()
{
	for (const TSoftObjectPtr<AActor>& TargetPtr : Targets)
	{
		// Get()은 로드를 일으키지 않음
		// 룸 서브레벨은 메인 레벨 진입 시 전부 로드
		// 숨길 때도 월드에서 빠질 뿐 언로드되지 않으므로, 숨긴 방의 액터도 여기서 유효
		AActor* Target = TargetPtr.Get();
		if (!Target)
		{
			UE_LOG(LogTemp, Warning, TEXT("[ADSLevelEventTrigger] Target not loaded: %s"), *TargetPtr.ToString());
			continue;
		}

		IDSActivatableInterface* ActivatableActor = Cast<IDSActivatableInterface>(Target);
		if (!ActivatableActor)
		{
			continue;
		}
		ActivatableActor->Activate();
	}
}

