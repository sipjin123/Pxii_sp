#pragma once
#include "Data/PxiiAnimationData.h"
#include "..\Data\PxiiAnimationHandler.h"
#include "PxiiEnemyAnimationHandler.generated.h"

UCLASS(Blueprintable)
class PXII_API UPxiiEnemyAnimationHandler : public UPxiiAnimationHandler
{
	GENERATED_BODY()
	
public:
	
	UFUNCTION(BlueprintPure)
	UAnimMontage* GetBlockFlinchAnimation();

	UFUNCTION(BlueprintPure)
	UAnimMontage* GetParriedKnockback();
	
	UFUNCTION(BlueprintPure)
    UAnimMontage* GetDeathAnimation();
};
