// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/Inventory/DSItemData.h"
#include "DSInventorySlot.generated.h"

/**
 * 
 */
USTRUCT(BlueprintType)
struct FInventorySlot
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Inventory")
	UDSItemData* ItemData;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Inventory")
	int32 Quantity;

	FInventorySlot() : ItemData(nullptr), Quantity(0)
	{
	}

	FInventorySlot(UDSItemData* InItemData, int32 InQuantity) : ItemData(InItemData), Quantity(InQuantity)
	{
	}

	bool IsEmpty() const
	{
		return ItemData == nullptr || Quantity <= 0;
	}
};

// 레벨 전환 간 유지되는 인벤토리
// ItemData는 데이터 에셋이라 포인터 그대로 들고 감
USTRUCT()
struct FDSInventorySnapshot
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FInventorySlot> WeaponSlots;

	UPROPERTY()
	TArray<FInventorySlot> CollectibleSlots;

	UPROPERTY()
	int32 Currency = 0;

	// 무기 액터는 레벨과 함께 사라지므로 슬롯 번호만 기억해 다시 장착
	UPROPERTY()
	int32 EquippedWeaponSlotIndex = INDEX_NONE;
};
