// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "PxiiArmbladeComponent.h"
#include "PxiiHitFeedbackComponent.h"
#include "PxiiYinYangComponent.h"
#include "Components/ActorComponent.h"
#include "Character/PxiiCharacter.h"
#include "Character/PxiiCharacterBase.h"
#include "Combat/PxiiDpsProjectile.h"
#include "Data/PxiiImpactMapData.h"
#include "Enum/PxiiDamageType.h"
#include "Kismet/KismetSystemLibrary.h"
#include "PxiiCombatComponent.generated.h"


class APxiiCharacterBase;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDisplayHitVfx, FVector, HitCoords);

USTRUCT(BlueprintType)
struct FSfxVariationData
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, Category = "Impact", meta = (ClampMin = -2.0f, ClampMax = 2.0f))
	TArray<TObjectPtr<USoundBase>> Sfx;

	UPROPERTY(EditAnywhere, Category = "Impact", meta = (ClampMin = -2.0f, ClampMax = 2.0f))
	float MinPitchMultiplier = 1.0f;
	UPROPERTY(EditAnywhere, Category = "Impact", meta = (ClampMin = -2.0f, ClampMax = 2.0f))
	float MaxPitchMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, Category = "Impact", meta = (ClampMin = 0.0f, ClampMax = 10.0f))
	float MinVolumeMultiplier = 1.0f;
	UPROPERTY(EditAnywhere, Category = "Impact", meta = (ClampMin = 0.0f, ClampMax = 10.0f))
	float MaxVolumeMultiplier = 1.0f;
	
};


UCLASS(Blueprintable, BlueprintType, ClassGroup=(Combat), meta=(BlueprintSpawnableComponent))
class PXII_API UPxiiCombatComponent:public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UPxiiCombatComponent();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	
	UFUNCTION(BlueprintCallable, Category="Combat")
	void TriggerProjectileTraceArc(FVector ImpactNormal, FVector ImpactLocation, float ArcHeight);

	UFUNCTION(BlueprintCallable, Category="Combat")
	void TriggerProjectileTrace(FVector ImpactNormal, FVector ImpactLocation, bool drawTrace = false);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void PlayRandomSfxVariation(FSfxVariationData variationData);
	virtual void PlayRandomSfxVariation_Implementation(FSfxVariationData variationData);
	
	// Line Trace Debug Parameters
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	bool ShowDebugLine;
	
	UFUNCTION(BlueprintCallable)
	void InitializeHitTrace(bool NewUseWeaponSocket, FVector SocketLoc, float LengthOverride, EHitEffectType NewHitEffectType, EHitDirection HitDirection, EHitImpact HitImpact, EHitImpact CameraImpact);

	UFUNCTION(BlueprintCallable)
	void SetWeaponCost(bool useWeaponCost, UResourceGenerationCost* GenerationCost);

	UPROPERTY(BlueprintReadWrite)
	bool UseWeaponSocket;
	
	UPROPERTY(BlueprintReadWrite)
	EHitEffectType HitEffectType;

	UPROPERTY(BlueprintReadOnly)
	EHitDirection HitDirectionType;

	UPROPERTY(BlueprintReadOnly)
	EHitImpact HitImpactType;
	
	UPROPERTY(BlueprintReadOnly)
	EHitImpact CameraImpactType;

	UPROPERTY(BlueprintReadOnly)
	FVector PreviousStartTrace;

	UPROPERTY(BlueprintReadOnly)
	FVector PreviousEndTrace;

	UPROPERTY(BlueprintReadOnly)
	FVector CurrentStartTrace;

	UPROPERTY(BlueprintReadOnly)
	FVector CurrentEndTrace;

	UPROPERTY(BlueprintReadOnly)
	bool HasPreviousTrace;
	
	UPROPERTY(BlueprintReadOnly)
	bool UseWeaponCost;
	
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UResourceGenerationCost> CustomHitCost;
	
	UFUNCTION(BlueprintCallable)
	void ProcessHitTrace(FVector SocketLoc);

	UFUNCTION(BlueprintCallable)
	void ProcessHitTraceLogic(FVector StartLoc, FVector EndLoc, bool drawTrace = false);

	UFUNCTION(BlueprintCallable)
	void FinalizeHitTraceLogic();

	UFUNCTION(BlueprintCallable)
	void EndHitTrace();

	UPROPERTY(EditAnywhere)
	bool UseSphere = false;
	
	UFUNCTION(BlueprintCallable)
	void ProcessDepthSlash(FVector EndLoc);

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void PlayRangeImpact(EHitImpact impactType);
	void PlayRangeImpact_Implementation(EHitImpact impactType);

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void PlayAbilityImpact(EHitImpact impactType);
	void PlayAbilityImpact_Implementation(EHitImpact impactType);

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void PlayHitStop(FHitStopData hitstopData, bool ResetAtStop = true);
	void PlayHitStop_Implementation(FHitStopData hitstopData, bool ResetAtStop = true);

	UFUNCTION(BlueprintCallable)
	void ProcessUnitDamage(AActor* TargetUnit, FVector HitLoc, float Damage, EDamageSource DamageSource);

	UFUNCTION(BlueprintCallable)
	void ProcessDPSDamage(AActor* TargetUnit, FVector HitLoc, const FDpsData& Damage, EDamageSource DamageSource);

	UFUNCTION(BlueprintPure)
	APxiiCharacter* GetOwnerCasted();
	
	UFUNCTION(BlueprintPure)
	UPxiiArmbladeComponent* GetArmbladeComponent();

	UFUNCTION(BlueprintPure)
	UPxiiYinYangComponent* GetYinYangComponent();
	
	UPROPERTY(BlueprintReadWrite)
	TArray<AActor*> HitTracedActors;
	
	UPROPERTY(BlueprintReadWrite)
	TArray<AActor*> AbilityTrackedActors;
	
	UPROPERTY(BlueprintReadWrite)
	TArray<FHitResult> SlashDataArray;
	
	UPROPERTY(BlueprintReadOnly)
	APawn* CharacterRef;

	UPROPERTY(BlueprintReadWrite)
	UAbilitySystemComponent* AbilitySystemComponent;
	
	UPROPERTY(BlueprintReadWrite)
	int32 TraceIndex;
	
	UPROPERTY(BlueprintReadWrite)
	FVector PreviousSocketLocation;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float TraceDuration = 3.f;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float SphereTraceRadius = 15.f;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float WeaponTraceRadius = 55.f;
	
	UPROPERTY(BlueprintReadWrite)
	bool HasHitReaction;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	bool UseDepthSlash;

	UPROPERTY(BlueprintReadWrite)
	bool HasValidHit;

	UPROPERTY()
	TArray<AActor*> ActorsToIgnore;

	UPROPERTY(BlueprintAssignable, BlueprintCallable)
	FDisplayHitVfx DisplayHitVfx;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="Debug")
	bool LogSlashLogic;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="Debug")
	bool LogHits;
	
	UPROPERTY(EditAnywhere, Category="Debug")
	TEnumAsByte<EDrawDebugTrace::Type> DrawDebugTrace = EDrawDebugTrace::None;

	UPROPERTY(EditAnywhere)
	FVector BoxExtent = FVector(50.f, 5.f, 2.f);

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float LengthExtension = 0.f;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FName SocketTarget;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FName WeaponSocketTarget;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UPxiiImpactMapData> ImpactMapData;

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UPxiiArmbladeComponent> ArmbladeComponent;

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UPxiiYinYangComponent> YinYangComponent;
};
