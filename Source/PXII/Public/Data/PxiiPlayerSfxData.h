#pragma once
#include "Components/PxiiCombatComponent.h"
#include "PxiiPlayerSfxData.generated.h"

UCLASS(BlueprintType)
class PXII_API UPxiiPlayerSfxData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FSfxVariationData PlayerAttackGrunt;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FSfxVariationData PlayerPainGrunt;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<TObjectPtr<USoundBase>> PlayerBarkIdle;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<TObjectPtr<USoundBase>> PlayerBarkReceiveDamage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<TObjectPtr<USoundBase>> PlayerBarkInflictDamage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<TObjectPtr<USoundBase>> PlayerBarkLowHealth;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<TObjectPtr<USoundBase>> PlayerBarkDiscoverEnemy;
};
