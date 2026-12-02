// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffectTypes.h"
#include "PxiiCharacter.h"
#include "Enum/PxiiEnemyType.h"
#include "PxiiCharacterBase.h"
#include "AI/PxiiCombatDirector.h"
#include "GameFramework/Character.h"
#include "Targeting/Targetable.h"
#include "PxiiNPC.generated.h"

USTRUCT(BlueprintType)
struct FPxiiHitTracker
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere,BlueprintReadWrite)
	FDateTime DateTimeUTC;
	
	UPROPERTY(EditAnywhere,BlueprintReadWrite)
	int32 Value=0;
	
	UPROPERTY(EditAnywhere,BlueprintReadWrite)
	AActor* LastAttacker;

	UPROPERTY(EditAnywhere,BlueprintReadWrite)
	bool IsRangedAtk;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FHasTakenPlayerDamage, AActor*, PlayerRef, FDamageNotifPayload, Payload);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FAnimEventBroadcastEnemy, int32, Payload, float, Magnitude);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FHitEffectType, EHitEffectType, EffectType, int32, Magnitude);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FAttackState, bool, IsEnabled, int32, Payload);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCommandExecuteState, bool, IsSuccess, AActor*, Origin);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCommandState, bool, IsInstant);
UCLASS()
class PXII_API APxiiNPC : public ACharacter, public IAbilitySystemInterface, public IPxiiCombatInterface, public ITargetable
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	APxiiNPC();


	virtual FVector GetAimSocketLocation_Implementation() const override;
	virtual TArray<FVector> GetWeakpointLocations_Implementation() const override;
	virtual bool IsLockable_Implementation() const override;
	virtual float GetThreatPriority_Implementation() const override;
	virtual AActor* GetCombatTarget_Implementation() const override;
protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	void OnStaggerMeterChanged(const FOnAttributeChangeData& Data);

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName AimSocketName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<FName> WeakPointSocketNames;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	bool bIsCurrentlyLockable = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	float ThreatPriority = 0.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	bool bIsWaitingForCombatProximity = false;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UPxiiAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(EditDefaultsOnly,Category="Components")
	TSubclassOf<UPxiiCombatComponent> CombatComponentClass;

	UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Components")
	TObjectPtr<UPxiiCombatComponent> CombatComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Weapons")
	TObjectPtr<USkeletalMeshComponent> MeshRef;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Weapons")
	TObjectPtr<USkeletalMeshComponent> WeaponMeshRef;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat")
	bool IsStrafing;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat")
	bool IsPropCollisionActive;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat")
	float LastHitTime = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat")
	int32 OngoingHitCount = 0;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat")
	int32 OngoingAttackCount = 0;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat")
	bool HasDirectorCommand;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat")
	bool IsUnitFlying;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat")
	bool IsAutonomous;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat")
	bool StopWithinProximity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat")
	FDirectorCommand CurrentDirectorCommand;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat")
	bool IsExecutingOffensive;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat")
	bool IsAttacking;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat")
	bool IsDodgeWindowActive;
	
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	const UPxiiAttributeSet* GetAttributeSet() const { return AttributeSet; }

	virtual UPxiiCombatComponent* GetCombatComponent_Implementation() const override;
	virtual const UPxiiAttributeSet* GetAttributeSet_Implementation() const override;
	virtual void EnableAttackState_Implementation() override;
	virtual void DisableAttackState_Implementation() override;

	virtual EFactionType GetFaction_Implementation() override;
	
	UPROPERTY(BlueprintAssignable, Category="Combat")
	FHitEffectType OnHitEffectType;
	
	UPROPERTY(BlueprintAssignable, Category="Combat")
	FAttackState OnAttackState;
	
	UPROPERTY(BlueprintAssignable, BlueprintCallable, Category="Combat")
	FAnimEventBroadcastEnemy AnimEventBroadcastEnemy;
	
	/** Signals that a projectile hits a target **/
	UPROPERTY(BlueprintAssignable, BlueprintCallable, Category="Combat")
	FHitTarget TraceTarget;
	
	UPROPERTY(BlueprintAssignable, BlueprintCallable, Category="Combat")
	FAttackState OnAbilityEnded;

	UPROPERTY(BlueprintAssignable, BlueprintCallable, Category="Combat")
	FAttackState OnAbilityFailed;

	UPROPERTY(BlueprintAssignable, BlueprintCallable, Category="Combat")
	FCommandState OnDirectorUpdated;
	
	UPROPERTY(BlueprintAssignable, BlueprintCallable, Category="Combat")
	FHasUnitBeenKilled HasUnitBeenKilled;
	
	UPROPERTY(BlueprintAssignable, BlueprintCallable, Category="Combat")
	FHasTakenPlayerDamage HasTakenPlayerDamage;
	
	UPROPERTY(BlueprintAssignable, BlueprintCallable, Category="Combat")
	FCommandExecuteState OnCommandExecuted;
	
	UPROPERTY(BlueprintReadWrite)
	AActor* LastKnownAttacker;

	UPROPERTY(BlueprintReadWrite)
	AActor* LastKnownTarget;

	UPROPERTY(BlueprintReadWrite)
	TArray<AActor*> CollidedActors;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	EFactionType FactionType;

	UPROPERTY(BlueprintReadWrite)
	APxiiCombatDirector* CombatDirectorRef;

	UPROPERTY(BlueprintReadWrite)
	TArray<FPxiiHitTracker> HitTrackerData;

	UPROPERTY(BlueprintReadWrite)
	ECombateState CombateState;
	
	virtual void RegisterLastKnownAttacker_Implementation(AActor* Target, float Damage) override;
protected:
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess="true"), Category = "PXII|AbilitySystem")
	const class UPxiiAttributeSet* AttributeSet;
	virtual float OnGetCurrentHealth_Implementation() override;
	virtual float OnGetCurrentMaxHealth_Implementation() override;
	virtual void NotifyHasReceivedDamage_Implementation(AActor* Damager, FDamageNotifPayload Payload) override;

	virtual void KillThisUnit_Implementation(AActor* Killer, FKillUnitPayload Payload) override;
	void OnHealthChanged(const FOnAttributeChangeData& Data);

public:

	UFUNCTION(BlueprintCallable)
	void PauseAnimation();
	
	UFUNCTION(BlueprintCallable)
	void IncrementHitTracker(FPxiiHitTracker& HitTracker,AActor* Target, bool IsRangedAtk);
	
	UFUNCTION(BlueprintCallable)
	static bool IsRangedAttackFrequent(const TArray<FPxiiHitTracker>& HitTrackerDataNew);
};
