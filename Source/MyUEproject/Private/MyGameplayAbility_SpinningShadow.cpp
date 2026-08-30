#include "MyGameplayAbility_SpinningShadow.h"
#include "GameFramework/Character.h"
#include "AbilitySystemComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"   // 必须加这个，否则 TActorIterator 用不了

void UMyGameplayAbility_SpinningShadow::ActivateAbility(
    const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* ActorInfo,
    const FGameplayAbilityActivationInfo ActivationInfo,
    const FGameplayEventData* TriggerEventData)
{
    Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

    ACharacter* OwnerCharacter = Cast<ACharacter>(ActorInfo->AvatarActor.Get());
    if (!OwnerCharacter) { EndAbility(Handle, ActorInfo, ActivationInfo, false, true); return; }

    UWorld* World = GetWorld();
    if (!World) { EndAbility(Handle, ActorInfo, ActivationInfo, false, true); return; }

    // ? 修复：TActorIterator 需要包含 EngineUtils.h
    for (TActorIterator<ACharacter> It(World); It; ++It)
    {
        if (*It != OwnerCharacter)
        {
            TargetEnemy = *It;
            break;
        }
    }
    if (!TargetEnemy) { EndAbility(Handle, ActorInfo, ActivationInfo, false, true); return; }

    // 生成分身
    FVector EnemyLoc = TargetEnemy->GetActorLocation();
    for (int i = 0; i < CloneCount; ++i)
    {
        float Angle = (360.0f / CloneCount) * i;
        FVector SpawnLoc = EnemyLoc + FVector(FMath::Cos(FMath::DegreesToRadians(Angle)), FMath::Sin(FMath::DegreesToRadians(Angle)), 0) * 300.0f;
        AActor* Clone = World->SpawnActor<AActor>(AActor::StaticClass(), SpawnLoc, FRotator::ZeroRotator);
        if (Clone) SpawnedClones.Add(Clone);
    }

    CurrentPhase = ESpinningPhase::SpinningAttack;
    PhaseTimer = 0.0f;

    World->GetTimerManager().SetTimer(SkillTickTimerHandle, this, &UMyGameplayAbility_SpinningShadow::OnSkillTick, 0.05f, true);
}

void UMyGameplayAbility_SpinningShadow::OnSkillTick()
{
    if (!TargetEnemy || !GetWorld()) return;

    float DeltaTime = GetWorld()->GetDeltaSeconds();
    PhaseTimer += DeltaTime;

    switch (CurrentPhase)
    {
    case ESpinningPhase::SpinningAttack:
    {
        FVector EnemyLoc = TargetEnemy->GetActorLocation();
        for (AActor* Clone : SpawnedClones)
        {
            if (!Clone) continue;
            FVector Dir = Clone->GetActorLocation() - EnemyLoc;
            float Angle = FMath::Atan2(Dir.Y, Dir.X);
            float Radius = Dir.Size2D();
            float NewAngle = Angle + FMath::DegreesToRadians(RotationSpeed * DeltaTime);
            float NewRadius = FMath::Max(Radius - ShrinkSpeed * DeltaTime, 10.0f);
            FVector NewLoc = EnemyLoc + FVector(FMath::Cos(NewAngle), FMath::Sin(NewAngle), 0) * NewRadius;
            Clone->SetActorLocation(NewLoc);
            Clone->SetActorRotation((EnemyLoc - NewLoc).Rotation());
        }

        if (PhaseTimer > 2.0f)
        {
            CurrentPhase = ESpinningPhase::CounterWindow;
            PhaseTimer = 0.0f;
            UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 0.1f);
        }
        break;
    }
    case ESpinningPhase::CounterWindow:
    {
        // ? 修复：通过 AbilitySystemComponent 检查 GameplayTag
        UAbilitySystemComponent* EnemyASC = TargetEnemy->FindComponentByClass<UAbilitySystemComponent>();
        if (EnemyASC && EnemyASC->HasMatchingGameplayTag(FGameplayTag::RequestGameplayTag("Enemy.IsCountering")))
        {
            // 防反成功
            for (AActor* Clone : SpawnedClones) { if (Clone) Clone->Destroy(); }
            SpawnedClones.Empty();

            ACharacter* OwnerChar = Cast<ACharacter>(GetAvatarActorFromActorInfo());
            if (OwnerChar)
            {
                FVector Behind = TargetEnemy->GetActorLocation() - TargetEnemy->GetActorForwardVector() * 100.0f;
                OwnerChar->SetActorLocation(Behind);
                OwnerChar->SetActorRotation(TargetEnemy->GetActorRotation());
            }

            // ? 修复：ApplyGameplayEffectToSelf 需要 const UGameplayEffect*
            if (EnemyASC && StunEffect) {
                EnemyASC->ApplyGameplayEffectToSelf(StunEffect->GetDefaultObject<UGameplayEffect>(), 1.0f, EnemyASC->MakeEffectContext());
            }

            UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.0f);
            EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), false, false);
            return;
        }
        else if (PhaseTimer > CounterWindowDuration)
        {
            for (AActor* Clone : SpawnedClones) { if (Clone) Clone->Destroy(); }
            SpawnedClones.Empty();
            UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.0f);
            EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), false, false);
            return;
        }
        break;
    }
    default: break;
    }
}

void UMyGameplayAbility_SpinningShadow::EndAbility(
    const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* ActorInfo,
    const FGameplayAbilityActivationInfo ActivationInfo,
    bool bReplicateEndAbility,
    bool bWasCancelled)
{
    if (GetWorld())
        GetWorld()->GetTimerManager().ClearTimer(SkillTickTimerHandle);
    for (AActor* Clone : SpawnedClones) { if (Clone) Clone->Destroy(); }
    SpawnedClones.Empty();
    UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.0f);
    Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}