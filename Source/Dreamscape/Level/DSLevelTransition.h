// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DSLevelTransition.generated.h"

/*
*  메인 레벨을 전환하기 위한 트리거 액터
*/
UCLASS()
class DREAMSCAPE_API ADSLevelTransition : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ADSLevelTransition();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere)
	TObjectPtr<class UBoxComponent> TriggerBox;

	UPROPERTY(EditAnywhere, Category = "LevelTransition")
	TSoftObjectPtr<UWorld> TargetLevel;

	// 도착 레벨에서 고를 PlayerStart의 PlayerStartTag
	UPROPERTY(EditAnywhere, Category = "LevelTransition")
	FName TargetEntryTag;

	UPROPERTY(EditAnywhere, Category = "LevelTransition")
	float FadeOutTime;

	UFUNCTION()
	void OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void ExecuteTransition();

	TWeakObjectPtr<class ADSCharacterPlayer> TransitioningPlayer;
	FTimerHandle TransitionTimerHandle;
	bool bTransitionStarted;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
