#pragma once
#include "CoreMinimal.h"
#include "UnshackledCharacterBase.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/Texture2D.h"
#include "PartyMemberCharacter.generated.h"
class ATurnBattleManager;
struct FBattleMoveRow;
struct FActiveItemRow;
UCLASS()
class UNSHACKLED_API APartyMemberCharacter : public AUnshackledCharacterBase
{
        GENERATED_BODY()
public:
        APartyMemberCharacter();
        virtual void Tick(float DeltaTime) override;
        void SetFollowing(bool bShouldFollow);
        bool IsFollowing() const;
        FVector GetLastMoveDirection() const;
        bool IsGrounded() const;
        bool IsInTurnBattle() const;
        bool CanBeGrounded() const;
        float GetGroundCooldownRemaining() const;
        void GroundAlly();
        void RecallAlly();
        virtual void OnSwappedIn(APartyMemberCharacter* PreviousLeader);
        virtual void OnSwappedOut(APartyMemberCharacter* NewLeader);
        virtual void PerformRetribution();
        virtual void PerformBattleMove(ATurnBattleManager* Manager, FName MoveId, const FBattleMoveRow* Move, int32 TargetIndex);
        virtual void OnBattleRoundEnd(ATurnBattleManager* Manager);
        virtual void OnBattlePlayerPhaseStart(ATurnBattleManager* Manager);
        virtual void OnBattlePlayerPhaseEnd(ATurnBattleManager* Manager);
        virtual bool CanUseBattleMove(FName MoveId) const;
        virtual FString GetBattleCardNote() const;
        virtual void OnBattleEnemyTurn(ATurnBattleManager* Manager, int32 EnemyIndex);
        virtual void OnBattleActionChosen(ATurnBattleManager* Manager, FName EntryName);
        virtual void PerformBattleRetribution(ATurnBattleManager* Manager);
        void UseBattleMove(ATurnBattleManager* Manager, FName MoveId, const FBattleMoveRow* Move, int32 TargetIndex);
        void SetNextAttackBonus(float Bonus);
        bool MoveTargetsEnemy(const FBattleMoveRow* Move) const;
        void SetBattleShelter(APartyMemberCharacter* Guardian, float Share);
        void ClearBattleShelter();
        APartyMemberCharacter* GetShelterGuardian() const;
        bool CanReceiveItem(const FActiveItemRow* Item) const;
        bool ReceiveItem(const FActiveItemRow* Item, bool bInBattle);
        void RefreshArtifactEffects();
        void AddCappedShield(float Amount, float CapAmount);
        void CountDownItemShieldRound();
        UPROPERTY(VisibleAnywhere, Category = "Camera")
        USpringArmComponent* CameraArm;
        UPROPERTY(VisibleAnywhere, Category = "Camera")
        UCameraComponent* Camera;
        UPROPERTY(EditAnywhere, Category = "Game Over")
        float GameOverDelay = 2.0f;
        UPROPERTY(EditAnywhere, Category = "Party")
        float FollowDistance = 170.0f;
        UPROPERTY(EditAnywhere, Category = "Party")
        float FollowSideOffset = 90.0f;
        UPROPERTY(EditAnywhere, Category = "Party")
        float FollowRowGap = 150.0f;
        UPROPERTY(EditAnywhere, Category = "Party")
        float FollowArriveRadius = 20.0f;
        UPROPERTY(EditAnywhere, Category = "Party")
        float MovingSpeedThreshold = 50.0f;
        UPROPERTY(EditAnywhere, Category = "Party")
        FString DisplayName = TEXT("Ally");
        UPROPERTY(EditAnywhere, Category = "Party")
        UTexture2D* Portrait = nullptr;
        UPROPERTY(EditAnywhere, Category = "Party")
        FLinearColor AuraColor = FLinearColor(0.0f, 0.8f, 0.8f, 1.0f);
        UPROPERTY(EditAnywhere, Category = "Grounding")
        float GroundCooldown = 30.0f;
        UPROPERTY(EditAnywhere, Category = "Grounding")
        float GroundManaDrainPerSecond = 8.0f;
protected:
        virtual void BeginPlay() override;
        virtual float GetFloorStatScale() const override;
        virtual float GetFloorManaCostScale() const override;
        virtual float GetManaRegenScale() const override;
        virtual float GetCooldownScale() const override;
        virtual void Die() override;
        virtual void GroundedTick(float DeltaTime);
        virtual float FilterIncomingDamage(float RawDamage, bool bTrueDamage, AUnshackledCharacterBase* Attacker) override;
        float HitBattleEnemy(AUnshackledCharacterBase* Target, float Power, bool bTrueDamage);
        float HitBattleTarget(ATurnBattleManager* Manager, int32 TargetIndex, float Power, bool bTrueDamage);
        float HitAllBattleEnemies(ATurnBattleManager* Manager, float Power, bool bTrueDamage);
        void AddBattleModifier(AUnshackledCharacterBase* Target, FName SourceId, ECharacterStat Stat, EModifierKind Kind, float Amount, int32 Turns);
        ATurnBattleManager* FindBattleManager() const;
        void ShowBattleMessage(FString Text, FColor Color);
        void FollowLeader();
        void UpdateLastMoveDirection();
        FVector GetFollowSlotLocation(APawn* LeaderPawn) const;
        int32 GetFollowSlotIndex(APawn* LeaderPawn) const;
        int32 CountFollowers(APawn* LeaderPawn) const;
        bool IsSlotFollower(APartyMemberCharacter* Member, APawn* LeaderPawn) const;
        float GetBrakingDistance() const;
        void UpdateGroundCooldown(float DeltaTime);
        void DrainGroundedMana(float DeltaTime);
        bool RollEnemyAttackFails();
        void AddItemModifier(FName SourceId, ECharacterStat Stat, float Amount, const FActiveItemRow* Item, bool bInBattle);
        void AddArtifactModifier(ECharacterStat Stat, EModifierKind Kind, float Amount);
        void TickItemShield(float DeltaTime);
        void ExpireItemShield();
        float ItemShieldAmount = 0.0f;
        float ItemShieldSecondsLeft = 0.0f;
        int32 ItemShieldRoundsLeft = 0;
        bool bIsFollowing = false;
        FVector LastMoveDirection = FVector(0.0f, 1.0f, 0.0f);
        bool bIsGrounded = false;
        float GroundCooldownRemaining = 0.0f;
        UPROPERTY()
        APartyMemberCharacter* ShelterGuardian = nullptr;
        float ShelterShare = 0.0f;
        float NextAttackBonus = 0.0f;
        FTimerHandle GameOverTimer;
        UFUNCTION()
        void RestartLevelAfterDeath();
};
