#include "..\..\Public\Data\PxiiAnimationHandler.h"

UAnimMontage* UPxiiAnimationHandler::GetFlinchAnimation(EHitDirection HitDirection)
{
	if(AnimationData == nullptr)
	{
		return nullptr;
	}

	auto data = AnimationData->FlinchMap;
	if(!data.Contains(HitDirection))
	{
		return nullptr;
	}

	return data[HitDirection];
}

UAnimMontage* UPxiiAnimationHandler::GetKnockbackAnimation(EHitDirection HitDirection)
{
	if(AnimationData == nullptr)
	{
		return nullptr;
	}

	auto data = AnimationData->KnockbackMap;
	if(!data.Contains(HitDirection))
	{
		return nullptr;
	}

	return data[HitDirection];
}
