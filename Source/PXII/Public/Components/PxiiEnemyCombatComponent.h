// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/PxiiCombatComponent.h"
#include "Data/PxiiEnemySfxData.h"
#include "PxiiEnemyCombatComponent.generated.h"

/**
 * 
 */

UCLASS(Blueprintable, BlueprintType, ClassGroup=(Combat), meta=(BlueprintSpawnableComponent))
class PXII_API UPxiiEnemyCombatComponent : public UPxiiCombatComponent
{
	GENERATED_BODY()

public:
	
	UPxiiEnemyCombatComponent();

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void PlayIdleSFX();
	void PlayIdleSFX_Implementation();

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void PlayEnemyPainGrunt();
	void PlayEnemyPainGrunt_Implementation();

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void PlayEnemyAttackGrunt();
	void PlayEnemyAttackGrunt_Implementation();

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void PlayEnemyDiscoveryGrunt();
	void PlayEnemyDiscoveryGrunt_Implementation();
	
private:

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = true))
	TObjectPtr<UPxiiEnemySfxdata> EnemySFXMap;
	
};
