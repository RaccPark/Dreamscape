// Fill out your copyright notice in the Description page of Project Settings.


#include "InteractionObject/Trigger/DSBossTrigger.h"
#include "Components/BoxComponent.h"
#include "DSBossEncounterManager.h"

ADSBossTrigger::ADSBossTrigger()
{

}

void ADSBossTrigger::BeginPlay()
{
	Super::BeginPlay();

	OnTriggerActivatedDelegate.AddUniqueDynamic(this, &ADSBossTrigger::HandleTriggered);

	// 보스전이 리셋되면 다시 밟을 수 있게
	if (EncounterManager)
	{
		EncounterManager->OnEncounterReset.AddUniqueDynamic(this, &ADSBossTrigger::HandleEncounterReset);
	}
}

void ADSBossTrigger::HandleTriggered(AActor* TriggeringActor)
{
	if (!EncounterManager)
	{
		return;
	}

	EncounterManager->StartEncounter();
}

void ADSBossTrigger::HandleEncounterReset()
{
	ResetTrigger();
}
