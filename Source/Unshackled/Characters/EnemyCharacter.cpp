#include "EnemyCharacter.h"
#include "Characters/PartyMemberCharacter.h"
#include "Characters/FlowerCharacter.h"
#include "EngineUtils.h"
#include "Game/UnshackledGameInstance.h"
#include "UI/UnshackledHUD.h"
#include "GameFramework/CharacterMovementComponent.h"
AEnemyCharacter::AEnemyCharacter()
{
        PrimaryActorTick.bCanEverTick = true;
        bIsEnemy = true;
        AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
        ChestClass = AItemChestActor::StaticClass();
}
AUnshackledCharacterBase* AEnemyCharacter::FindTarget()
{
        float Now = GetWorld()->GetTimeSeconds();
        bool bNeedsNewTarget = false;
        if (Now - LastTargetPickTime >= RetargetInterval)
        {
                bNeedsNewTarget = true;
        }
        if (!IsValidTarget(AssignedTarget))
        {
                bNeedsNewTarget = true;
        }
        if (bNeedsNewTarget)
        {
                AssignedTarget = ChooseSpreadTarget();
                LastTargetPickTime = Now;
        }
        return AssignedTarget;
}
TArray<AUnshackledCharacterBase*> AEnemyCharacter::GetTargetCandidates() const
{
        TArray<AUnshackledCharacterBase*> Candidates;
        for (TActorIterator<APartyMemberCharacter> It(GetWorld()); It; ++It)
        {
                APartyMemberCharacter* Member = *It;
                if (Member != nullptr)
                {
                        bool bCanBeTargeted = Member->IsPlayerControlled();
                        if (Member->IsGrounded())
                        {
                                bCanBeTargeted = true;
                        }
                        if (Member->Health->IsDead())
                        {
                                bCanBeTargeted = false;
                        }
                        if (bCanBeTargeted)
                        {
                                Candidates.Add(Member);
                        }
                }
        }
        for (TActorIterator<AFlowerCharacter> FlowerIt(GetWorld()); FlowerIt; ++FlowerIt)
        {
                AFlowerCharacter* Flower = *FlowerIt;
                if (Flower != nullptr)
                {
                        if (!Flower->Health->IsDead())
                        {
                                Candidates.Add(Flower);
                        }
                }
        }
        return Candidates;
}
bool AEnemyCharacter::IsValidTarget(AUnshackledCharacterBase* Candidate) const
{
        if (Candidate == nullptr)
        {
                return false;
        }
        TArray<AUnshackledCharacterBase*> Candidates = GetTargetCandidates();
        return Candidates.Contains(Candidate);
}
int32 AEnemyCharacter::CountEnemiesOnTarget(AUnshackledCharacterBase* Candidate) const
{
        int32 Count = 0;
        for (TActorIterator<AEnemyCharacter> It(GetWorld()); It; ++It)
        {
                AEnemyCharacter* OtherEnemy = *It;
                if (OtherEnemy != this)
                {
                        if (!OtherEnemy->Health->IsDead())
                        {
                                if (OtherEnemy->AssignedTarget == Candidate)
                                {
                                        Count = Count + 1;
                                }
                        }
                }
        }
        return Count;
}
AUnshackledCharacterBase* AEnemyCharacter::ChooseSpreadTarget() const
{
        TArray<AUnshackledCharacterBase*> Candidates = GetTargetCandidates();
        AUnshackledCharacterBase* BestTarget = nullptr;
        int32 BestCount = 0;
        float BestDistance = 0.0f;
        for (int32 i = 0; i < Candidates.Num(); i++)
        {
                AUnshackledCharacterBase* Candidate = Candidates[i];
                int32 Count = CountEnemiesOnTarget(Candidate);
                float Distance = FVector::Dist2D(Candidate->GetActorLocation(), GetActorLocation());
                bool bIsBetter = false;
                if (BestTarget == nullptr)
                {
                        bIsBetter = true;
                }
                else
                {
                        if (Count < BestCount)
                        {
                                bIsBetter = true;
                        }
                        if (Count == BestCount)
                        {
                                if (Distance < BestDistance)
                                {
                                        bIsBetter = true;
                                }
                        }
                }
                if (bIsBetter)
                {
                        BestTarget = Candidate;
                        BestCount = Count;
                        BestDistance = Distance;
                }
        }
        return BestTarget;
}
void AEnemyCharacter::Tick(float DeltaTime)
{
        Super::Tick(DeltaTime);
        if (Health->IsDead())
        {
                return;
        }
        AUnshackledCharacterBase* Target = FindTarget();
        if (Target == nullptr)
        {
                return;
        }
        FVector VectorToTarget = Target->GetActorLocation() - GetActorLocation();
        VectorToTarget.Z = 0.0f;
        float DistanceToTarget = VectorToTarget.Size();
        FVector DirectionToTarget = VectorToTarget;
        DirectionToTarget.Normalize();
        if (DistanceToTarget > AttackTriggerDistance)
        {
                FVector2D MoveInput = FVector2D(DirectionToTarget.Y, DirectionToTarget.X);
                MoveCharacter(MoveInput);
        }
        else
        {
                FacingDirection = DirectionToTarget;
                BasicAttack();
        }
}
void AEnemyCharacter::Die()
{
        Super::Die();
        DropLoot();
        SetLifeSpan(1.0f);
}
void AEnemyCharacter::DropLoot()
{
        if (bIsMiniboss)
        {
                SpawnMinibossChest();
                return;
        }
        UUnshackledGameInstance* GameInstanceRef = Cast<UUnshackledGameInstance>(GetGameInstance());
        if (GameInstanceRef == nullptr)
        {
                return;
        }
        TArray<FName> Dropped = GameInstanceRef->RollEnemyDrops();
        if (Dropped.Num() == 0)
        {
                return;
        }
        FString Text = TEXT("Loot:");
        for (int32 i = 0; i < Dropped.Num(); i++)
        {
                Text = Text + TEXT(" ") + GameInstanceRef->GetItemName(Dropped[i]);
                if (i < Dropped.Num() - 1)
                {
                        Text = Text + TEXT(",");
                }
        }
        AUnshackledHUD* Hud = AUnshackledHUD::FindPlayerHUD(this);
        if (Hud != nullptr)
        {
                Hud->AddMessage(Text, FLinearColor(0.6f, 1.0f, 0.6f, 1.0f), 3.0f);
        }
}
bool AEnemyCharacter::HasMinibossChest() const
{
        for (TActorIterator<AItemChestActor> It(GetWorld()); It; ++It)
        {
                AItemChestActor* Chest = *It;
                if (Chest->bFromMiniboss)
                {
                        return true;
                }
        }
        return false;
}
void AEnemyCharacter::SpawnMinibossChest()
{
        if (ChestClass == nullptr)
        {
                return;
        }
        if (HasMinibossChest())
        {
                return;
        }
        FActorSpawnParameters SpawnParams;
        SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        AItemChestActor* Chest = GetWorld()->SpawnActor<AItemChestActor>(ChestClass, GetActorLocation(), FRotator::ZeroRotator, SpawnParams);
        if (Chest == nullptr)
        {
                return;
        }
        Chest->bFromMiniboss = true;
        AUnshackledHUD* Hud = AUnshackledHUD::FindPlayerHUD(this);
        if (Hud != nullptr)
        {
                Hud->AddMessage(TEXT("The director dropped a chest"), FLinearColor(1.0f, 0.85f, 0.2f, 1.0f), 4.0f);
        }
}
float AEnemyCharacter::GetFloorStatScale() const
{
        UUnshackledGameInstance* GameInstanceRef = Cast<UUnshackledGameInstance>(GetGameInstance());
        if (GameInstanceRef == nullptr)
        {
                return 1.0f;
        }
        return GameInstanceRef->GetEnemyStatScale();
}
