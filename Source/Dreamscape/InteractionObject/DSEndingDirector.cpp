// Fill out your copyright notice in the Description page of Project Settings.


#include "InteractionObject/DSEndingDirector.h"
#include "InteractionObject/Trigger/DSBossEncounterManager.h"
#include "Character/Enemy/DSBossCharacterBase.h"
#include "GameMode/DSPlayerController.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"

ADSEndingDirector::ADSEndingDirector()
{
	// 엔딩이 시작될 때만 켠다
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	StartDelay = 0.8f;
	CameraOffset = FVector(700.f, 0.f, 250.f);
	LookAtOffset = FVector::ZeroVector;
	CameraFOV = 35.f;
	BlendTime = 0.f;
	PushInDistance = 150.f;
	ShotDuration = 4.f;
	FadeOutTime = 1.5f;

	Phase = EPhase::Idle;
	PhaseElapsed = 0.f;
}

void ADSEndingDirector::BeginPlay()
{
	Super::BeginPlay();

	if (EncounterManager)
	{
		EncounterManager->OnEncounterFinished.AddUniqueDynamic(this, &ADSEndingDirector::HandleEncounterFinished);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[ADSEndingDirector] EncounterManager가 지정되지 않았습니다"));
	}
}

void ADSEndingDirector::HandleEncounterFinished(ADSBossCharacterBase* Boss)
{
	if (Phase != EPhase::Idle || !Boss)
	{
		return;
	}

	EndingBoss = Boss;

	if (ADSPlayerController* PC = GetDSPlayerController())
	{
		// 입력 차단 + 커스텀 포인터 숨김(ApplyCursorForMode)
		PC->ChangeInputMode(EPlayerInputMode::Cinematic);
		PC->SetHUDVisible(false);
	}

	Phase = EPhase::Delay;
	PhaseElapsed = 0.f;
	SetActorTickEnabled(true);
}

void ADSEndingDirector::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// 막타 히트스톱(전역 시간 지연)과 무관하게 실제 시간으로
	PhaseElapsed += GetWorld()->DeltaRealTimeSeconds;

	switch (Phase)
	{
	case EPhase::Delay:
		if (PhaseElapsed >= StartDelay)
		{
			BeginShot();
		}
		break;

	case EPhase::Shot:
		if (EndingCamera && ShotDuration > 0.f)
		{
			const float Alpha = FMath::Clamp(PhaseElapsed / ShotDuration, 0.f, 1.f);
			const FVector Direction = (ShotLookAt - ShotStartLocation).GetSafeNormal();
			const float PushIn = PushInDistance * FMath::InterpEaseOut(0.f, 1.f, Alpha, 2.f);
			EndingCamera->SetActorLocation(ShotStartLocation + Direction * PushIn);
		}
		if (PhaseElapsed >= ShotDuration)
		{
			BeginFadeOut();
		}
		break;

	case EPhase::FadeOut:
		if (PhaseElapsed >= FadeOutTime)
		{
			Finish();
		}
		break;

	default:
		break;
	}
}

void ADSEndingDirector::BeginShot()
{
	Phase = EPhase::Shot;
	PhaseElapsed = 0.f;

	ADSBossCharacterBase* Boss = EndingBoss.Get();
	ADSPlayerController* PC = GetDSPlayerController();
	if (!Boss || !PC)
	{
		BeginFadeOut();
		return;
	}

	// 사망 위치·방향이 매번 달라도 같은 구도가 되게 보스 Yaw 기준
	const FRotator BossYaw(0.f, Boss->GetActorRotation().Yaw, 0.f);
	ShotStartLocation = Boss->GetActorLocation() + BossYaw.RotateVector(CameraOffset);
	ShotLookAt = Boss->GetActorLocation() + LookAtOffset;

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	EndingCamera = GetWorld()->SpawnActor<ACameraActor>(ShotStartLocation, (ShotLookAt - ShotStartLocation).Rotation(), SpawnParams);
	if (!EndingCamera)
	{
		BeginFadeOut();
		return;
	}

	UCameraComponent* CameraComponent = EndingCamera->GetCameraComponent();
	CameraComponent->SetFieldOfView(CameraFOV);
	// CameraActor 기본값은 화면비 고정(레터박스)
	CameraComponent->bConstrainAspectRatio = false;

	PC->SetViewTargetWithBlend(EndingCamera, BlendTime);
}

void ADSEndingDirector::BeginFadeOut()
{
	Phase = EPhase::FadeOut;
	PhaseElapsed = 0.f;

	ADSPlayerController* PC = GetDSPlayerController();
	if (PC && PC->PlayerCameraManager)
	{
		// UI와 포인터를 숨겨서 카메라 페이드만으로 화면 전체가 덮게
		PC->PlayerCameraManager->StartCameraFade(0.f, 1.f, FadeOutTime, FLinearColor::Black, false, true);
	}
}

void ADSEndingDirector::Finish()
{
	Phase = EPhase::Done;
	SetActorTickEnabled(false);

	if (ADSPlayerController* PC = GetDSPlayerController())
	{
		PC->ReturnToMainMenu();
	}
}

ADSPlayerController* ADSEndingDirector::GetDSPlayerController() const
{
	return Cast<ADSPlayerController>(UGameplayStatics::GetPlayerController(this, 0));
}

