#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "MyGameplayAbility_SpinningShadow.generated.h"

UCLASS()
class MYUEPROJECT_API UMyGameplayAbility_SpinningShadow : public UGameplayAbility
{
    GENERATED_BODY()

public:
    virtual void ActivateAbility(
        const FGameplayAbilitySpecHandle Handle,
        const FGameplayAbilityActorInfo* ActorInfo,
        const FGameplayAbilityActivationInfo ActivationInfo,
        const FGameplayEventData* TriggerEventData
    ) override;

    virtual void EndAbility(
        const FGameplayAbilitySpecHandle Handle,
        const FGameplayAbilityActorInfo* ActorInfo,
        const FGameplayAbilityActivationInfo ActivationInfo,
        bool bReplicateEndAbility,
        bool bWasCancelled
    ) override;

    UFUNCTION()
    void OnSkillTick();

    // ø…≈‰÷√≤Œ ˝
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill Config")
    int32 CloneCount = 6;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill Config")
    float RotationSpeed = 30.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill Config")
    float ShrinkSpeed = 50.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill Config")
    float CounterWindowDuration = 0.5f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill Config")
    TSubclassOf<class UGameplayEffect> StunEffect;

private:
    enum class ESpinningPhase : uint8
    {
        None,
        Summoning,
        SpinningAttack,
        CounterWindow,
        CounterSuccess,
        CounterFailed
    };

    ESpinningPhase CurrentPhase = ESpinningPhase::None;
    float PhaseTimer = 0.0f;
    FTimerHandle SkillTickTimerHandle;
    TArray<AActor*> SpawnedClones;
    class ACharacter* TargetEnemy = nullptr;
};