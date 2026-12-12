// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interface/DSDamageableInterface.h"
#include "DSDreamCrystal.generated.h"

UENUM()
enum class ECrystalState : uint8
{
	Unlocked,
	Locked,
	Destroyed
};

UCLASS()
class DREAMSCAPE_API ADSDreamCrystal : public AActor, public IDSDamageableInterface
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ADSDreamCrystal();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, Category = "Mesh")
	TObjectPtr<UStaticMeshComponent> StaticMeshComponent;

	UPROPERTY(EditAnywhere, Category = "State")
	ECrystalState CrystalState;

	UPROPERTY(EditAnywhere, Category = "State")
	FName StageId;

	bool bDestroyed;

	// 제자리 둥둥
	UPROPERTY(EditAnywhere, Category = "Float")
	float FloatAmplitude;	// 위아래 진폭 (유닛) 0이면 정지

	UPROPERTY(EditAnywhere, Category = "Float")
	float FloatPeriod;		// 한 번 오르내리는 데 걸리는 시간 (초)

private:
	FVector FloatBaseLocation;
	float FloatTime;
	bool bFloatBaseCaptured;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	virtual bool ApplyDamage(const FDSDamageInfo& DamageInfo) override;

private:
	void DestroyCrystal();
};
