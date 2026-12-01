#include "Components/PxiiArmbladeComponent.h"
#include "Data/PxiiArmbladeEffectData.h"
#include "Kismet/GameplayStatics.h"

void UPxiiArmbladeComponent::ApplyHitStop_Implementation(EHitImpact hitImpact)
{
	HitImpactType = hitImpact;
}

void UPxiiArmbladeComponent::ResetHitStop_Implementation()
{
	
}

void UPxiiArmbladeComponent::ShowImpactVfx_Implementation(const FVector& impactLocation, const FVector& hitDirection)
{
	OnImpactSuccess();	
}

void UPxiiArmbladeComponent::PlayCameraShake_Implementation(EHitImpact hitImpact)
{
	
}

void UPxiiArmbladeComponent::OnImpactSuccess_Implementation()
{
	
}
