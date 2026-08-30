// MyCharacter.cpp（绝对安全版）
#include "MyCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Controller.h"
#include "AbilitySystemComponent.h"
#include"AbilitySystemGlobals.h"
#include "GameplayTagContainer.h"

AMyCharacter::AMyCharacter()
{
    PrimaryActorTick.bCanEverTick = true;

    AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));

    if (GetCharacterMovement())
    {
        GetCharacterMovement()->MovementMode = MOVE_Walking;
        GetCharacterMovement()->JumpZVelocity = 700.0f;
        GetCharacterMovement()->GravityScale = 2.2f;
        GetCharacterMovement()->AirControl = 0.35f;
        GetCharacterMovement()->AirControlBoostMultiplier = 1.0f;
        GetCharacterMovement()->bOrientRotationToMovement = true;
        GetCharacterMovement()->RotationRate = FRotator(0.f, 540.f, 0.f);
    }
}

UAbilitySystemComponent* AMyCharacter::GetAbilitySystemComponent()const {
    return AbilitySystemComponent;
}
void AMyCharacter::BeginPlay()
{
    Super::BeginPlay();

    if (AbilitySystemComponent) {
		AbilitySystemComponent->InitAbilityActorInfo(this, this);

    }

    TSubclassOf<UGameplayAbility>SkillClass = LoadClass<UGameplayAbility>(
        nullptr,
        TEXT("/Game/Abilities/GA_SpinningShadow.GA_SpinningShadow_C")
    );

    if (SkillClass && AbilitySystemComponent)
    {
        FGameplayAbilitySpec AbilitySpec(SkillClass, 1, 0, this);
        FGameplayAbilitySpecHandle Handle = AbilitySystemComponent->GiveAbility(AbilitySpec);
        UE_LOG(LogTemp, Warning, TEXT("技能已赋予，Handle是否有效: %d"), Handle.IsValid());
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("技能加载失败！路径可能不正确"));
    }
}

void AMyCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    // 空中转向逻辑（保留你的手感）
    if (!GetCharacterMovement()->IsMovingOnGround())
    {
        float ForwardValue = GetInputAxisValue("MoveForward");
        if (ForwardValue > 0.1f)
        {
            GetCharacterMovement()->AirControl = 0.35f;
        }
        else
        {
            GetCharacterMovement()->AirControl = 0.05f;
        }
    }
}

void AMyCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    PlayerInputComponent->BindAxis("MoveForward", this, &AMyCharacter::MoveForward);
    PlayerInputComponent->BindAxis("MoveRight", this, &AMyCharacter::MoveRight);
    PlayerInputComponent->BindAxis("Turn", this, &AMyCharacter::AddControllerYawInput);
    PlayerInputComponent->BindAxis("LookUp", this, &AMyCharacter::AddControllerPitchInput);

    PlayerInputComponent->BindAction("Jump", IE_Pressed, this, &AMyCharacter::Jump);
    PlayerInputComponent->BindAction("Jump", IE_Released, this, &AMyCharacter::StopJumping);

	PlayerInputComponent->BindAction("ActivateSpinningShadow", IE_Pressed, this, &AMyCharacter::ActivateSpinningShadow);
}

void AMyCharacter::MoveForward(float Value)
{
    if (Controller && Value != 0.0f)
    {
        const FRotator YawRotation(0, Controller->GetControlRotation().Yaw, 0);
        const FVector Direction = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
        AddMovementInput(Direction, Value);
    }
}

void AMyCharacter::MoveRight(float Value)
{
    if (Controller && Value != 0.0f)
    {
        const FRotator YawRotation(0, Controller->GetControlRotation().Yaw, 0);
        const FVector Direction = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);
        AddMovementInput(Direction, Value);
    }
}

void AMyCharacter::Jump()
{
    if (GetCharacterMovement()->IsMovingOnGround())
    {
        Super::Jump();
        bCanDoubleJump = true;
    }
    else if (bCanDoubleJump)
    {
        GetCharacterMovement()->Velocity.Z = 800.0f;
        bCanDoubleJump = false;
    }
}

void AMyCharacter::StopJumping()
{
    Super::StopJumping();
}

void AMyCharacter::ActivateSpinningShadow()
{
	
    UE_LOG(LogTemp, Warning, TEXT("Skill key pressed"));



    if (!AbilitySystemComponent)
    {
        UE_LOG(LogTemp, Error, TEXT("Skill doesn't have AbilitySystemComponent"));
        return;
    }
    FGameplayTagContainer TagContainer;
    TagContainer.AddTag(FGameplayTag::RequestGameplayTag("Ability.SpinningShadow"));
    bool bSuccess = AbilitySystemComponent->TryActivateAbilitiesByTag(TagContainer);

    if (bSuccess)
    {
        UE_LOG(LogTemp, Warning, TEXT("Skill activated"));
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("Skill not activated"));
    }
}
