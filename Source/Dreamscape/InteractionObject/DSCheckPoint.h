// Fill out your copyright notice in the Description page of Project Settings.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interface/DSInteractableInterface.h"
#include "DSCheckPoint.generated.h"

 // 매달린 부품 하나의 흔들림 상태 (감쇠 진자)
 // Angle.X = 아래 끝이 +X로 가는 기울기, Angle.Y = 아래 끝이 +Y로 가는 기울기. 단위는 도
struct FDSSwingPart
{
	UStaticMeshComponent* Mesh = nullptr;
	FVector2D Angle = FVector2D::ZeroVector;
	FVector2D Velocity = FVector2D::ZeroVector;
	float Stiffness = 36.f;          // ω² = g / L. 메시 길이로 계산한다
	float NoisePhase = 0.f;          // 부품마다 바람 위상을 다르게
	int32 ParentIndex = INDEX_NONE;  // 추 → 종. 부모의 가속도를 관성으로 받는다
};

/**
 * 리스폰 지점. 방 서브레벨에 배치
 * 상호작용하면 자기 위치(SpawnPoint)와 소속 방을 UDSRoomSubsystem에 등록한다
 */
UCLASS()
class DREAMSCAPE_API ADSCheckPoint : public AActor, public IDSInteractableInterface
{
	GENERATED_BODY()

public:
	ADSCheckPoint();

	virtual void Interact(class ADSCharacterPlayer* Player) override;
	virtual void OnFocus() override;
	virtual void OnFocusLost() override;

	virtual void Tick(float DeltaSeconds) override;

	// 종을 흔든다. WorldDirection은 아래 끝이 밀려갈 수평 방향, Strength는 각속도(도/초)
	// 나중에 공격으로 때릴 때도 이걸 부른다
	UFUNCTION(BlueprintCallable, Category = "Checkpoint|Swing")
	void AddSwingImpulse(const FVector& WorldDirection, float Strength);

protected:
	virtual void BeginPlay() override;

	// 활성화 연출
	// BP에서? 코드에서? 추후 결정?
	UFUNCTION(BlueprintImplementableEvent, Category = "Checkpoint")
	void OnCheckpointActivated();

	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mesh")
	TObjectPtr<UStaticMeshComponent> MeshComponent;
	

	// 리스폰 위치와 방향
	// 화살표 방향 -> 리스폰 후 바라보는 방향
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Checkpoint")
	TObjectPtr<class UArrowComponent> SpawnPoint;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<class UWidgetComponent> InteractionWidgetComponent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction")
	TSubclassOf<class UDSInteractoinWidget> InteractionWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction")
	FString CheckpointTip = TEXT("저장");

	// 종
protected:
	// 매달린 부품. 받침 메시의 소켓(Bell, Chime_01~05)과 종의 소켓(Clapper)에 붙는다
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mesh")
	TObjectPtr<UStaticMeshComponent> BellMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mesh")
	TObjectPtr<UStaticMeshComponent> ClapperMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mesh")
	TArray<TObjectPtr<UStaticMeshComponent>> ChimeMeshes;

	// 흔들림 튜닝 (PIE에서 조정)
	UPROPERTY(EditAnywhere, Category = "Checkpoint|Swing")
	float SwingDamping = 1.5f;        // 클수록 빨리 멈춘다

	UPROPERTY(EditAnywhere, Category = "Checkpoint|Swing")
	float WindStrength = 60.f;        // 평소 바람. 진폭 = WindStrength / Stiffness 도

	UPROPERTY(EditAnywhere, Category = "Checkpoint|Swing")
	float WindFrequency = 0.4f;

	UPROPERTY(EditAnywhere, Category = "Checkpoint|Swing")
	float InteractImpulse = 150.f;    // 상호작용할 때 주는 각속도

	UPROPERTY(EditAnywhere, Category = "Checkpoint|Swing")
	float ClapperInertia = 1.f;       // 추가 종보다 늦게 따라오는 정도

	UPROPERTY(EditAnywhere, Category = "Checkpoint|Swing")
	float MaxSwingAngle = 35.f;

private:
	void BuildSwingParts();
	int32 AddSwingPart(UStaticMeshComponent* Mesh, int32 ParentIndex);

	TArray<FDSSwingPart> SwingParts;
};
