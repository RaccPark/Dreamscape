// Fill out your copyright notice in the Description page of Project Settings.


#include "Level/DSRoomVolume.h"
#include "Components/BoxComponent.h"

// Sets default values
ADSRoomVolume::ADSRoomVolume()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	Bound = CreateDefaultSubobject<UBoxComponent>(TEXT("Bound"));
	Bound->SetBoxExtent(FVector(500.f, 500.f, 500.f));
	Bound->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Bound->SetCanEverAffectNavigation(false);
	Bound->ShapeColor = FColor::Cyan;
	SetRootComponent(Bound);
}

bool ADSRoomVolume::ContainsPoint(const FVector& Location) const
{
	// 로컬 좌표 받아옴
	const FVector Local = Bound->GetComponentTransform().InverseTransformPosition(Location);

	const FVector Extend = Bound->GetUnscaledBoxExtent();

	// 콜리전으로 판정 시 해당 서브레벨이 꺼지면 콜리전도 꺼지므로 계산으로...
	return FMath::Abs(Local.X) <= Extend.X && FMath::Abs(Local.Y) <= Extend.Y && FMath::Abs(Local.Z) <= Extend.Z;
}

const TSoftObjectPtr<UWorld>& ADSRoomVolume::GetRoom() const
{
	return Room;
}


