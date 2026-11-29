// Fill out your copyright notice in the Description page of Project Settings.


#include "InteractionObject/DSDoor.h"

// Sets default values
ADSDoor::ADSDoor()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	DoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorMesh"));
	DoorMesh->SetupAttachment(Root);

	bIsOpen = false;
	bIsMoving = false;
	bInitializedOnce = false;
}

// Called when the game starts or when spawned
void ADSDoor::BeginPlay()
{
	Super::BeginPlay();
	InitializeOnce();
}

void ADSDoor::InitializeOnce()
{
	if (bInitializedOnce)
	{
		return;
	}
	bInitializedOnce = true;

	if (DoorCurve)
	{
		FOnTimelineFloat UpdateFunction;
		UpdateFunction.BindUFunction(this, FName("UpdateDoorRotation"));
		DoorTimeline.AddInterpFloat(DoorCurve, UpdateFunction);

		FOnTimelineEvent TimelineFinishedFunction;
		TimelineFinishedFunction.BindUFunction(this, FName("OnTimelineFinished"));
		DoorTimeline.SetTimelineFinishedFunc(TimelineFinishedFunction);
	}

	ClosedRotation = DoorMesh->GetRelativeRotation();
}

void ADSDoor::ActivateImmediate()
{
	// 숨긴 방의 문은 BeginPlay 전에 불릴 수 있다
	// ClosedRotation을 먼저 잡아야 열린 자세가 닫힌 자세로 저장되는 걸 막는다
	InitializeOnce();

	DoorTimeline.Stop();
	DoorTimeline.SetPlaybackPosition(DoorTimeline.GetTimelineLength(), false, false);
	DoorMesh->SetRelativeRotation(OpenRotation);
	bIsOpen = true;
	bIsMoving = false;
}

void ADSDoor::UpdateDoorRotation(float Alpha)
{
	FRotator NewRotation = FMath::Lerp(ClosedRotation, OpenRotation, Alpha);
	DoorMesh->SetRelativeRotation(NewRotation);
}

void ADSDoor::OnTimelineFinished()
{
	bIsMoving = false;
}

// Called every frame
void ADSDoor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	DoorTimeline.TickTimeline(DeltaTime);
}

void ADSDoor::Activate()
{
	if (bIsMoving)
	{
		return;
	}

	bIsMoving = true;

	if (bIsOpen)
	{
		DoorTimeline.Reverse();
	}
	else
	{
		DoorTimeline.Play();
	}

	bIsOpen = !bIsOpen;
}

void ADSDoor::ResetActivation()
{
	// BeginPlay에서 캡처한 처음 자세로 즉시 맞춤
	// 숨긴 방의 액터는 틱하지 않으므로 타임라인 재생이 아닌 바로 맞춤
	InitializeOnce();
	DoorTimeline.Stop();
	DoorTimeline.SetPlaybackPosition(0.f, false);
	DoorMesh->SetRelativeRotation(ClosedRotation);
	bIsOpen = false;
	bIsMoving = false;
}

