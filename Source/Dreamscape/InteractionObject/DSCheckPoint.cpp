// Fill out your copyright notice in the Description page of Project Settings.


#include "InteractionObject/DSCheckPoint.h"
#include "Components/ArrowComponent.h"
#include "Components/WidgetComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "LevelUtils.h"

#include "Character/DSCharacterPlayer.h"
#include "Subsystem/DSRoomSubsystem.h"
#include "UI/DSInteractoinWidget.h"

ADSCheckPoint::ADSCheckPoint()
{
	PrimaryActorTick.bCanEverTick = true;

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
	SetRootComponent(MeshComponent);

	// 매달린 부품. 위치는 소켓이 정하므로 코드에 좌표를 두지 않는다
	// 흔들릴 때 플레이어를 밀지 않도록 콜리전은 끈다
	BellMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BellMesh"));
	BellMesh->SetupAttachment(MeshComponent, TEXT("Bell"));
	BellMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	ClapperMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ClapperMesh"));
	ClapperMesh->SetupAttachment(BellMesh, TEXT("Clapper"));
	ClapperMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static const TCHAR* ChimeSockets[] = { TEXT("Chime_01"), TEXT("Chime_02"), TEXT("Chime_03"), TEXT("Chime_04"), TEXT("Chime_05") };
	for (int32 i = 0; i < UE_ARRAY_COUNT(ChimeSockets); ++i)
	{
		const FName CompName(*FString::Printf(TEXT("ChimeMesh%02d"), i + 1));
		UStaticMeshComponent* Chime = CreateDefaultSubobject<UStaticMeshComponent>(CompName);
		Chime->SetupAttachment(MeshComponent, FName(ChimeSockets[i]));
		Chime->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		ChimeMeshes.Add(Chime);
	}

	// SpawnPoint
	SpawnPoint = CreateDefaultSubobject<UArrowComponent>(TEXT("SpawnPoint"));
	SpawnPoint->SetupAttachment(RootComponent);
	SpawnPoint->SetRelativeLocation(FVector(150.f, 0.f, 100.f));

	InteractionWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("InteractionWidgetComponent"));
	InteractionWidgetComponent->SetupAttachment(RootComponent);
	InteractionWidgetComponent->SetWidgetSpace(EWidgetSpace::Screen);
	InteractionWidgetComponent->SetDrawSize(FVector2D(300.f, 50.f));
	InteractionWidgetComponent->SetVisibility(false);
}

void ADSCheckPoint::AddSwingImpulse(const FVector& WorldDirection, float Strength)
{
	// 부품 회전은 받침(액터) 기준이므로 방향을 로컬로 바꾼다
	const FVector Local = GetActorTransform().InverseTransformVectorNoScale(WorldDirection);
	const FVector2D Dir = FVector2D(Local.X, Local.Y).GetSafeNormal();
	if (Dir.IsNearlyZero())
	{
		return;
	}

	for (FDSSwingPart& Part : SwingParts)
	{
		// 추는 직접 밀지 않는다. 종의 관성으로 따라 흔들린다
		if (Part.ParentIndex != INDEX_NONE)
		{
			continue;
		}
		// 풍경끼리 똑같이 움직이지 않도록 세기를 조금씩 다르게 준다
		Part.Velocity += Dir * Strength * FMath::FRandRange(0.7f, 1.3f);
	}
}

void ADSCheckPoint::BeginPlay()
{
	Super::BeginPlay();

	// 다시 보일 때마다 처음부터 다시 만듬
	BuildSwingParts();

	// 다시 보일 때마다 불려도 같은 결과
	// 바인딩 없음
	if (InteractionWidgetComponent && InteractionWidgetClass)
	{
		InteractionWidgetComponent->SetWidgetClass(InteractionWidgetClass);
		if (UDSInteractoinWidget* Widget = Cast<UDSInteractoinWidget>(InteractionWidgetComponent->GetUserWidgetObject()))
		{
			Widget->SetPromptText(FText::FromString(CheckpointTip));
			Widget->SetBindKeyText(FText::FromString("E"));
		}
	}
}

void ADSCheckPoint::BuildSwingParts()
{
	SwingParts.Reset();

	// 부모가 자식보다 먼저 들어가야 Tick에서 부모 가속도를 먼저 계산
	const int32 BellIndex = AddSwingPart(BellMesh, INDEX_NONE);
	AddSwingPart(ClapperMesh, BellIndex);

	for (UStaticMeshComponent* Chime : ChimeMeshes)
	{
		AddSwingPart(Chime, INDEX_NONE);
	}
}

int32 ADSCheckPoint::AddSwingPart(UStaticMeshComponent* Mesh, int32 ParentIndex)
{
	// BP에서 메시를 지정하지 않은 부품은 패스
	if (!Mesh || !Mesh->GetStaticMesh())
	{
		return INDEX_NONE;
	}

	FDSSwingPart& Part = SwingParts.AddDefaulted_GetRef();
	Part.Mesh = Mesh;
	Part.ParentIndex = ParentIndex;
	Part.NoisePhase = FMath::FRandRange(0.f, 100.f);

	// 매단 점에서 무게중심까지
	// 길이가 다른 풍경은 저절로 서로 다른 박자로 흔들림
	const float LengthM = Mesh->GetStaticMesh()->GetBounds().BoxExtent.Z * 2.f / 100.f;
	Part.Stiffness = 9.8f / FMath::Max(LengthM * 0.6f, 0.05f);

	return SwingParts.Num() - 1;
}

void ADSCheckPoint::Interact(ADSCharacterPlayer* Player)
{
	UDSRoomSubsystem* RoomSubsystem = GetWorld()->GetSubsystem<UDSRoomSubsystem>();
	if (!RoomSubsystem)
	{
		return;
	}

	// 자기가 속한 서브레벨 = 방
	ULevelStreaming* MyRoom = FLevelUtils::FindStreamingLevel(GetLevel());
	if (!MyRoom)
	{
		UE_LOG(LogTemp, Warning, TEXT("[ADSCheckpoint] %s는 방 서브레벨에 있어야 합니다"), *GetName());
		return;
	}

	RoomSubsystem->SetRespawnPoint(SpawnPoint->GetComponentTransform(), MyRoom);

	// 플레이어 반대쪽으로 흔들린다
	if (Player)
	{
		AddSwingImpulse(GetActorLocation() - Player->GetActorLocation(), InteractImpulse);
	}

	OnCheckpointActivated();
}

void ADSCheckPoint::OnFocus()
{
	if (InteractionWidgetComponent)
	{
		InteractionWidgetComponent->SetVisibility(true);
	}
}

void ADSCheckPoint::OnFocusLost()
{
	if (InteractionWidgetComponent)
	{
		InteractionWidgetComponent->SetVisibility(false);
	}
}

void ADSCheckPoint::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// 히치로 프레임이 길어지면 진자가 발산하므로 상한을 둔다
	const float Dt = FMath::Min(DeltaSeconds, 1.f / 30.f);
	const float Time = GetWorld()->GetTimeSeconds();

	TArray<FVector2D, TInlineAllocator<8>> Accels;
	Accels.SetNumZeroed(SwingParts.Num());

	for (int32 i = 0; i < SwingParts.Num(); ++i)
	{
		FDSSwingPart& Part = SwingParts[i];

		const FVector2D Wind(
			FMath::PerlinNoise1D(Time * WindFrequency + Part.NoisePhase),
			FMath::PerlinNoise1D(Time * WindFrequency + Part.NoisePhase + 37.f));

		FVector2D Accel = Part.Angle * -Part.Stiffness - Part.Velocity * SwingDamping + Wind * WindStrength;

		// 추의 회전은 종 기준이라, 종이 가속하면 추는 반대로 남는다
		if (Accels.IsValidIndex(Part.ParentIndex))
		{
			Accel -= Accels[Part.ParentIndex] * ClapperInertia;
		}
		Accels[i] = Accel;

		Part.Velocity += Accel * Dt;
		Part.Angle = (Part.Angle + Part.Velocity * Dt).ClampAxes(-MaxSwingAngle, MaxSwingAngle);

		// Pitch +: 아래 끝이 +X로 간다 / Roll +: 아래 끝이 -Y로 간다 → Roll에는 부호를 뒤집어 넣는다
		Part.Mesh->SetRelativeRotation(FRotator(Part.Angle.X, 0.f, -Part.Angle.Y));
	}
}

