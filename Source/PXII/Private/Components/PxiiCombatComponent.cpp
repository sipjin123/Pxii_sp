// Fill out your copyright notice in the Description page of Project Settings.


#include "Components/PxiiCombatComponent.h"
#include "AbilitySystemComponent.h"
#include "DrawDebugHelpers.h"
#include "Components/PxiiYinYangComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Data/PxiiTags.h"
#include "Enum/PxiiDamageType.h"
#include "Interface/PxiiDamageableInterface.h"
#include "Subsystem/PxiiCombatRegistrySubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Utility/PxiiDebugTraceBPLibrary.h"

// Sets default values for this component's properties
UPxiiCombatComponent::UPxiiCombatComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}


// Called when the game starts
void UPxiiCombatComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...
	//UE_LOG(LogTemp, Warning, TEXT("CombatComponent Init Cpp"));
	
	CharacterRef = Cast<APawn>(GetOwner());
	ActorsToIgnore.Add(GetOwner());
	//DrawDebugTrace = EDrawDebugTrace::ForDuration;
	//UseDepthSlash = true;
	check(CharacterRef);
	AbilitySystemComponent = CharacterRef->FindComponentByClass<UAbilitySystemComponent>();
	// DEV: Code Override, remove later
	//LogSlashLogic = false;
}


// Called every frame
void UPxiiCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

void UPxiiCombatComponent::TriggerProjectileTraceArc(FVector ImpactNormal, FVector ImpactLocation, float ArcHeight)
{

	
}

void UPxiiCombatComponent::TriggerProjectileTrace(FVector ImpactNormal, FVector ImpactLocation, bool drawTrace)
{
	if(drawTrace)
	{
		UPxiiDebugTraceBPLibrary::DrawDebugSphereSimple(this, ImpactLocation, 50.f, FLinearColor::Blue, TraceDuration);
	}
}

void UPxiiCombatComponent::PlayRandomSfxVariation_Implementation(FSfxVariationData variationData)
{
	if(variationData.Sfx.IsEmpty())
	{
		return;
	}

	int32 soundIndex = FMath::RandRange(0, variationData.Sfx.Num() - 1);
	USoundBase* soundCue = variationData.Sfx[soundIndex];
	if(!soundCue)
	{
		return;
	}

	const float MinVolume = FMath::Min(variationData.MinVolumeMultiplier, variationData.MaxVolumeMultiplier);
	const float MaxVolume = FMath::Max(variationData.MinVolumeMultiplier, variationData.MaxVolumeMultiplier);

	const float VolumeMult = FMath::FRandRange(MinVolume, MaxVolume);
	
	const float MinPitch = FMath::Min(variationData.MinPitchMultiplier, variationData.MaxPitchMultiplier);
	const float MaxPitch = FMath::Max(variationData.MinPitchMultiplier, variationData.MaxPitchMultiplier);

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

void UPxiiCombatComponent::InitializeHitTrace(bool NewUseWeaponSocket, FVector SocketLoc, float LengthOverride, EHitEffectType NewHitEffectType, EHitDirection HitDirection, EHitImpact HitImpact, EHitImpact CameraImpact)
{
	CameraImpactType = CameraImpact;
	HitImpactType = HitImpact;
	HitDirectionType = HitDirection;
	HitEffectType = NewHitEffectType;
	UseWeaponSocket = NewUseWeaponSocket;
	HitTracedActors.Empty();
	TraceIndex = 0;
	HasValidHit = false;
	HasHitReaction = false;
	LengthExtension = LengthOverride;
	if (CharacterRef && CharacterRef->Implements<UPxiiCombatInterface>())
	{
		IPxiiCombatInterface::Execute_EnableAttackState(CharacterRef);
	}
	//CharacterRef->SetIsWeaponMeleeEquipped(true);
}

void UPxiiCombatComponent::SetWeaponCost(bool useWeaponCost, UResourceGenerationCost* GenerationCost)
{
	UseWeaponCost = useWeaponCost;
	CustomHitCost = GenerationCost;
}

void UPxiiCombatComponent::ProcessHitTrace(FVector SocketLoc)
{
	// Only process trace logic when a start and end point is generated
	if (TraceIndex > 0)
	{
		ProcessHitTraceLogic(PreviousSocketLocation, SocketLoc);
	}
	TraceIndex++;
	PreviousSocketLocation = SocketLoc;
}

void UPxiiCombatComponent::ProcessHitTraceLogic(FVector StartLoc, FVector EndLoc, bool drawTrace )
{
	if(!HasPreviousTrace)
	{
		CurrentStartTrace = StartLoc;
		CurrentEndTrace = EndLoc;
		HasPreviousTrace = true;
		
		return;
	}

	PreviousEndTrace = CurrentEndTrace;
	PreviousStartTrace = CurrentStartTrace;
	
	CurrentStartTrace = StartLoc;
	CurrentEndTrace = EndLoc;
	
	if (LogSlashLogic)
		UE_LOG(LogTemp, Warning, TEXT("Slash Trace: TraceLogic Index:%d"), TraceIndex);

	// Query Setup
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_WorldDynamic));

	// Result
	TArray<FHitResult> OutHits;

	if (UseSphere || UseWeaponSocket)
	{
		UKismetSystemLibrary::SphereTraceMultiForObjects(GetOwner(),
			StartLoc, EndLoc, UseWeaponSocket ? WeaponTraceRadius : SphereTraceRadius, ObjectTypes, false,
			ActorsToIgnore, DrawDebugTrace, OutHits, true,
			FColor::Green, FColor::Red, TraceDuration);
	}
	else
	{
		FVector BoxHalfExtent = BoxExtent + FVector(0.f,0.f,LengthExtension);//FVector(50.f, 5.f, 2.f); // long, thin, flat — sword-shaped
		//FVector BoxHalfExtent = FVector(Radius, Radius, Radius);
		FRotator BoxOrientation = GetOwner()->GetActorRotation();
		if (GetOwner()->Implements<UPxiiCombatInterface>())
		{
			APxiiWeaponMelee* MeleeRef = IPxiiCombatInterface::Execute_GetWeaponBaseMelee(GetOwner());
			if (MeleeRef)
			{
				BoxOrientation = MeleeRef->GetActorRotation();
			}
		}
		

		// NOW compute the tip, using whichever orientation actually ended up correct
		FVector TipLocation = StartLoc + (BoxOrientation.RotateVector(FVector::UpVector) * BoxHalfExtent.Z);
		if(drawTrace)
		{
			DrawDebugSphere(GetWorld(), TipLocation, 10.f, 12, FColor::Yellow, false, TraceDuration);
		}
	
		UKismetSystemLibrary::BoxTraceMulti(GetOwner(), StartLoc, EndLoc, BoxHalfExtent, BoxOrientation,
			UEngineTypes::ConvertToTraceType(ECC_Visibility), false, ActorsToIgnore, DrawDebugTrace, OutHits, true,
			FLinearColor::Green, FLinearColor::Red, TraceDuration);
		/*
		UKismetSystemLibrary::BoxTraceMultiForObjects(
			GetOwner(),
			StartLoc, EndLoc,
			BoxHalfExtent,        // FVector, replaces Radius
			BoxOrientation,       // FRotator, new param — box needs an orientation
			ObjectTypes, false,
			ActorsToIgnore, DrawDebugTrace, OutHits, true,
			FColor::Green, FColor::Red, TraceDuration
		);*/
	}
	SlashDataArray = OutHits;
	
	// Handles depth slash logic and adds to SlashDataArray
	if (UseDepthSlash && !UseWeaponSocket)
	{
		ProcessDepthSlash(EndLoc);
	}
	
	FinalizeHitTraceLogic();
}

void UPxiiCombatComponent::EndHitTrace()
{
	UPxiiArmbladeComponent* armbladeComp = GetArmbladeComponent();
	if(armbladeComp)
	{
		armbladeComp->ResetHitStop();
	}
	CameraImpactType = EHitImpact::Invalid;
	HitImpactType = EHitImpact::Invalid;
	HasPreviousTrace = false;
	LengthExtension = 0.f;
	if (CharacterRef && CharacterRef->Implements<UPxiiCombatInterface>())
	{
		IPxiiCombatInterface::Execute_DisableAttackState(CharacterRef);
	}
}

void UPxiiCombatComponent::ProcessDepthSlash(FVector EndLoc)
{
	// Query Setup
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_WorldDynamic));

	constexpr float DepthRadius = 45.f;
	TArray<FHitResult> DepthOutHits;
	
	USkeletalMeshComponent* Mesh = CharacterRef->FindComponentByClass<USkeletalMeshComponent>();
	if (Mesh)
	{
		FVector HandLocation = Mesh->GetSocketLocation(SocketTarget);
		if (UseSphere)
		{
			UKismetSystemLibrary::SphereTraceMultiForObjects(GetOwner(),
				HandLocation, EndLoc, DepthRadius, ObjectTypes,
				false, ActorsToIgnore, DrawDebugTrace,
				DepthOutHits, true,
				FColor::Blue,FColor::Red, TraceDuration
			);
		}
		else
		{
			FVector BoxHalfExtent = BoxExtent + FVector(0.f,0.f,LengthExtension);;//FVector(50.f, 5.f, 2.f); // long, thin, flat — sword-shaped
			//FVector BoxHalfExtent = FVector(Radius, Radius, Radius);
			FRotator BoxOrientation = GetOwner()->GetActorRotation();
			if (GetOwner()->Implements<UPxiiCombatInterface>())
			{
				APxiiWeaponMelee* MeleeRef = IPxiiCombatInterface::Execute_GetWeaponBaseMelee(GetOwner());
				if (MeleeRef)
				{
					BoxOrientation = MeleeRef->GetActorRotation();
				}
			}

			UKismetSystemLibrary::BoxTraceMulti(GetOwner(), HandLocation, EndLoc, BoxHalfExtent, BoxOrientation,
				UEngineTypes::ConvertToTraceType(ECC_Visibility), false,
				ActorsToIgnore, DrawDebugTrace, DepthOutHits, true,
				FLinearColor::White, FLinearColor::Green, TraceDuration);
			/*
			UKismetSystemLibrary::BoxTraceMultiForObjects(
				GetOwner(),
				HandLocation, EndLoc,
				BoxHalfExtent,        // FVector, replaces Radius
				BoxOrientation,       // FRotator, new param — box needs an orientation
				ObjectTypes, false,
				ActorsToIgnore, DrawDebugTrace, DepthOutHits, true,
				FColor::Cyan, FColor::Emerald, TraceDuration
			);*/
		}
	}
	for (FHitResult OutHitParam : DepthOutHits)
	{
		SlashDataArray.Add(OutHitParam);
	}
}

void UPxiiCombatComponent::FinalizeHitTraceLogic()
{
	for (FHitResult OutHitParam : SlashDataArray)
	{
		const FVector ImpactPoint = OutHitParam.ImpactPoint;
		AActor* CurrHitActor = OutHitParam.GetActor();
		if (IsValid(CurrHitActor))
		{
			if (LogHits)
			{
				UE_LOG(LogTemp, Log, TEXT("Hit Actor: %s"), *CurrHitActor->GetName());
			}
		}
		else
		{
			continue;
		}

		/*
		if (Cast<APxiiCharacter>(OutHitParam.GetActor()))
		{
			DrawDebugSphere(GetWorld(), OutHitParam.ImpactPoint, 100.f, // Radius
				12, FColor::Emerald, false, // Segments (visual quality) // Color // bPersistentLines
				10.f,0, 1.f // LifeTime // DepthPriority // Thickness
			);
		}*/
		
		const bool ImplementsCombatInterface = CurrHitActor->GetClass()->ImplementsInterface(UPxiiCombatInterface::StaticClass());
		const bool ImplementsDamageableInterface = CurrHitActor->GetClass()->ImplementsInterface(UPxiiDamageableInterface::StaticClass());
		if (!ImplementsCombatInterface && !ImplementsDamageableInterface)
		{
			//UE_LOG(LogTemp, Log, TEXT("No Interface for Combat! %s"), *CurrHitActor->GetName());
			return;
		}
		
		const bool DoesCombatantExist = !HitTracedActors.Contains(CurrHitActor);
		if (DoesCombatantExist && ImplementsCombatInterface)
		{
			if(LogSlashLogic)
				UE_LOG(LogTemp, Log, TEXT("Trace Check Trace Success! %s"), *CurrHitActor->GetName());
			
			const bool IsBossUnit = false;
			const APawn* CharRef = Cast<APawn>(CurrHitActor);

			const EFactionType SourceFaction = IPxiiCombatInterface::Execute_GetFaction(GetOwner());
			const EFactionType TargetFaction = IPxiiCombatInterface::Execute_GetFaction(CurrHitActor);

			if (SourceFaction != TargetFaction)
			{
				UPxiiArmbladeComponent* armbladeComp = GetArmbladeComponent();
				if(ArmbladeComponent)
				{
					FVector previousLoc = (PreviousStartTrace + PreviousEndTrace) * 0.5f;
					FVector currentLoc = (CurrentStartTrace + CurrentEndTrace) * 0.5f;
					FVector hitDirection = (currentLoc - previousLoc).GetSafeNormal();
					
					ArmbladeComponent->ApplyHitStop(HitImpactType);
					ArmbladeComponent->ShowImpactVfx(OutHitParam.ImpactPoint, hitDirection);
					ArmbladeComponent->PlayCameraShake(CameraImpactType);
				}

				UPxiiYinYangComponent* yingYangcomp = GetYinYangComponent();
				if(yingYangcomp)
				{
					if(UseWeaponCost)
					{
						yingYangcomp->ApplyArmbladeCost();
					}
					else
					{
						if(CustomHitCost)
						{
							if(CustomHitCost->IsValid())
							{
								yingYangcomp->ApplyCost(CustomHitCost->CostType, CustomHitCost->CostValue);
							}							
						}
					}
				}
				
				if (IsBossUnit)
				{
					// Process Body Part
				}
				else
				{
					HitTracedActors.Add(CurrHitActor);
					if (CharRef)
					{
						float playerDamage = 10.0f;
						if(GetOwnerCasted())
						{
							playerDamage = GetOwnerCasted()->GetArmbladeDamage(0.0f);
						}
						const float RandomOffset=50.f;
						FVector NewImpactPoint = CurrHitActor->GetActorLocation()+FVector(FMath::RandRange(-RandomOffset,RandomOffset),FMath::RandRange(-RandomOffset,RandomOffset),0.f);
						ProcessUnitDamage(CurrHitActor, NewImpactPoint, playerDamage, EDamageSource::Melee);
						//ProcessUnitDamage(CurrHitActor, ImpactPoint, 10.f, EDamageSource::Melee);
						//UE_LOG(LogTemp, Warning, TEXT("%s ProcessUnitDamage -> Actor: %s"), *UPXIINetworkBPLibrary::GetNetworkType(this), *GetNameSafe(CurrHitActor));
					}
					else
					{
						// Process Body Part
					}
				}
			}
		}
		else if (ImplementsDamageableInterface)
		{
			APawn* PartOwner = IPxiiDamageableInterface::Execute_GetPawnOwner(CurrHitActor);
			if (!PartOwner) return;
			
			if (HitTracedActors.Contains(PartOwner))
			{
				return;
			}
			HitTracedActors.Add(PartOwner);
			IPxiiDamageableInterface::Execute_ApplyDamage(CurrHitActor, GetOwner(), 10, 0);
		}
		else
		{
			int32 newval = HitTracedActors.Contains(CurrHitActor) ? 0 : 1;
			int32 newval2 = ImplementsCombatInterface;
			//UE_LOG(LogTemp, Log, TEXT("Loop Trace FAIL: %s %d %d"), *CurrHitActor->GetName(), newval, newval2);
		}
	}
}

void UPxiiCombatComponent::PlayRangeImpact_Implementation(EHitImpact impactType)
{
	if(ImpactMapData == nullptr)
	{
		return;
	}

	if(ImpactMapData->BulletImpactMap.IsEmpty())
	{
		PlayHitStop(ImpactMapData->DefaultImpactData);
		return;
	}

	if(!ImpactMapData->BulletImpactMap.Contains(impactType))
	{
		PlayHitStop(ImpactMapData->DefaultImpactData);
		return;
	}

	FHitStopData hitstop = ImpactMapData->BulletImpactMap[impactType];
	PlayHitStop(hitstop);	
}

void UPxiiCombatComponent::PlayAbilityImpact_Implementation(EHitImpact impactType)
{
	if(ImpactMapData == nullptr)
	{
		return;
	}

	if(ImpactMapData->AbilityHitstopMap.IsEmpty())
	{
		PlayHitStop(ImpactMapData->DefaultImpactData);
		return;
	}

	if(!ImpactMapData->AbilityHitstopMap.Contains(impactType))
	{
		PlayHitStop(ImpactMapData->DefaultImpactData);
		return;
	}

	FHitStopData hitstop = ImpactMapData->AbilityHitstopMap[impactType];
	PlayHitStop(hitstop);
}

void UPxiiCombatComponent::PlayHitStop_Implementation(FHitStopData hitstopData, bool ResetAtStop)
{
	
}

void UPxiiCombatComponent::ProcessUnitDamage(AActor* TargetUnit, FVector HitLoc, float Damage, EDamageSource DamageSource)
{
	if (TargetUnit == nullptr || GetOwner() == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("MISSING Target or Owner!"));
		return;
	}

	if (AbilitySystemComponent == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("MISSING Ability System Component!"));
		return;
	}
	
	if (IAbilitySystemInterface* ASI = Cast<IAbilitySystemInterface>(TargetUnit))
	{
		float PlayerDamage = 0;
		if (IsValid(GetOwner()) && GetOwner()->GetClass()->ImplementsInterface(UPxiiCombatInterface::StaticClass()))
		{
			//PlayerDamage = UPxiiCombatInterface::Execute_OnGetCurrentDamage(GetOwner());
			// TODO[ANY]: Interface Damage
			PlayerDamage = Damage;
		}
		/*
		const bool IsHeavyAttack = AbilitySystemComponent->HasMatchingGameplayTag(
				FGameplayTag::RequestGameplayTag(FName("Player.State.HeavyAttack")));
		const bool IsAbilityAttacking = AbilitySystemComponent->HasMatchingGameplayTag(
				FGameplayTag::RequestGameplayTag(FName("Player.State.IsAbilityAttacking")));
		*/
		const bool IsHeavyAttack = false;
		const bool IsAbilityAttacking = false;

		
		const float TotalDamage = PlayerDamage * (IsHeavyAttack ? 2 : 1);
			
		if (IsAbilityAttacking)
		{
			// Try Apply Reaction Damage
		}
		else
		{
			// This Should be sent to RPC Manager
			const UWorld* World = GetWorld();
			if (World)
			{
				if (UPxiiCombatRegistrySubsystem* CombatSubsystem = World->GetSubsystem<UPxiiCombatRegistrySubsystem>())
				{
					FDamageHit Hit;
					Hit.Target = TargetUnit;
					Hit.Damage = TotalDamage;
					Hit.Flags  = static_cast<uint8>(HitEffectType);
					Hit.HitDirection  = static_cast<uint8>(HitDirectionType);
					Hit.HitCoord = HitLoc;
					Hit.DamageSource = DamageSource;

					CombatSubsystem->EnqueueDamage(GetOwner(), Hit);
					HasValidHit = true;
				}
				// Use for AOE
				// UCombatRegistryBPLibrary::ApplyAOEDamageEffect(GetOwner(), GetOwner(), HitLoc, 100.f, TotalDamage, EHitEffectType::Default, EDamageSource::None);
			}
			DisplayHitVfx.Broadcast(HitLoc);
		}
	}
}

void UPxiiCombatComponent::ProcessDPSDamage(AActor* TargetUnit, FVector HitLoc, const FDpsData& dpsData, EDamageSource DamageSource)
{
	if (TargetUnit == nullptr || GetOwner() == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("MISSING Target or Owner!"));
		return;
	}

	if (AbilitySystemComponent == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("MISSING Ability System Component!"));
		return;
	}

	if (IAbilitySystemInterface* ASI = Cast<IAbilitySystemInterface>(TargetUnit))
	{
		FDpsData data = dpsData;
	
		// This Should be sent to RPC Manager
		const UWorld* World = GetWorld();
		if (World)
		{
			if (UPxiiCombatRegistrySubsystem* CombatSubsystem = World->GetSubsystem<UPxiiCombatRegistrySubsystem>())
			{
				CombatSubsystem->ApplyDPSDamageEffect(GetOwner(), TargetUnit, dpsData.DamagePerPeriod, HitLoc,
					dpsData.Period, dpsData.Duration, dpsData.HitEffectType, DamageSource);
			}
		}
	}
}

APxiiCharacter* UPxiiCombatComponent::GetOwnerCasted()
{
	return Cast<APxiiCharacter>(GetOwner());
}

UPxiiArmbladeComponent* UPxiiCombatComponent::GetArmbladeComponent()
{
	if(ArmbladeComponent)
	{
		return ArmbladeComponent;
	}

	ArmbladeComponent = GetOwner()->GetComponentByClass<UPxiiArmbladeComponent>();
	
	return ArmbladeComponent;
}

UPxiiYinYangComponent* UPxiiCombatComponent::GetYinYangComponent()
{
	if(YinYangComponent)
	{
		return YinYangComponent;
	}

	YinYangComponent = GetOwner()->GetComponentByClass<UPxiiYinYangComponent>();
	
	return YinYangComponent;
}
