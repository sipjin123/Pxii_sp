#pragma once
#include "PxiiAnimationData.h"
#include "PxiiAnimationHandler.generated.h"

UCLASS(Blueprintable)
class PXII_API UPxiiAnimationHandler : public UActorComponent
{
	GENERATED_BODY()
	
public:

	UPROPERTY(EditDefaultsOnly)
	TObjectPtr<UPxiiAnimationData> AnimationData;

	UFUNCTION(BlueprintPure)
	UAnimMontage* GetFlinchAnimation(EHitDirection HitDirection);

	UFUNCTION(BlueprintPure)
	UAnimMontage* GetKnockbackAnimation(EHitDirection HitDirection);
};
