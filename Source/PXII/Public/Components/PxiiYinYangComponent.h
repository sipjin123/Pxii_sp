#pragma once
#include "GameplayTagContainer.h"
#include "Components/ActorComponent.h"
#include "Data/PxiiYinYangData.h"
#include "AbilitySystemComponent.h"
#include "GAS/PxiiAbilitySystemComponent.h"
#include "PxiiYinYangComponent.generated.h"

UCLASS(Blueprintable)
class PXII_API UPxiiYinYangComponent : public UActorComponent
{
	GENERATED_BODY()
	
public:

	UFUNCTION(BlueprintCallable)
	virtual void BeginPlay() override;

	UFUNCTION()
	void ProcessDecayTimer();
	void StartDecayTimer();
	
	void OnYinChanged(const FOnAttributeChangeData& Data);
	void OnYangChanged(const FOnAttributeChangeData& Data);
	void OnMaxYinChanged(const FOnAttributeChangeData& Data);
	void OnMaxYangChanged(const FOnAttributeChangeData& Data);

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void OnValuesUpdate();
	void OnValuesUpdate_Implementation();
	
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void ApplyArmbladeCost();
	void ApplyArmbladeCost_Implementation();
	
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void ApplyCost(EWeaponResourceType WeaponType, float cost);
	void ApplyCost_Implementation(EWeaponResourceType WeaponType, float cost);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void ApplyYinYangStressEffect(EWeaponResourceType WeaponType);
	void ApplyYinYangStressEffect_Implementation(EWeaponResourceType WeaponType);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void DisableYinYangStressEffect(EWeaponResourceType WeaponType);
	void DisableYinYangStressEffect_Implementation(EWeaponResourceType WeaponType);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void ApplyYinYangOverwhelmEffect(EWeaponResourceType WeaponType);
	void ApplyYinYangOverwhelmEffect_Implementation(EWeaponResourceType WeaponType);
	
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void DisableYinYangOverwhelmEffect(EWeaponResourceType WeaponType);
	void DisableYinYangOverwhelmEffect_Implementation(EWeaponResourceType WeaponType);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void ApplyYinYangFullEffect(EWeaponResourceType WeaponType);
	void ApplyYinYangFullEffect_Implementation(EWeaponResourceType WeaponType);
	
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void DisableYinYangFullEffect(EWeaponResourceType WeaponType);
	void DisableYinYangFullEffect_Implementation(EWeaponResourceType WeaponType);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void ApplyHarmonyEffect();
	void ApplyHarmonyEffect_Implementation();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void DisableHarmonyEffect();
	void DisableHarmonyEffect_Implementation();

	FGameplayEffectSpecHandle GetCostEffect(EWeaponResourceType WeaponType, FGameplayEffectContextHandle context);
	FGameplayEffectSpecHandle GetStressEffect(EWeaponResourceType WeaponType, FGameplayEffectContextHandle context);
	FGameplayEffectSpecHandle GetOverwhelmEffect(EWeaponResourceType WeaponType, FGameplayEffectContextHandle context);
	FGameplayEffectSpecHandle GetFullEffect(EWeaponResourceType WeaponType, FGameplayEffectContextHandle context);

	UFUNCTION(BlueprintPure)
	UPxiiYinYangData* GetYinYangData();
	
protected:

	UFUNCTION(BlueprintPure)
	UPxiiAbilitySystemComponent* GetASC();
	
private:

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta=(AllowPrivateAccess = "true"))
	TObjectPtr<UPxiiYinYangData> YinYangData;

	UPROPERTY(EditDefaultsOnly)
	FGameplayTag YinTag;

	UPROPERTY(EditDefaultsOnly)
	FGameplayTag YangTag;

	UPROPERTY(BlueprintReadOnly, meta = (AllowPrivateAccess = true))
	float Yin;

	UPROPERTY(BlueprintReadOnly, meta = (AllowPrivateAccess = true))
	float Yang;

	UPROPERTY(BlueprintReadOnly, meta = (AllowPrivateAccess = true))
	float MaxYin;

	UPROPERTY(BlueprintReadOnly, meta = (AllowPrivateAccess = true))
	float MaxYang;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = true))
	float DecayDelayStart = 3.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = true))
	float DecayRate = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = true))
	float DecayDelta = 2.0f;

	UPROPERTY()
	float Delta = 0.16f;

	UPROPERTY()
	TObjectPtr<UPxiiAbilitySystemComponent> ASC;

	UPROPERTY()
	FActiveGameplayEffectHandle StressGEHandle;

	UPROPERTY()
	FActiveGameplayEffectHandle OverwhelmGEHandle;

	UPROPERTY()
	FActiveGameplayEffectHandle FullGEHandle;

	UPROPERTY()
	FActiveGameplayEffectHandle HarmonyGEHandle;

	UPROPERTY()
	FTimerHandle DecayTimerHandle;
};
