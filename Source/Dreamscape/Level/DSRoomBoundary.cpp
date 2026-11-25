// Fill out your copyright notice in the Description page of Project Settings.


#include "Level/DSRoomBoundary.h"
#include "Components/BoxComponent.h"
#include "Components/ArrowComponent.h"
#include "Components/CapsuleComponent.h"
#include "Character/DSCharacterPlayer.h"
#include "Subsystem/DSRoomSubsystem.h"

// Sets default values
ADSRoomBoundary::ADSRoomBoundary()
{
	PrimaryActorTick.bCanEverTick = false;

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetBoxExtent(FVector(100.f, 150.f, 100.f));
	TriggerBox->SetCollisionProfileName(TEXT("Trigger"));
	SetRootComponent(TriggerBox);

	DirectionArrow = CreateDefaultSubobject<UArrowComponent>(TEXT("DirectionArrow"));
	DirectionArrow->SetupAttachment(TriggerBox);
	DirectionArrow->SetArrowColor(FLinearColor::Yellow);
	DirectionArrow->ArrowSize = 3.f;

	FadeOutTime = 0.15f;
	FadeInTime = 0.15f;
}

// Called when the game starts or when spawned
void ADSRoomBoundary::BeginPlay()
{
	Super::BeginPlay();

	TriggerBox->OnComponentBeginOverlap.AddUniqueDynamic(this, &ADSRoomBoundary::OnTriggerBeginOverlap);
	TriggerBox->OnComponentEndOverlap.AddUniqueDynamic(this, &ADSRoomBoundary::OnTriggerEndOverlap);
}

void ADSRoomBoundary::OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	ADSCharacterPlayer* Player = GetPlayerFromOverlap(OtherActor, OtherComp);
	UDSRoomSubsystem* RoomSubsystem = GetWorld() ? GetWorld()->GetSubsystem<UDSRoomSubsystem>() : nullptr;
	if (!Player || !RoomSubsystem)
	{
		return;
	}

	bEnteredFromA = IsOnSideA(Player->GetActorLocation());
	const TSoftObjectPtr<UWorld>& FromRoom = bEnteredFromA ? RoomA : RoomB;
	const TSoftObjectPtr<UWorld>& ToRoom = bEnteredFromA ? RoomB : RoomA;

	bTransitionStarted = RoomSubsystem->BeginBoundaryTransition(this, FromRoom, ToRoom, FadeOutTime, FadeInTime);
}

void ADSRoomBoundary::OnTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	ADSCharacterPlayer* Player = GetPlayerFromOverlap(OtherActor, OtherComp);
	if (!Player || !bTransitionStarted)
	{
		return;
	}
	bTransitionStarted = false;

	UDSRoomSubsystem* RoomSubsystem = GetWorld() ? GetWorld()->GetSubsystem<UDSRoomSubsystem>() : nullptr;
	if (!RoomSubsystem)
	{
		return;
	}

	// 들어온 쪽과 반대편으로 나갔으면 다음 방으로 넘어간 것
	const bool bExitedOnSideA = IsOnSideA(Player->GetActorLocation());
	RoomSubsystem->EndBoundaryTransition(this, bExitedOnSideA != bEnteredFromA);
}

// Called every frame
void ADSRoomBoundary::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

FVector ADSRoomBoundary::GetSidePoint(bool bSideA) const
{
	const float Depth = TriggerBox->GetScaledBoxExtent().X + 50.f;	// 50.0f: 여유 공간
	return GetActorLocation() + GetActorForwardVector() * (bSideA ? -Depth : Depth);
}

ADSCharacterPlayer* ADSRoomBoundary::GetPlayerFromOverlap(AActor* OtherActor, UPrimitiveComponent* OtherComp) const
{
	ADSCharacterPlayer* Player = Cast<ADSCharacterPlayer>(OtherActor);
	if (Player && OtherComp == Player->GetCapsuleComponent())
	{
		return Player;
	}
	return nullptr;
}

bool ADSRoomBoundary::IsOnSideA(const FVector& Location) const
{
	return FVector::DotProduct(Location - GetActorLocation(), GetActorForwardVector()) < 0.f;
}

