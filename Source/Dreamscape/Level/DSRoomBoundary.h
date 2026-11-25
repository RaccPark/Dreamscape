// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DSRoomBoundary.generated.h"

UCLASS()
class DREAMSCAPE_API ADSRoomBoundary : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ADSRoomBoundary();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// 경계 박스 바로 바깥 지점
	// 방을 넘어 추격하는 적의 목표점으로 사용
	FVector GetSidePoint(bool bSideA) const;

private:
	// 오버랩 대상이 플레이어 캡슐이면 그 플레이어를 리턴
	class ADSCharacterPlayer* GetPlayerFromOverlap(AActor* OtherActor, UPrimitiveComponent* OtherComp) const;

	bool IsOnSideA(const FVector& Location) const;

	UPROPERTY(VisibleAnywhere, Category = "RoomBoundary")
	TObjectPtr<class UBoxComponent> TriggerBox;

	UPROPERTY(VisibleAnywhere, Category = "RoomBoundary")
	TObjectPtr<class UArrowComponent> DirectionArrow;

	// 화살표 뒤쪽 방
	UPROPERTY(EditInstanceOnly, Category = "RoomBoundary")
	TSoftObjectPtr<UWorld> RoomA;

	// 화살표 앞쪽 방
	UPROPERTY(EditInstanceOnly, Category = "RoomBoundary")
	TSoftObjectPtr<UWorld> RoomB;

	UPROPERTY(EditAnywhere, Category = "RoomBoundary", meta = (ClampMin = "0.0"))
	float FadeOutTime;

	UPROPERTY(EditAnywhere, Category = "RoomBoundary", meta = (ClampMin = "0.0"))
	float FadeInTime;

	// 이 Boundary로 전환을 시작했는지
	// 서브시스템이 다른 Boundary를 처리 중이면 false
	bool bTransitionStarted = false;
	
	// 들어온 쪽
	// 나간 쪽과 비교하여 다음 방 쪽으로 나갔는지 판정
	bool bEnteredFromA = false;
};
