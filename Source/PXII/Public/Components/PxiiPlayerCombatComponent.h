// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "PxiiEffectDisplayComponent.h"
#include "Character/PxiiCharacter.h"
#include "Components/PxiiCombatComponent.h"
#include "Data/PxiiPlayerImpactData.h"
#include "Kismet/KismetSystemLibrary.h"
#include "PxiiPlayerCombatComponent.generated.h"


/**
 * 
 */
UENUM(BlueprintType)
enum class EPxiiYinYangType : uint8
{
	Yin,
	Yang
};

UENUM(BlueprintType)
enum class EWeaponType : uint8
{
	Invalid,
	Armblade,
	Blaster
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnWeaponActiveUpdated);

UCLASS(Blueprintable, BlueprintType, ClassGroup=(Combat), meta=(BlueprintSpawnableComponent))
class PXII_API UPxiiPlayerCombatComponent : public UPxiiCombatComponent
{
	GENERATED_BODY()

public:
	
	UPxiiPlayerCombatComponent();

	UPROPERTY(BlueprintAssignable)
	FOnWeaponActiveUpdated OnWeaponActiveUpdated;
	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void HideActiveWeapon();
	virtual void HideActiveWeapon_Implementation();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void PlayIdleBark();
	virtual void PlayIdleBark_Implementation();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void PlayPainGrunt();
	virtual void PlayPainGrunt_Implementation();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void PlayInflictDamageBark();
	virtual void PlayInflictDamageBark_Implementation();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void PlayReceiveDamageBark();
	virtual void PlayReceiveDamageBark_Implementation();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void PlayLowHealthBark();
	virtual void PlayLowHealthBark_Implementation();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void PlayDiscoverEnemyBark();
	virtual void PlayDiscoverEnemyBark_Implementation();

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void PlayAttackGrunt();
	void PlayAttackGrunt_Implementation();
	
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void PlayRandomSFXFromMap(const TArray<USoundBase*>& soundMap);
	virtual void PlayRandomSFXFromMap_Implementation(const TArray<USoundBase*>& soundMap);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void PlayRandomGrunt(FAttackGruntSfx grunt);
	virtual void PlayRandomGrunt_Implementation(FAttackGruntSfx grunt);
	
	void CheckActiveWeapon(EWeaponType weaponType);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	bool HasEnemyOnSight();
	virtual bool HasEnemyOnSight_Implementation();
	
protected:

	// Called when the game starts
	virtual void BeginPlay() override;

	void OnAbilityActivated(UGameplayAbility* ActivatedAbility);
	void OnAbilityEnded(UGameplayAbility* ActivatedAbility);

	UPxiiEffectDisplayComponent* GetEffectDisplayComp();

	UFUNCTION(BlueprintPure)
	UCameraShakeAsset* GetCameraShakeImpact(EHitImpact hitImpact);

private:

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (AllowPrivateAccess = true))
	TObjectPtr<UPxiiPlayerSfxData> PlayerSfxData;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (AllowPrivateAccess = true))
	TObjectPtr<UPxiiPlayerImpactData> PlayerImpactData;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (AllowPrivateAccess = true))
	TArray<TSubclassOf<UGameplayAbility>> RangeAttackClasses;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (AllowPrivateAccess = true))
	TArray<TSubclassOf<UGameplayAbility>> MeleeAttackClasses;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (AllowPrivateAccess = true))
	TObjectPtr<APxiiCharacter> OwnerCharacter;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (AllowPrivateAccess = true))
	TObjectPtr<UPxiiEffectDisplayComponent> EffectDisplayComp;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (AllowPrivateAccess = true))
	float ArmbladeWeaponTimer = 3.0f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (AllowPrivateAccess = true))
	float BlasterWeaponTimer = 2.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (AllowPrivateAccess = true))
	float SphereTraceRadius = 1000.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (AllowPrivateAccess = true))
	float ConeAngle = 90.0f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (AllowPrivateAccess = true))
	EWeaponType ActiveWeapon = EWeaponType::Invalid;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (AllowPrivateAccess = true))
	TArray<TObjectPtr<UGameplayAbility>>PendingAbilitiesToEnd;
	
	FTimerHandle LastAttackTimer;

	UPROPERTY(BlueprintReadOnly,  meta = (AllowPrivateAccess = true))
	int32 ActiveRangeAbility;

	UPROPERTY(BlueprintReadOnly,  meta = (AllowPrivateAccess = true))
	int32 ActiveMeleeAbility;
};
