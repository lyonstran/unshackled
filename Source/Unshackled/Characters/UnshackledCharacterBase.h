#pragma once
#include "CoreMinimal.h"
#include "PaperZDCharacter.h"
#include "Components/HealthComponent.h"
#include "Components/StatsComponent.h"
#include "UnshackledCharacterBase.generated.h"
UCLASS()
class UNSHACKLED_API AUnshackledCharacterBase : public APaperZDCharacter
{
        GENERATED_BODY()
public:
        AUnshackledCharacterBase();
        virtual void Tick(float DeltaTime) override;
        void MoveCharacter(FVector2D Direction);
        void BasicAttack();
        void AttackInDirection(FVector Direction);
        void Dash();
        void ReviveCharacter();
        void ReviveCharacterAt(float HealthFraction);
        void UseSpecial(FVector AimDirection);
        void UseUltimate(FVector AimDirection);
        FVector GetFacingDirection() const;
        float GetDashCooldownFraction() const;
        float GetSpecialCooldownFraction() const;
        float GetUltimateCooldownFraction() const;
        float GetDistanceToWall(FVector StartLocation, FVector EndLocation);
        bool HasWallBetween(FVector StartLocation, FVector EndLocation);
        FVector GetWallSafeLocation(FVector StartLocation, FVector DesiredLocation);
        void MoveWithoutPassingWalls(FVector DesiredLocation);
        float ApplyHit(float RawDamage, bool bTrueDamage, AUnshackledCharacterBase* Attacker);
        bool TakeExecute(AUnshackledCharacterBase* Attacker);
        void DealDamage(AUnshackledCharacterBase* Target, float AbilityScale, bool bTrueDamage);
        virtual void OnDealtDamage(AUnshackledCharacterBase* Target, float DamageDealt);
        virtual void OnKilledTarget(AUnshackledCharacterBase* Target);
        virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
                class AController* EventInstigator, AActor* DamageCauser) override;
        UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
        UHealthComponent* Health;
        UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
        UStatsComponent* Stats;
        UPROPERTY(EditAnywhere, Category = "Tuning")
        FName StatsRowName;
        UPROPERTY(EditAnywhere, Category = "Combat")
        float AttackDamage = 20.0f;
        UPROPERTY(EditAnywhere, Category = "Combat")
        float AttackRange = 80.0f;
        UPROPERTY(EditAnywhere, Category = "Combat")
        float AttackRadius = 60.0f;
        UPROPERTY(EditAnywhere, Category = "Combat")
        float AttackCooldown = 0.5f;
        UPROPERTY(EditAnywhere, Category = "Combat")
        bool bIsEnemy = false;
        UPROPERTY(EditAnywhere, Category = "Dash")
        float DashSpeed = 1400.0f;
        UPROPERTY(EditAnywhere, Category = "Dash")
        float DashImmunityTime = 1.0f;
        UPROPERTY(EditAnywhere, Category = "Dash")
        float DashCooldown = 5.0f;
        UPROPERTY(EditAnywhere, Category = "Dash")
        float DashDuration = 0.15f;
        UPROPERTY(EditAnywhere, Category = "Special")
        float SpecialManaCost = 20.0f;
        UPROPERTY(EditAnywhere, Category = "Special")
        float SpecialCooldown = 6.0f;
        UPROPERTY(EditAnywhere, Category = "Special")
        float SpecialWindup = 0.0f;
        UPROPERTY(EditAnywhere, Category = "Ultimate")
        float UltimateManaCost = 60.0f;
        UPROPERTY(EditAnywhere, Category = "Ultimate")
        float UltimateCooldown = 30.0f;
        UPROPERTY(EditAnywhere, Category = "Ultimate")
        float UltimateWindup = 0.0f;
        UPROPERTY(EditAnywhere, Category = "Mana")
        float ManaRegenPerSecond = 3.0f;
        UPROPERTY(EditAnywhere, Category = "Visuals")
        class UPaperFlipbook* IdleFlipbook = nullptr;
        UPROPERTY(EditAnywhere, Category = "Visuals")
        class UPaperFlipbook* RunFlipbook = nullptr;
        UPROPERTY(EditAnywhere, Category = "Visuals")
        bool bArtFacesRight = true;
        UPROPERTY(EditAnywhere, Category = "Visuals")
        float RunSpeedThreshold = 30.0f;
        UPROPERTY(EditAnywhere, Category = "Visuals")
        FLinearColor HitFlashColor = FLinearColor(1.0f, 0.25f, 0.25f, 1.0f);
        UPROPERTY(EditAnywhere, Category = "Visuals")
        float HitFlashDuration = 0.12f;
        UPROPERTY(EditAnywhere, Category = "Visuals")
        float HitFlashMinHealthFraction = 0.005f;
        UPROPERTY(EditAnywhere, Category = "Visuals")
        FLinearColor DeathColor = FLinearColor(0.3f, 0.3f, 0.3f, 1.0f);
        UPROPERTY(EditAnywhere, Category = "Visuals")
        float LungeDistance = 30.0f;
        UPROPERTY(EditAnywhere, Category = "Visuals")
        float LungeDuration = 0.16f;
        UPROPERTY(EditAnywhere, Category = "Walls")
        float WallGap = 5.0f;
protected:
        virtual void BeginPlay() override;
        virtual void Die();
        virtual bool WouldDie();
        virtual float GetFloorStatScale() const;
        virtual float GetFloorManaCostScale() const;
        virtual float GetManaRegenScale() const;
        virtual float GetCooldownScale() const;
        virtual void PerformBasicAttack(FVector Direction);
        virtual void PerformSpecial(FVector AimDirection);
        virtual void PerformUltimate(FVector AimDirection);
        void SetupVisuals();
        void UpdateVisuals(float DeltaTime);
        void UpdateSpriteSide();
        void UpdateMoveFlipbook(float DeltaTime);
        void UpdateSpriteColor(float DeltaTime);
        void UpdateDeathPose();
        void UpdateLunge(float DeltaTime);
        void StartHitFlash(float DamageDealt);
        void StartLunge(FVector Direction);
        void StartLungeToward(AActor* Target);
        void ApplyStatsRow();
        void ApplyStatEffects();
        void RegenerateMana(float DeltaTime);
        float CalculateFinalDamage(float RawDamage, bool bTrueDamage);
        float CalculateDamageAfterShield(float RawDamage, bool bTrueDamage);
        virtual float FilterIncomingDamage(float RawDamage, bool bTrueDamage, AUnshackledCharacterBase* Attacker);
        void ReflectDamage(float DamageTaken, AUnshackledCharacterBase* Attacker);
        void CheckForDeath(AUnshackledCharacterBase* Attacker);
        bool TryPayMana(float ManaCost);
        float GetTimerFractionLeft(FTimerHandle Handle) const;
        void ShowNotEnoughMana();
        FVector CleanAimDirection(FVector AimDirection);
        FVector FacingDirection = FVector(0.0f, 1.0f, 0.0f);
        FVector BaseSpriteScale = FVector(1.0f, 1.0f, 1.0f);
        FVector BaseSpriteLocation = FVector(0.0f, 0.0f, 0.0f);
        FLinearColor BaseSpriteColor = FLinearColor(1.0f, 1.0f, 1.0f, 1.0f);
        FVector LastVisualLocation = FVector(0.0f, 0.0f, 0.0f);
        FVector LungeDirection = FVector(0.0f, 1.0f, 0.0f);
        float LungeTimeLeft = 0.0f;
        float HitFlashTimeLeft = 0.0f;
        bool bSpriteFacingRight = true;
        bool bDeathPoseActive = false;
        bool bCanAttack = true;
        bool bCanDash = true;
        bool bInvulnerable = false;
        bool bCanUseSpecial = true;
        bool bCanUseUltimate = true;
        FVector PendingSpecialAim = FVector(0.0f, 1.0f, 0.0f);
        FVector PendingUltimateAim = FVector(0.0f, 1.0f, 0.0f);
        FTimerHandle AttackTimer;
        FTimerHandle DashImmunityTimer;
        FTimerHandle DashCooldownTimer;
        FTimerHandle DashDurationTimer;
        FTimerHandle SpecialWindupTimer;
        FTimerHandle SpecialCooldownTimer;
        FTimerHandle UltimateWindupTimer;
        FTimerHandle UltimateCooldownTimer;
        UFUNCTION()
        void ResetAttack();
        UFUNCTION()
        void EndInvulnerability();
        UFUNCTION()
        void ResetDash();
        UFUNCTION()
        void EndDash();
        UFUNCTION()
        void FinishSpecialWindup();
        UFUNCTION()
        void ResetSpecial();
        UFUNCTION()
        void FinishUltimateWindup();
        UFUNCTION()
        void ResetUltimate();
};
