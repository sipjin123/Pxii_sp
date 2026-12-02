// Fill out your copyright notice in the Description page of Project Settings.


#include "Components/PxiiEnemyCombatComponent.h"


UPxiiEnemyCombatComponent::UPxiiEnemyCombatComponent()
{
}

void UPxiiEnemyCombatComponent::PlayIdleSFX_Implementation()
{
	if(EnemySFXMap == nullptr)
	{
		return;
	}
	
	PlayRandomSfxVariation(EnemySFXMap->EnemyIdle);
}

void UPxiiEnemyCombatComponent::PlayEnemyPainGrunt_Implementation()
{
	if(EnemySFXMap == nullptr)
	{
		return;
	}
	
	PlayRandomSfxVariation(EnemySFXMap->EnemyPainGrunt);
}

void UPxiiEnemyCombatComponent::PlayEnemyAttackGrunt_Implementation()
{
	if(EnemySFXMap == nullptr)
	{
		return;
	}
	
	PlayRandomSfxVariation(EnemySFXMap->EnemyAttackGrunt);
}

void UPxiiEnemyCombatComponent::PlayEnemyDiscoveryGrunt_Implementation()
{
	if(EnemySFXMap == nullptr)
	{
		return;
	}
	
	PlayRandomSfxVariation(EnemySFXMap->EnemyDiscovery);
}
