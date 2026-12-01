// Fill out your copyright notice in the Description page of Project Settings.


#include "Components/PxiiPlayerCombatComponent.h"
#include "AbilitySystemComponent.h"
#include "Character/PxiiNPC.h"
#include "Components/SkeletalMeshComponent.h"
#include "Data/PxiiPlayerImpactData.h"
#include "Data/PxiiTags.h"
#include "GAS/PxiiGameplayAbilityBase.h"
#include "Kismet/GameplayStatics.h"
#include "Utility/PXIILogUtility.h"

UPxiiPlayerCombatComponent::UPxiiPlayerCombatComponent()
{
}

bool UPxiiPlayerCombatComponent::HasEnemyOnSight_Implementation()
{
	TArray<FHitResult> HitResults;

	const FVector Start = GetOwner()->GetActorLocation();

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(GetOwner());

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);

	const bool bHit = GetWorld()->SweepMultiByObjectType(
		HitResults,
		Start,
		Start,
		FQuat::Identity,
		ObjectParams,
		FCollisionShape::MakeSphere(SphereTraceRadius),
		QueryParams
	);

	if(!bHit)
	{
		return false;
	}
	
	bool hasEnemyOnSight = false;
	for(auto hitResult : HitResults)
	{
		AActor* hitActor = hitResult.GetActor();
		APxiiNPC* Enemy = Cast<APxiiNPC>(hitActor);
		if(Enemy == nullptr)
		{
			continue;
		}
		
		const FVector ToEnemy =	(Enemy->GetActorLocation() - GetOwner()->GetActorLocation()).GetSafeNormal();
		const FVector Forward = GetOwner()->GetActorForwardVector();

		const float Dot = FVector::DotProduct(Forward, ToEnemy);

		const float MinDot = FMath::Cos(FMath::DegreesToRadians(ConeAngle * 0.5f));
		const bool bIsInCone = Dot >= MinDot;
		if(bIsInCone)
		{
			hasEnemyOnSight = true;
			break;
		}
	}
	
	return hasEnemyOnSight;
}

// Called when the game starts
void UPxiiPlayerCombatComponent::BeginPlay()
{
	Super::BeginPlay();

	UPxiiAbilitySystemComponent* ASC = GetOwner()->GetComponentByClass<UPxiiAbilitySystemComponent>();

	if(!OwnerCharacter)
	{
		OwnerCharacter = Cast<APxiiCharacter>(GetOwner());
	}
	if(!ASC)
	{
		return;
	}

	ASC->AbilityActivatedCallbacks.AddUObject(this, &UPxiiPlayerCombatComponent::OnAbilityActivated);
	ASC->AbilityEndedCallbacks.AddUObject(this, &UPxiiPlayerCombatComponent::OnAbilityEnded);
}

void UPxiiPlayerCombatComponent::OnAbilityActivated(UGameplayAbility* ActivatedAbility)
{
	bool isAttackClass = false;

	UPxiiGameplayAbilityBase* base = Cast<UPxiiGameplayAbilityBase>(ActivatedAbility);
	if(base)
	{
		if(GetEffectDisplayComp())
		{
			if(base->EffectDetails.ShowDisplayText)
			{
				EffectDisplayComp->ShowAbilityText(base->EffectDetails, true);
			}
		}
	}
	
	for(auto attackClass : MeleeAttackClasses)
	{
		if(ActivatedAbility->GetClass()->IsChildOf(attackClass))
		{
			ActiveMeleeAbility += 1;
			isAttackClass = true;
			PendingAbilitiesToEnd.Add(ActivatedAbility);
			CheckActiveWeapon(EWeaponType::Armblade);
			break;
		}
	}

	if(!isAttackClass)
	{
		for(auto attackClass : RangeAttackClasses)
		{
			if(ActivatedAbility->GetClass()->IsChildOf(attackClass))
			{
				ActiveRangeAbility += 1;
				PendingAbilitiesToEnd.Add(ActivatedAbility);
				PXII_LOG(ELogCategory::Combat, Log, TEXT("DZ_LOG:: ACTIVE ABILITY: %d"), ActiveRangeAbility);
				isAttackClass = true;
				CheckActiveWeapon(EWeaponType::Blaster);
				break;
			}
		}		
	}
	
	if(isAttackClass)
	{
		GetWorld()->GetTimerManager().ClearTimer(LastAttackTimer);
	}

}

void UPxiiPlayerCombatComponent::OnAbilityEnded(UGameplayAbility* ActivatedAbility)
{
	int reduction = 0;
	if(PendingAbilitiesToEnd.Contains(ActivatedAbility))
	{
		reduction = 1;
		PendingAbilitiesToEnd.Remove(ActivatedAbility);
	}
	
	float waitTime = 5.0f;
	if(ActiveWeapon == EWeaponType::Armblade)
	{
		
		ActiveMeleeAbility -= reduction;
		if(ActiveMeleeAbility > 0)
		{
			return;
		}
		waitTime = ArmbladeWeaponTimer;
	}
	else
	{
		ActiveRangeAbility -= reduction;
		PXII_LOG(ELogCategory::Combat, Log, TEXT("DZ_LOG:: ACTIVE ABILITY: %d"), ActiveRangeAbility);
		if(ActiveRangeAbility > 0)
		{
			return;
		}
		waitTime = BlasterWeaponTimer;
	}
	
	GetWorld()->GetTimerManager().SetTimer(
		LastAttackTimer,
		this,
		&UPxiiPlayerCombatComponent::HideActiveWeapon,
		waitTime,
		false
	);
}

UPxiiEffectDisplayComponent* UPxiiPlayerCombatComponent::GetEffectDisplayComp()
{
	if(EffectDisplayComp)
	{
		return EffectDisplayComp;
	}
	EffectDisplayComp = GetOwner()->GetComponentByClass<UPxiiEffectDisplayComponent>();
	return EffectDisplayComp;
}

UCameraShakeAsset* UPxiiPlayerCombatComponent::GetCameraShakeImpact(EHitImpact hitImpact)
{
	if(PlayerImpactData == nullptr)
	{
		return nullptr;
	}

	auto CameraShake = PlayerImpactData->ImpactCameraShake;
	if(CameraShake.IsEmpty())
	{
		return nullptr;
	}

	if(!CameraShake.Contains(hitImpact))
	{
		return nullptr;
	}

	return CameraShake[hitImpact];
}

// Called every frame
void UPxiiPlayerCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

void UPxiiPlayerCombatComponent::HideActiveWeapon_Implementation()
{
	if(ActiveWeapon == EWeaponType::Invalid)
	{
		return;
	}
	
	OwnerCharacter->CurrentWeaponMelee->HideWeapon();
	OwnerCharacter->CurrentWeaponRanged->HideWeapon();
	
	ActiveWeapon = EWeaponType::Invalid;
	OnWeaponActiveUpdated.Broadcast();
}

void UPxiiPlayerCombatComponent::PlayIdleBark_Implementation()
{
	if(PlayerSfxData == nullptr)
	{
		return;
	}
	
	PlayRandomSFXFromMap(PlayerSfxData->PlayerBarkIdle);
}

void UPxiiPlayerCombatComponent::PlayPainGrunt_Implementation()
{
	if(PlayerSfxData == nullptr)
	{
		return;
	}
	
	PlayRandomGrunt(PlayerSfxData->PlayerPainGrunt);
}

void UPxiiPlayerCombatComponent::PlayInflictDamageBark_Implementation()
{
	if(PlayerSfxData == nullptr)
	{
		return;
	}
	
	PlayRandomSFXFromMap(PlayerSfxData->PlayerBarkInflictDamage);
}

void UPxiiPlayerCombatComponent::PlayReceiveDamageBark_Implementation()
{
	if(PlayerSfxData == nullptr)
	{
		return;
	}
	
	PlayRandomSFXFromMap(PlayerSfxData->PlayerBarkReceiveDamage);
}

void UPxiiPlayerCombatComponent::PlayLowHealthBark_Implementation()
{
	if(PlayerSfxData == nullptr)
	{
		return;
	}
	
	PlayRandomSFXFromMap(PlayerSfxData->PlayerBarkLowHealth);
}

void UPxiiPlayerCombatComponent::PlayDiscoverEnemyBark_Implementation()
{
	if(PlayerSfxData == nullptr)
	{
		return;
	}
	
	PlayRandomSFXFromMap(PlayerSfxData->PlayerBarkDiscoverEnemy);
}

void UPxiiPlayerCombatComponent::PlayAttackGrunt_Implementation()
{
	if(PlayerSfxData == nullptr)
	{
		return;
	}
	
	PlayRandomGrunt(PlayerSfxData->PlayerAttackGrunt);
}

void UPxiiPlayerCombatComponent::PlayRandomSFXFromMap_Implementation(const TArray<USoundBase*>& soundMap)
{
	if(soundMap.IsEmpty())
	{
		return;
	}

	int32 soundIndex = FMath::RandRange(0, soundMap.Num() - 1);
	USoundBase* soundCue = soundMap[soundIndex];
	if(!soundCue)
	{
		return;
	}

	UGameplayStatics::PlaySoundAtLocation(
		this,
		soundCue,
		GetOwner()->GetActorLocation(),
		FRotator::ZeroRotator
	);
}

void UPxiiPlayerCombatComponent::PlayRandomGrunt_Implementation(FAttackGruntSfx grunt)
{
	if(grunt.GruntSfx.IsEmpty())
	{
		return;
	}

	int32 soundIndex = FMath::RandRange(0, grunt.GruntSfx.Num() - 1);
	USoundBase* soundCue = grunt.GruntSfx[soundIndex];
	if(!soundCue)
	{
		return;
	}

	const float MinVolume = FMath::Min(grunt.MinVolumeMultiplier, grunt.MaxVolumeMultiplier);
	const float MaxVolume = FMath::Max(grunt.MinVolumeMultiplier, grunt.MaxVolumeMultiplier);

	const float VolumeMult = FMath::FRandRange(MinVolume, MaxVolume);
	
	const float MinPitch = FMath::Min(grunt.MinPitchMultiplier, grunt.MaxPitchMultiplier);
	const float MaxPitch = FMath::Max(grunt.MinPitchMultiplier, grunt.MaxPitchMultiplier);

	const float PitchMult = FMath::FRandRange(MinPitch, MaxPitch);

	UGameplayStatics::PlaySoundAtLocation(
		this,
		soundCue,
		GetOwner()->GetActorLocation(),
		FRotator::ZeroRotator,
		VolumeMult,       // Volume multiplier
		PitchMult       // Pitch multiplier
	);
}

void UPxiiPlayerCombatComponent::CheckActiveWeapon(EWeaponType weaponType)
{
	if(ActiveWeapon == weaponType)
	{
		return;
	}

	if(weaponType == EWeaponType::Armblade)
	{
		PXII_LOG(ELogCategory::Ability, Log, TEXT("DZ_LOG:: Showing armblade"));

		ActiveWeapon = weaponType;
		OwnerCharacter->CurrentWeaponMelee->ShowWeapon(5.0f);
		OwnerCharacter->CurrentWeaponRanged->HideWeapon(5.0f);
	}
	else if(weaponType == EWeaponType::Blaster)
	{
		PXII_LOG(ELogCategory::Ability, Log, TEXT("DZ_LOG:: Showing Blaster"));

		ActiveWeapon = weaponType;
		OwnerCharacter->CurrentWeaponMelee->HideWeapon(5.0f);
		OwnerCharacter->CurrentWeaponRanged->ShowWeapon(5.0f);
	}
	OnWeaponActiveUpdated.Broadcast();
}
