// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DSEndingDirector.generated.h"


/*
*  보스 처치 후 엔딩
*  같은 서브레벨(보스방)의 보스전 매니저가 끝나면 보스를 정면에서 비추고, 페이드 아웃 후 메인 메뉴로 돌아간다
*/
UCLASS()
class DREAMSCAPE_API ADSEndingDirector : public AActor
{
	GENERATED_BODY()

public:
	ADSEndingDirector();

	virtual void Tick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;

	// 같은 서브레벨의 매니저
	// 다른 레벨이면 소프트 포인터가 필요
	UPROPERTY(EditAnywhere, Category = "Ending")
	TObjectPtr<class ADSBossEncounterManager> EncounterManager;

	// 보스 사망에서 카메라 전환까지의 실제 시간
	UPROPERTY(EditAnywhere, Category = "Ending", meta = (ClampMin = "0.0"))
	float StartDelay;

	// 보스 기준 카메라 위치 (보스 Yaw 기준, X = 보스 정면)
	UPROPERTY(EditAnywhere, Category = "Ending|Camera")
	FVector CameraOffset;

	// 바라볼 지점 = 보스 위치(캡슐 중심) + 이 값
	UPROPERTY(EditAnywhere, Category = "Ending|Camera")
	FVector LookAtOffset;

	UPROPERTY(EditAnywhere, Category = "Ending|Camera", meta = (ClampMin = "5.0", ClampMax = "170.0"))
	float CameraFOV;

	// 0 = 컷
	UPROPERTY(EditAnywhere, Category = "Ending|Camera", meta = (ClampMin = "0.0"))
	float BlendTime;

	// 샷 동안 바라보는 지점 쪽으로 다가가는 거리
	UPROPERTY(EditAnywhere, Category = "Ending|Camera", meta = (ClampMin = "0.0"))
	float PushInDistance;

	// 샷 유지 시간
	// 끝나면 페이드 시작
	UPROPERTY(EditAnywhere, Category = "Ending|Camera", meta = (ClampMin = "0.0"))
	float ShotDuration;

	UPROPERTY(EditAnywhere, Category = "Ending", meta = (ClampMin = "0.0"))
	float FadeOutTime;

private:
	enum class EPhase : uint8
	{
		Idle,
		Delay,
		Shot,
		FadeOut,
		Done
	};

	UFUNCTION()
	void HandleEncounterFinished(class ADSBossCharacterBase* Boss);

	void BeginShot();
	void BeginFadeOut();
	void Finish();

	class ADSPlayerController* GetDSPlayerController() const;

	EPhase Phase;
	float PhaseElapsed;

	TWeakObjectPtr<class ADSBossCharacterBase> EndingBoss;

	UPROPERTY()
	TObjectPtr<class ACameraActor> EndingCamera;

	FVector ShotStartLocation;
	FVector ShotLookAt;

};
