#pragma once
#include "GameplayTagContainer.h"
#include "NiagaraSystem.h"
#include "PxiiEnemyHitImpactMapData.generated.h"

UCLASS(BlueprintType)
class PXII_API UPxiiEnemyHitImpactMapData : public UPrimaryDataAsset
{
	GENERATED_BODY()
	
public:

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TMap<FGameplayTag, TObjectPtr<UNiagaraSystem>> HitImpactMap;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TMap<FGameplayTag, TObjectPtr<UNiagaraSystem>> DirectionalImpactMap;
};
