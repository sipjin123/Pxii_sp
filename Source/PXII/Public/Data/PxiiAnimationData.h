#pragma once
#include "Components/PxiiHitFeedbackComponent.h"
#include "PxiiAnimationData.generated.h"

UCLASS(BlueprintType)
class PXII_API UPxiiAnimationData : public UPrimaryDataAsset
{
	GENERATED_BODY()
	
public:
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TMap<EHitDirection, TObjectPtr<UAnimMontage>> FlinchMap;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TMap<EHitDirection, TObjectPtr<UAnimMontage>> KnockbackMap;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<TObjectPtr<UAnimMontage>> BlockFlinch;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UAnimMontage> DeathMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<TObjectPtr<UAnimMontage>> ParriedKnockback;
};
