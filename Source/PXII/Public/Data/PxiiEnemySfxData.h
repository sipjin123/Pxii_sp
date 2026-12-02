#pragma once
#include "Components/PxiiCombatComponent.h"
#include "PxiiEnemySfxData.generated.h"

UCLASS(BlueprintType)
class PXII_API UPxiiEnemySfxdata : public UPrimaryDataAsset
{
	GENERATED_BODY()
	
public:

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FSfxVariationData EnemyIdle;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FSfxVariationData EnemyAttackGrunt;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FSfxVariationData EnemyPainGrunt;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FSfxVariationData EnemyDiscovery;
};
