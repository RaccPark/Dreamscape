// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DSRoomVolume.generated.h"

/**
 *	방 하나의 범위. 반드시 퍼시스턴스 레벨에 존재하도록 배치
 *	방 범위 지정 및 방 트랜지션 시 적 행동 관련
 */

UCLASS()
class DREAMSCAPE_API ADSRoomVolume : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ADSRoomVolume();

	// 위치가 이 방의 범위 안인지 검사
	bool ContainsPoint(const FVector& Location) const;

	const TSoftObjectPtr<UWorld>& GetRoom() const;

private:
	UPROPERTY(VisibleAnywhere, Category = "RoomVolume")
	TObjectPtr<class UBoxComponent> Bound;

	// 이 범위에 해당하는 방 서브레벨
	UPROPERTY(EditAnywhere, Category = "RoomVolume")
	TSoftObjectPtr<UWorld> Room;
};
