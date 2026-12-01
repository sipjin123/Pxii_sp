// Fill out your copyright notice in the Description page of Project Settings.


#include "Utility/PxiiCombatBPLibrary.h"
#include "Character/PxiiNPC.h"
#include "Combat/PxiiPillarActor.h"
#include "Settings/CombatDeveloperSettings.h"
#include "Utility/PxiiDebugTraceBPLibrary.h"
#include "Utility/PXIILogUtility.h"
#include "Interface/PxiiCombatInterface.h"
#include "Components/PxiiPlayerCombatComponent.h"
#include "Data/PxiiTags.h"
#include "Enum/PxiiDamageType.h"
#include "Enum/PxiiEnemyType.h"
#include "Interface/PxiiDamageableInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Subsystem/PxiiCombatRegistrySubsystem.h"
#include "Subsystem/WorldSpawnerSubsystem.h"

bool UPxiiCombatBPLibrary::GetWeaponSocketTransform(APxiiCharacter* character, FName MuzzleSocketName, FTransform& OutTransform)
{
    if(!character)
    {
        return false;
    }
    if (character->Implements<UPxiiCombatInterface>())
    {
        APxiiWeaponRange* RangeWeapon = IPxiiCombatInterface::Execute_GetWeaponBaseRange(character);
        if (RangeWeapon && RangeWeapon->SKWeapon)
        {
            OutTransform = RangeWeapon->SKWeapon->GetSocketTransform(MuzzleSocketName);
            return true;
        }
    }

    return false;
}

void UPxiiCombatBPLibrary::RegisterHitEffect(AActor* SourceActor, AActor* TargetActor, const FHitResult& result, float Magnitude, EHitEffectType HitEffectType, EHitDirection HitDirection, bool selfInflict)
{
    UAbilitySystemComponent* InstigatorASC = nullptr;
    if (IAbilitySystemInterface* ASI = Cast<IAbilitySystemInterface>(SourceActor))
    {
        InstigatorASC = ASI->GetAbilitySystemComponent();
        FGameplayEffectContextHandle ContextHandle = InstigatorASC->MakeEffectContext();
        ContextHandle.AddSourceObject(SourceActor);
        ContextHandle.AddHitResult(result);
        ContextHandle.AddOrigin(result.ImpactPoint);
        ContextHandle.AddInstigator(SourceActor, SourceActor);
		
        IAbilitySystemInterface* TargetASI = Cast<IAbilitySystemInterface>(TargetActor);
        if (!TargetASI)
        {
            return;
        }

        UAbilitySystemComponent* TargetASC = TargetASI->GetAbilitySystemComponent();
        if (!TargetASC)
        {
            return;
        }
		
        if (UPxiiCombatRegistrySubsystem* Spawner = SourceActor->GetWorld()->GetSubsystem<UPxiiCombatRegistrySubsystem>())
        {
            const EFactionType SourceFaction = IPxiiCombatInterface::Execute_GetFaction(SourceActor);
            const EFactionType TargetFaction = IPxiiCombatInterface::Execute_GetFaction(TargetActor);
            
            if (SourceFaction != TargetFaction || selfInflict)
            {
                FGameplayEffectSpecHandle SpecHandle = InstigatorASC->MakeOutgoingSpec(Spawner->GetGenericDamageEffect(), 1.0f, ContextHandle);
                if(SpecHandle.IsValid())
                {
                    // Add the magnitude value as a tag with payload.
                    const FGameplayTag DamageTag = FGameplayTag::RequestGameplayTag(FName("Combat.Damage"));
                    SpecHandle.Data->SetSetByCallerMagnitude(DamageTag, Magnitude);

                    InstigatorASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), TargetASC);
                }
                RegisterHitStatusEffectOnly(SourceActor, TargetActor, result, Magnitude, HitEffectType, HitDirection);
            }
        }
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("---------------- FAILED TO Register Hit"));
    }
}

void UPxiiCombatBPLibrary::RegisterHitStatusEffectOnly(AActor* SourceActor, AActor* TargetActor, const FHitResult& result, float Magnitude, EHitEffectType HitEffectType, EHitDirection HitDirection)
{
    if (true)//if(HitEffectType != EHitEffectType::Default)
    {
        // Block check
        IAbilitySystemInterface* SourceASI = Cast<IAbilitySystemInterface>(SourceActor);
        UAbilitySystemComponent* SourceASC = SourceASI->GetAbilitySystemComponent();
        IAbilitySystemInterface* TargetASI = Cast<IAbilitySystemInterface>(TargetActor);
        UAbilitySystemComponent* TargetASC = TargetASI->GetAbilitySystemComponent();
        bool bIsValidBlock = false;
        bool bIsTargetBlocking = TargetASC->HasMatchingGameplayTag(FGameplayTag::RequestGameplayTag(TEXT("Combat.State.Blocking")));
        bool bIsSourceUnblockable = SourceASC->HasMatchingGameplayTag(FGameplayTag::RequestGameplayTag(TEXT("Combat.State.Unblockable")));
        
        if (bIsTargetBlocking && !bIsSourceUnblockable)
        {
            bIsValidBlock = IsValidBlock(SourceActor, TargetActor);
        }
        
        // If the hit effect is flinch/ knockback and the block is valid, don't register hit
        if ((HitEffectType == EHitEffectType::Flinch || HitEffectType == EHitEffectType::Knockback) && bIsValidBlock)
        {
            return;
        }
        
        if (bIsTargetBlocking && HitEffectType == EHitEffectType::Knockdown)
        {
            FGameplayEventData Payload;
            Payload.EventTag = FGameplayTag::RequestGameplayTag(FName("Combat.State.BlockBreach"));
            Payload.Instigator = SourceActor;
            Payload.Target = TargetActor;
            
            UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(TargetActor, Payload.EventTag, Payload);
            return;
        }
        
        //UE_LOG(LogTemp, Warning, TEXT("Should Apply Infliction: %s"), *StaticEnum<EHitEffectType>()->GetNameStringByValue(static_cast<int64>(HitEffectType)));
        FHitResult HitResult;
        HitResult.ImpactPoint = result.ImpactPoint;
        HitResult.Location = result.Location;
        FGameplayEventData Payload;

        FGameplayAbilityTargetDataHandle TargetDataHandle;
        TargetDataHandle.Add(
            new FGameplayAbilityTargetData_SingleTargetHit(HitResult)
        );

        UPxiiHitEventData* HitData = NewObject<UPxiiHitEventData>(SourceActor);
        HitData->HitDirectionType = HitDirection;
        
        Payload.TargetData = TargetDataHandle;
        Payload.Instigator = SourceActor;
        Payload.OptionalObject = HitData;
        
        FGameplayTag DynamicTag = FGameplayTag::RequestGameplayTag(FName("Abilities.Character.Infliction.Flinch"));
        switch (HitEffectType)
        {
        case EHitEffectType::Knockback:
            DynamicTag = FGameplayTag::RequestGameplayTag(FName("Abilities.Character.Infliction.Knockback"));
            break;
        case EHitEffectType::Knockdown:
            DynamicTag = FGameplayTag::RequestGameplayTag(FName("Abilities.Character.Infliction.Knockdown"));
            break;
        case EHitEffectType::FlyAway:
            DynamicTag = FGameplayTag::RequestGameplayTag(FName("Abilities.Character.Infliction.FlyAway"));
            break;
        case EHitEffectType::Stagger:
            DynamicTag = FGameplayTag::RequestGameplayTag(FName("Abilities.Character.Infliction.Stagger"));
            break;
        case EHitEffectType::Ministun:
            DynamicTag = FGameplayTag::RequestGameplayTag(FName("Abilities.Character.Infliction.Ministun"));
            break;
        case EHitEffectType::Shock:
            DynamicTag = FGameplayTag::RequestGameplayTag(FName("Abilities.Character.Infliction.Zap"));
            break;
        case EHitEffectType::Flinch:
            DynamicTag = FGameplayTag::RequestGameplayTag(FName("Abilities.Character.Infliction.Flinch"));
            break;
        }
        Payload.EventTag = DynamicTag;

        UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(TargetActor, DynamicTag, Payload);
    }
}

TArray<AActor*> UPxiiCombatBPLibrary::GetActorsWithinRadius(FVector Origin, float Radius, UObject* WorldContextObject,
                                                            EFactionType FactionType, bool ShowDebug)
{
    const UWorld * world = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::Assert);
    TArray<AActor*> OutActors;
    const FCollisionShape DetectionSphere = FCollisionShape::MakeSphere(Radius);

    // Define object types to detect (only detect Pawns, like enemies)
    FCollisionObjectQueryParams ObjectQueryParams;
    ObjectQueryParams.AddObjectTypesToQuery(ECC_Pawn);

    // Store detected actors
    TArray<FOverlapResult> OverlapResults;

    // Perform Overlap
    const bool bHasOverlap = world->OverlapMultiByObjectType(
        OverlapResults, 
        Origin, 
        FQuat::Identity, 
        ObjectQueryParams, 
        DetectionSphere
    );

    // Draw debug sphere (DEBUG)
    if(ShowDebug)
    {
        DrawDebugSphere(world, Origin, Radius, 16, FColor::Green, false, 2.0f);
    }
	
    // Use a set to track unique actors
    TSet<AActor*> UnitsHit;
	
    // Process detected actors
    if (bHasOverlap)
    {
        for (const FOverlapResult& Result : OverlapResults)
        {
            AActor* DetectedActor = Result.GetActor();
            if (DetectedActor)
            {
                if (DetectedActor->Implements<UPxiiDamageableInterface>())
                {
                    UE_LOG(LogTemp, Warning, TEXT("Part Enemy detected: %s"), *DetectedActor->GetName());
                }
                if (DetectedActor->Implements<UPxiiCombatInterface>())
                {
                    bool isAlive = true; //IPxiiCombatInterface::Execute_IsAlive(DetectedActor)
                    if (isAlive)
                    {
                        // Filter actors here
                        bool IsValidActorHit =
                                FactionType == EFactionType::Player && DetectedActor->IsA(APxiiCharacter::StaticClass()) || 
                                FactionType == EFactionType::Enemy && DetectedActor->IsA(APxiiNPC::StaticClass()) ||
                                FactionType == EFactionType::Neutral && DetectedActor->IsA(ACharacter::StaticClass());
			
                        //bool IsValidActorHit = true;

                        // Check validity and prevent duplicates
                        if (IsValidActorHit && !UnitsHit.Contains(DetectedActor))
                        {
                            if(ShowDebug)
                            {
                                // Log Collision (DEBUG)
                                UE_LOG(LogTemp, Warning, TEXT("Enemy detected: %s"), *DetectedActor->GetName());
                            }
                            UnitsHit.Add(DetectedActor);
                        }
                    }
                }
            }
        }
    }

    return UnitsHit.Array();
}

void UPxiiCombatBPLibrary::StartProjectileTrace(APxiiCharacter* Character, FHitInformation& TraceInformation, bool processDamage, FName MuzzleSocketName, bool drawDebugTrace)
{
    bool DrawTraces = drawDebugTrace;
    if (!Character)
    {
        return;
    }
    
    UWorld* World = Character->GetWorld();
    if(!World)
    {
        return;
    }
    
    APlayerController* PC = Cast<APlayerController>(Character->GetController());
    if (!PC)
    {
        return;
    }
    // Fire mode toggle
    bool bUseSphereTrace = false;
    if (UAbilitySystemComponent* ASC = Character->GetAbilitySystemComponent())
    {
        // TODO[ANY]: If the projectile hits any target within AOE
        /*
        if (ASC->HasMatchingGameplayTag(FGameplayTag::RequestGameplayTag(FName("Status.Buff.Homing"))))
        {
            bUseSphereTrace = true;
        }*/
    }

    constexpr float TraceDistance = 10000.f;
    float MaxOffsetAngleDegrees = 1.0f; // tweak for spread
    
    FHitResult CameraHit;
    FVector CameraTraceEnd;
    DoCameraTrace(Character, TraceDistance, CameraHit, CameraTraceEnd, DrawTraces);
    
    // 🔒 This is the TRUE crosshair world point
    FHitInformation SocketHitInfo;
    FVector AimPoint = CameraHit.bBlockingHit ? CameraHit.ImpactPoint : CameraTraceEnd;
    bool hit = DoSocketTrace(Character, MuzzleSocketName, AimPoint, SocketHitInfo, DrawTraces);
    
    FHitResult SocketHit = SocketHitInfo.HitResult;
    TraceInformation = SocketHitInfo;
    
    if (APxiiCharacter* MainCharacter = Cast<APxiiCharacter>(Character))
    {
        if (MainCharacter->GetIsObstructed())
        {
            return;   
        }
        
        if (hit)
        {
            ProcessTraceHit(MainCharacter, SocketHit, processDamage, DrawTraces);
        }
        else
        {
            ProcessTraceMissed(MainCharacter, SocketHitInfo, DrawTraces);
        }

        // TODO[BURLIN]: Use this for Destructibles
        /*
        if (OutHitResult.GetComponent())
        {
            UGeometryCollectionComponent* GCComp = Cast<UGeometryCollectionComponent>(OutHitResult.GetComponent());
            if (GCComp)
            {
                MainCharacter->HitFracture.Broadcast(OutHitResult.ImpactPoint, GCComp);
            }
        }*/
    } else
    {
        UE_LOG(LogTemp, Warning, TEXT("---------------- FAILED TO FIRE"));
    }
}

void UPxiiCombatBPLibrary::ProcessTraceHit(APxiiCharacter* character, FHitResult HitResult, bool processDamage, bool DrawTrace)
{
    UPxiiCombatComponent* SelfCombatComp = IPxiiCombatInterface::Execute_GetCombatComponent(character);
    if (!SelfCombatComp)
    {
        return;   
    }

    bool isHeadshot = HitResult.BoneName == FName("head");
    PXII_LOG(ELogCategory::Trace, Warning, TEXT("Hit Actor: %s | Bone: %s :: %s"), *GetNameSafe(HitResult.GetActor()), *HitResult.BoneName.ToString(), isHeadshot ? TEXT("Headshot") : TEXT("Normal"));

    if (isHeadshot)
    {
        if (UWorldSpawnerSubsystem* Spawner = character->GetWorld()->GetSubsystem<UWorldSpawnerSubsystem>())
        {
            FVector spawnLoc = HitResult.GetActor()->GetActorLocation() + FVector(0.f, 0.f, 100.f);
            FText NewText = FText::FromString(TEXT("HeadShot!"));
            Spawner->OnSpawnMessageText.Broadcast(spawnLoc, NewText, FColor::Red);
        }
    }

    if(!processDamage)
    {
        return;
    }
    
    if (HitResult.GetActor())
    {
        PXII_LOG(ELogCategory::Trace, Warning, TEXT("TRACE HIT: {%s}"), *HitResult.GetActor()->GetName());

        AActor* CurrHitActor = HitResult.GetActor();
        const ACharacter* CharHitRef = Cast<ACharacter>(CurrHitActor);
        if (const bool ImplementsCombatInterface = CurrHitActor->GetClass()->ImplementsInterface(UPxiiCombatInterface::StaticClass()))
        {
            UE_LOG(LogTemp, Warning, TEXT("---------------- Hit Entity"));
            //const bool IsBossUnit = UPxiiCombatInterface::Execute_IsBossUnit(CurrHitActor);
            const bool IsBossUnit = false;
            if (IsBossUnit)
            {

            }
            else
            {
                if (UPxiiPlayerCombatComponent* PlayerCombatComp = Cast<UPxiiPlayerCombatComponent>(SelfCombatComp))
                {
                    PlayerCombatComp->ProcessUnitDamage(CurrHitActor, HitResult.ImpactPoint, 5.f,  EDamageSource::Range);
                }
                const UPxiiAttributeSet* AttributeSet = IPxiiCombatInterface::Execute_GetAttributeSet(CurrHitActor);
                PXII_LOG(ELogCategory::Trace, Warning, TEXT("TRACE HIT Damage: {%f}"), AttributeSet->Health.GetCurrentValue());
            }
        }

        if (const bool ImplementsDamageableInterface = CurrHitActor->GetClass()->ImplementsInterface(UPxiiDamageableInterface::StaticClass()))
        {
            UE_LOG(LogTemp, Warning, TEXT("---------------- Hit BODY PART"));
        }
    }
}

void UPxiiCombatBPLibrary::ProcessTraceMissed(APxiiCharacter* character, FHitInformation TraceInfo, bool DrawTrace)
{
    UPxiiCombatComponent* SelfCombatComp = IPxiiCombatInterface::Execute_GetCombatComponent(character);
    if (!SelfCombatComp)
    {
        return;   
    }
    PXII_LOG(ELogCategory::Trace, Log, TEXT("NO Trace HIT"));
    
    FHitResult SocketHit = TraceInfo.HitResult;
    bool bUseSphereTrace = false;
    if (bUseSphereTrace)
    {
        FVector Start = TraceInfo.TraceStart;
        FVector End = TraceInfo.TraceEnd;

        float Distance = FVector::Dist(Start, SocketHit.ImpactPoint);

        // Scale height: 500 height per 1000 units
        float ArcHeight = (Distance / 1000.f) * 250.f;

        // Clamp if you don’t want absurdly tall arcs
        ArcHeight = FMath::Clamp(ArcHeight, 200.f, 3000.f);

        SelfCombatComp->TriggerProjectileTraceArc(SocketHit.ImpactNormal, End, ArcHeight);
    }
    else
    {
        SelfCombatComp->TriggerProjectileTrace(SocketHit.ImpactNormal, TraceInfo.TraceEnd, DrawTrace);
    }
}

bool UPxiiCombatBPLibrary::DoCameraTrace(APxiiCharacter* character, float TraceDistance, FHitResult& HitResult, FVector& TraceEnd, bool DrawTrace)
{
    if(!character)
    {
        return false;
    }
    
    FVector CameraLocation;
    FVector CameraDirection;
    
    if(!GetCameraViewPoint(character, CameraLocation, CameraDirection))
    {
        return false;
    }

    UPxiiAimAssistComponent* aimAssistComp = IPxiiCombatInterface::Execute_GetAimAssistComponent(character);
    FVector assistedAimDir = CameraDirection;
    if (aimAssistComp)
    {
        assistedAimDir = aimAssistComp->GetAdjustedAimDirection(CameraDirection, CameraLocation);
    }

    PXII_LOG(ELogCategory::Aim, Log, TEXT("Raw Aim Direction: %s ===> Assisted Aim Direction: %s"), *CameraDirection.ToString(), *assistedAimDir.ToString());
    TraceEnd = CameraLocation + (assistedAimDir * TraceDistance);
    FCollisionQueryParams CameraParams;
    CameraParams.AddIgnoredActor(character);
    
    UWorld* world = character->GetWorld();
    if(!world)
    {
        return false;
    }
    
    if (DrawTrace)
    {
        UPxiiDebugTraceBPLibrary::DrawDebugArrowSimple(world,CameraLocation, TraceEnd, FLinearColor::Blue,
            1.f, 1.0f);
    }

    return world->LineTraceSingleByChannel(HitResult,CameraLocation, TraceEnd,ECC_Visibility, CameraParams);
}

bool UPxiiCombatBPLibrary::IsGameWorld(UObject* WorldContextObject)
{
    if (!WorldContextObject) return false;
    const UWorld* World = WorldContextObject->GetWorld();
    return World && World->IsGameWorld();
}

bool UPxiiCombatBPLibrary::DoSocketTrace(APxiiCharacter* character, FName socketName, FVector aimPoint, FHitInformation& HitResult, bool DrawTrace)
{
    float debugDuration = 1.0f;
    if(!character)
    {
        return false;
    }
    
    FVector TraceStart = character->GetActorLocation();
    if (character->Implements<UPxiiCombatInterface>())
    {
        APxiiWeaponRange* RangeWeapon = IPxiiCombatInterface::Execute_GetWeaponBaseRange(character);
        if (RangeWeapon && RangeWeapon->SKWeapon)
        {
            TraceStart = RangeWeapon->SKWeapon->GetSocketTransform(socketName).GetLocation();
        }
        else
        {
            UE_LOG(LogTemp, Error, TEXT("[Firing] I Have No Weapon"));
        }
    }

    UWorld* world = character->GetWorld();
    if(!world)
    {
        return false;
    }
    
    const FVector TraceEnd = aimPoint + (aimPoint - TraceStart).GetSafeNormal() * 100.f;
    FCollisionQueryParams WeaponParams;
    WeaponParams.bReturnPhysicalMaterial = true;
    WeaponParams.AddIgnoredActor(character);
    
    FHitResult HitData;
    bool isHit = world->LineTraceSingleByChannel(HitData, TraceStart, TraceEnd, ECC_Visibility, WeaponParams);
    
    if(DrawTrace)
    {
        UPxiiDebugTraceBPLibrary::DrawDebugArrowSimple(world, TraceStart, TraceEnd, FLinearColor::Gray, 2.f, debugDuration);

        if(isHit)
        {
            // Trace Line towards impact point
            UPxiiDebugTraceBPLibrary::DrawDebugArrowSimple(world, TraceStart, HitData.ImpactPoint, FLinearColor::Green, 1.f, debugDuration);
            // Trace impact point
            UPxiiDebugTraceBPLibrary::DrawDebugSphereSimple(world, HitData.ImpactPoint, 7.f, FColor::Cyan, debugDuration);
        }
        else
        {
            // Trace Line towards impact point
            UPxiiDebugTraceBPLibrary::DrawDebugArrowSimple(world, TraceStart, TraceEnd, FLinearColor::Red, 1.f, debugDuration);

            // Trace impact point
            UPxiiDebugTraceBPLibrary::DrawDebugSphereSimple(world, TraceEnd,7.f, FColor::Cyan, debugDuration);
        }
    }
    FVector TraceDir = (TraceEnd - TraceStart).GetSafeNormal();

    HitResult = FHitInformation(HitData, TraceStart, TraceEnd, TraceDir);
    return isHit;
}

bool UPxiiCombatBPLibrary::GetCameraViewPoint(APxiiCharacter* character, FVector& OutLoc, FVector& OutDir)
{
    if (!character)
    {
        return false;   
    }
 
    APlayerController* PC = Cast<APlayerController>(character->GetController());
    if (!PC || !PC->PlayerCameraManager)
    {
        return false;
    }
    
    OutLoc = PC->PlayerCameraManager->GetCameraLocation();
    OutDir = PC->PlayerCameraManager->GetCameraRotation().Vector();

    return true;
}
TArray<AActor*> UPxiiCombatBPLibrary::MultiSphereTraceTargetChain(UObject* WorldContextObject, AActor* Owner, FVector Origin,FVector Direction,float Distance,float SphereRadius,int32 MaxTraces,TSubclassOf<AActor> TargetActorClass,ETraceTypeQuery TraceChannel,bool bDrawDebug,bool bErrorLog)
{
    TArray<AActor*> FoundActors;
    if (!WorldContextObject||Distance<=0.f||SphereRadius<=0.f||MaxTraces<=0)
    {
        if (bErrorLog) UE_LOG(LogTemp,Warning,TEXT("TargetChain FAILED: Invalid parameters"));
        return FoundActors;
    }
    Direction=Direction.GetSafeNormal();
    if (Direction.IsNearlyZero())
    {
        if (bErrorLog) UE_LOG(LogTemp,Warning,TEXT("TargetChain FAILED: Direction is zero"));
        return FoundActors;
    }
    UWorld* World=GEngine->GetWorldFromContextObject(WorldContextObject,EGetWorldErrorMode::ReturnNull);
    if (!World)
    {
        if (bErrorLog) UE_LOG(LogTemp,Warning,TEXT("TargetChain FAILED: World is null"));
        return FoundActors;
    }
    FVector CurrentStart=Origin;
    float RemainingDistance=Distance;
    TSet<AActor*> UniqueActors;
    for (int32 TraceIndex=0;TraceIndex<MaxTraces&&RemainingDistance>0.f;++TraceIndex)
    {
        const FVector CurrentEnd=CurrentStart+Direction*RemainingDistance;
        TArray<FHitResult> Hits;
        TArray<AActor*> ActorsToIgnore;
        ActorsToIgnore.Add(WorldContextObject->GetTypedOuter<AActor>());
        ActorsToIgnore.Add(Owner);
        for (AActor* Actor:UniqueActors)
        {
            ActorsToIgnore.Add(Actor);
        }
        UKismetSystemLibrary::SphereTraceMulti(World,CurrentStart,CurrentEnd,SphereRadius,TraceChannel,false,ActorsToIgnore,bDrawDebug?EDrawDebugTrace::ForDuration:EDrawDebugTrace::None,Hits,true);
        if (Hits.Num()==0)
        {
            if (bErrorLog) UE_LOG(LogTemp,Warning,TEXT("Trace[%d] STOP: No collision"),TraceIndex);
            break;
        }
        Hits.Sort([](const FHitResult& A,const FHitResult& B)
        {
            return A.Distance<B.Distance;
        });
        AActor* HitActor=nullptr;
        float HitDistance=RemainingDistance;
        for (const FHitResult& Hit:Hits)
        {
            AActor* Actor=Hit.GetActor();
            if (!IsValid(Actor))
            {
                if (bErrorLog) UE_LOG(LogTemp,Warning,TEXT("Trace[%d] Ignored: Invalid actor"),TraceIndex);
                continue;
            }
            if (UniqueActors.Contains(Actor))
            {
                if (bErrorLog) UE_LOG(LogTemp,Warning,TEXT("Trace[%d] Ignored: Already hit %s"),TraceIndex,*GetNameSafe(Actor));
                continue;
            }
            if (TargetActorClass&&!Actor->IsA(TargetActorClass))
            {
                if (bErrorLog) UE_LOG(LogTemp,Warning,TEXT("Trace[%d] Ignored: %s is not TargetPawnClass"),TraceIndex,*GetNameSafe(Actor));
                continue;
            }
            HitActor=Actor;
            HitDistance=Hit.Distance;
            break;
        }
        if (!HitActor)
        {
            if (bErrorLog) UE_LOG(LogTemp,Warning,TEXT("Trace[%d] STOP: No valid target found"),TraceIndex);
            break;
        }
        UniqueActors.Add(HitActor);
        FoundActors.Add(HitActor);
        RemainingDistance-=HitDistance;
        if (RemainingDistance<=0.f)
        {
            if (bErrorLog) UE_LOG(LogTemp,Warning,TEXT("Trace[%d] STOP: Distance exhausted"),TraceIndex);
            break;
        }
        CurrentStart=CurrentStart+Direction*HitDistance;
    }
    return FoundActors;
}

APawn* UPxiiCombatBPLibrary::GetPawnInFrontByBoxTrace(UObject* WorldContextObject, AActor* SourceActor,
    FVector BoxExtent, FVector Offset, float Distance, ETraceTypeQuery TraceChannel, bool bDrawDebug, bool bCameraDir)
{
    if (!SourceActor||Distance<=0.f)
    {
        return nullptr;
    }
    UWorld* World=WorldContextObject->GetWorld();
    if (!World)
    {
        return nullptr;
    }
    
    FVector Start = FVector::ZeroVector;
    FVector Direction = FVector::ZeroVector;
    
    if (!bCameraDir)
    {
        Start = SourceActor->GetActorLocation() + Offset;
        Direction = SourceActor->GetActorForwardVector().GetSafeNormal();
    }
    else
    {
        Start = SourceActor->GetActorLocation() + Offset;
        Direction = Cast<APawn>(SourceActor)->GetController()->GetControlRotation().Vector().GetSafeNormal();
    }
    
    if (Direction.IsNearlyZero())
    {
        return nullptr;
    }
    
    const FVector End = Start + Direction * Distance;
    const FVector Final = FVector(End.X, End.Y, Start.Z);
    
    FHitResult Hit;
    TArray<AActor*> ActorsToIgnore;
    ActorsToIgnore.Add(SourceActor);
    FRotator BoxOrientation = FRotator::ZeroRotator;
    
    if (bCameraDir)
    {
        FRotator ControlRotation = Cast<APawn>(SourceActor)->GetController()->GetControlRotation();
        BoxOrientation = FRotator(SourceActor->GetActorRotation().Pitch, ControlRotation.Yaw, ControlRotation.Roll);
    }
    else
    {
        BoxOrientation = SourceActor->GetActorRotation();
    }
    
    const bool bHit = UKismetSystemLibrary::BoxTraceSingle(World,Start,Final,BoxExtent, BoxOrientation,
        TraceChannel,false,ActorsToIgnore,bDrawDebug?EDrawDebugTrace::ForDuration:EDrawDebugTrace::None,Hit,true, FLinearColor::Green, FLinearColor::Red, 1.f);
    if (!bHit)
    {
        return nullptr;
    }
    return Cast<APawn>(Hit.GetActor());
}

TArray<int32> UPxiiCombatBPLibrary::GenerateSquadAttackTypes(int32 AttackerCount)
{
    TArray<int32> AttackTypes;
    if (AttackerCount<=0)
    {
        return AttackTypes;
    }
    AttackTypes.Reserve(AttackerCount);
    for (int32 i=0;i<AttackerCount;++i)
    {
        const int32 Roll=FMath::RandRange(0,99);
        if (Roll<50)
        {
            AttackTypes.Add(0);
        }
        else if (Roll<75)
        {
            AttackTypes.Add(1);
        }
        else if (Roll<90)
        {
            AttackTypes.Add(2);
        }
        else
        {
            AttackTypes.Add(3);
        }
    }
    if (AttackerCount>1)
    {
        bool bHasSpecialOrPowerful=false;
        for (const int32 AttackType : AttackTypes)
        {
            if (AttackType==1||AttackType==2||AttackType==3)
            {
                bHasSpecialOrPowerful=true;
                break;
            }
        }
        if (!bHasSpecialOrPowerful)
        {
            const int32 Index=FMath::RandRange(0,AttackTypes.Num()-1);
            AttackTypes[Index]=FMath::RandRange(1,3);
        }
    }
    return AttackTypes;
}

bool UPxiiCombatBPLibrary::IsValidBlock(AActor* Attacker, AActor* Defender)
{
    if (!Attacker || !Defender)
    {
        PXII_LOG(ELogCategory::Combat, Error, TEXT("Attacker || Defender is null!"));
        return false;
    }
    
    const float Result = FVector::DotProduct(Attacker->GetActorForwardVector(), Defender->GetActorForwardVector());
    
    return Result < -0.1f ? true : false;
}

AActor* UPxiiCombatBPLibrary::GetBestPillarInRadius(UObject* WorldContextObject, FVector Origin, float Radius,
    bool bLowestHealth, bool bFurthest)
{
    if (!WorldContextObject||Radius<=0.f)
    {
        return nullptr;
    }
    UWorld* World=GEngine->GetWorldFromContextObject(WorldContextObject,EGetWorldErrorMode::ReturnNull);
    if (!World)
    {
        return nullptr;
    }
    TArray<AActor*> Pillars;
    UGameplayStatics::GetAllActorsOfClass(World,APxiiPillarActor::StaticClass(),Pillars);
    AActor* BestPillar=nullptr;
    float BestValue=bFurthest&&!bLowestHealth?-TNumericLimits<float>::Max():TNumericLimits<float>::Max();
    for (AActor* PillarEntry : Pillars)
    {
        APxiiPillarActor* Pillar = Cast<APxiiPillarActor>(PillarEntry);
        if (!IsValid(Pillar))
        {
            continue;
        }
        if (Pillar->HitCount < 1)
        {
            continue;
        }
        const float Distance=FVector::Dist(Origin,Pillar->GetActorLocation());
        if (Distance>Radius)
        {
            continue;
        }
        float Value=Distance;
        if (bLowestHealth)
        {
            Value=Pillar->HitCount;
        }
        if ((bFurthest&&!bLowestHealth&&Value>BestValue)||((!bFurthest||bLowestHealth)&&Value<BestValue))
        {
            BestValue=Value;
            BestPillar=Pillar;
        }
    }
    return BestPillar;
}

TArray<FVector> UPxiiCombatBPLibrary::GenerateQuadraticCurvePointsByActorFacing(const FVector& OriginPoint, const FVector& EndPoint, 
    AActor* ReferencingActor, int32 NumberOfPointsToGenerate, float CurveHeight,  bool bIsVertical, bool bIgnoreZ)
{
    TArray<FVector> GeneratedPoints;
    
    if (NumberOfPointsToGenerate < 2)
    {
        GeneratedPoints.AddUnique(OriginPoint);
        GeneratedPoints.AddUnique(EndPoint);
        return GeneratedPoints;
    }
    
    GeneratedPoints.Reserve(NumberOfPointsToGenerate);
    
    FVector Start = FVector::Zero();
    FVector End = FVector::Zero();
    
    if (bIgnoreZ && !bIsVertical)
    {
        Start = FVector(OriginPoint.X, OriginPoint.Y, 0);
        End = FVector(EndPoint.X, EndPoint.Y, 0);
    }
    else if ((!bIgnoreZ && !bIsVertical) || (bIgnoreZ && bIsVertical))
    {
        Start = OriginPoint;
        End = EndPoint;
    }
    
    const FVector MidPoint = (Start + End) * 0.5f;
    
    const FVector ControlPoint = MidPoint + 
        ((bIsVertical ? 
            (ReferencingActor ? ReferencingActor->GetActorForwardVector() : FVector::ForwardVector) :  
            (ReferencingActor ? ReferencingActor->GetActorRightVector() : FVector::RightVector)) * CurveHeight);
    
    for (int32 i = 0; i < NumberOfPointsToGenerate; i++)
    {
        const float T = static_cast<float>(i) / static_cast<float>(NumberOfPointsToGenerate - 1);
        const float OneMinusT = 1.f - T;
        
        const FVector Point = (OneMinusT * OneMinusT * Start) + (2.f * OneMinusT * T * ControlPoint) + (T * T * End);
        
        GeneratedPoints.AddUnique(Point);
    }
    
    return GeneratedPoints;
}

