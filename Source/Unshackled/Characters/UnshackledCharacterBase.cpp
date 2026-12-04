#include "UnshackledCharacterBase.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/HitResult.h"
#include "PaperFlipbookComponent.h"
#include "PaperFlipbook.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/OverlapResult.h"
#include "Engine/Engine.h"
#include "CollisionQueryParams.h"
#include "DrawDebugHelpers.h"
#include "TimerManager.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "Game/UnshackledGameMode.h"
#include "Game/UnshackledGameInstance.h"
#include "Stats/CharacterStatsRow.h"
#include "UI/UnshackledHUD.h"
AUnshackledCharacterBase::AUnshackledCharacterBase()
{
        PrimaryActorTick.bCanEverTick = true;
        bUseControllerRotationYaw = false;
        GetCharacterMovement()->bOrientRotationToMovement = false;
        GetCharacterMovement()->BrakingDecelerationFlying = 1000.0f;
        GetCharacterMovement()->MaxAcceleration = 3500.0f;
        GetCharacterMovement()->BrakingDecelerationWalking = 3000.0f;
        GetSprite()->SetRelativeRotation(FRotator(0.0f, 90.0f, -90.0f));
        Health = CreateDefaultSubobject<UHealthComponent>(TEXT("Health"));
        Stats = CreateDefaultSubobject<UStatsComponent>(TEXT("Stats"));
}
void AUnshackledCharacterBase::BeginPlay()
{
        Super::BeginPlay();
        SetupVisuals();
        ApplyStatsRow();
        Stats->BaseMaxHealth = Health->MaxHealth;
        Stats->BaseDamage = AttackDamage;
        if (bIsEnemy)
        {
                UUnshackledGameInstance* GameInstanceRef = Cast<UUnshackledGameInstance>(GetGameInstance());
                if (GameInstanceRef != nullptr)
                {
                        Stats->BuffScale = GameInstanceRef->GetEnemyBuffScale();
                }
        }
}
void AUnshackledCharacterBase::ApplyStatsRow()
{
        if (StatsRowName.IsNone())
        {
                return;
        }
        UWorld* World = GetWorld();
        if (World == nullptr)
        {
                return;
        }
        AUnshackledGameMode* GameMode = World->GetAuthGameMode<AUnshackledGameMode>();
        if (GameMode == nullptr)
        {
                return;
        }
        if (GameMode->CharacterStatsTable == nullptr)
        {
                return;
        }
        FCharacterStatsRow* Row = GameMode->CharacterStatsTable->FindRow<FCharacterStatsRow>(StatsRowName, TEXT("ApplyStatsRow"));
        if (Row == nullptr)
        {
                UE_LOG(LogTemp, Warning, TEXT("No stats row named %s in the character stats table"), *StatsRowName.ToString());
                return;
        }
        float StatScale = GetFloorStatScale();
        float CostScale = GetFloorManaCostScale();
        Health->MaxHealth = Row->MaxHealth * StatScale;
        Health->CurrentHealth = Health->MaxHealth;
        AttackDamage = Row->Damage * StatScale;
        Stats->BaseDefense = Row->Defense * StatScale;
        Stats->BaseSpeed = Row->Speed;
        Stats->BaseMaxMana = Row->MaxMana * StatScale;
        ManaRegenPerSecond = Row->ManaRegenPerSecond * StatScale;
        AttackCooldown = Row->AttackCooldown;
        DashCooldown = Row->DashCooldown;
        SpecialManaCost = Row->SpecialManaCost * CostScale;
        SpecialCooldown = Row->SpecialCooldown;
        SpecialWindup = Row->SpecialWindup;
        UltimateManaCost = Row->UltimateManaCost * CostScale;
        UltimateCooldown = Row->UltimateCooldown;
        UltimateWindup = Row->UltimateWindup;
        if (Stats->bHasMana)
        {
                Stats->CurrentMana = Stats->GetFinal(ECharacterStat::MaxMana);
        }
}
float AUnshackledCharacterBase::GetFloorStatScale() const
{
        return 1.0f;
}
float AUnshackledCharacterBase::GetFloorManaCostScale() const
{
        return 1.0f;
}
float AUnshackledCharacterBase::GetManaRegenScale() const
{
        return 1.0f;
}
float AUnshackledCharacterBase::GetCooldownScale() const
{
        return 1.0f;
}
float AUnshackledCharacterBase::GetTimerFractionLeft(FTimerHandle Handle) const
{
        float TimeLeft = GetWorldTimerManager().GetTimerRemaining(Handle);
        if (TimeLeft <= 0.0f)
        {
                return 0.0f;
        }
        float TimePassed = GetWorldTimerManager().GetTimerElapsed(Handle);
        float TotalTime = TimeLeft + TimePassed;
        if (TotalTime <= 0.0f)
        {
                return 0.0f;
        }
        return TimeLeft / TotalTime;
}
float AUnshackledCharacterBase::GetDashCooldownFraction() const
{
        return GetTimerFractionLeft(DashCooldownTimer);
}
float AUnshackledCharacterBase::GetSpecialCooldownFraction() const
{
        return GetTimerFractionLeft(SpecialCooldownTimer);
}
float AUnshackledCharacterBase::GetUltimateCooldownFraction() const
{
        return GetTimerFractionLeft(UltimateCooldownTimer);
}
void AUnshackledCharacterBase::Tick(float DeltaTime)
{
        Super::Tick(DeltaTime);
        ApplyStatEffects();
        RegenerateMana(DeltaTime);
        UpdateVisuals(DeltaTime);
}
void AUnshackledCharacterBase::SetupVisuals()
{
        BaseSpriteScale = GetSprite()->GetRelativeScale3D();
        BaseSpriteLocation = GetSprite()->GetRelativeLocation();
        BaseSpriteColor = GetSprite()->GetSpriteColor();
        LastVisualLocation = GetActorLocation();
        if (IdleFlipbook == nullptr)
        {
                IdleFlipbook = GetSprite()->GetFlipbook();
        }
}
void AUnshackledCharacterBase::UpdateVisuals(float DeltaTime)
{
        UpdateSpriteSide();
        UpdateDeathPose();
        UpdateMoveFlipbook(DeltaTime);
        UpdateSpriteColor(DeltaTime);
        UpdateLunge(DeltaTime);
}
void AUnshackledCharacterBase::UpdateSpriteSide()
{
        if (Health->IsDead())
        {
                return;
        }
        float SideAmount = FacingDirection.Y;
        if (LungeTimeLeft > 0.0f)
        {
                SideAmount = LungeDirection.Y;
        }
        if (SideAmount > 0.1f)
        {
                bSpriteFacingRight = true;
        }
        if (SideAmount < -0.1f)
        {
                bSpriteFacingRight = false;
        }
        FVector NewScale = BaseSpriteScale;
        if (bSpriteFacingRight != bArtFacesRight)
        {
                NewScale.X = NewScale.X * -1.0f;
        }
        GetSprite()->SetRelativeScale3D(NewScale);
}
void AUnshackledCharacterBase::UpdateDeathPose()
{
        if (Health->IsDead())
        {
                if (!bDeathPoseActive)
                {
                        bDeathPoseActive = true;
                        GetSprite()->Stop();
                }
        }
        else
        {
                if (bDeathPoseActive)
                {
                        bDeathPoseActive = false;
                        GetSprite()->Play();
                }
        }
}
void AUnshackledCharacterBase::UpdateMoveFlipbook(float DeltaTime)
{
        FVector CurrentLocation = GetActorLocation();
        float DistanceMoved = FVector::Dist2D(CurrentLocation, LastVisualLocation);
        LastVisualLocation = CurrentLocation;
        if (Health->IsDead())
        {
                return;
        }
        if (DeltaTime <= 0.0f)
        {
                return;
        }
        UPaperFlipbook* WantedFlipbook = IdleFlipbook;
        if (RunFlipbook != nullptr)
        {
                float MoveSpeed = DistanceMoved / DeltaTime;
                if (MoveSpeed > RunSpeedThreshold)
                {
                        WantedFlipbook = RunFlipbook;
                }
        }
        if (WantedFlipbook == nullptr)
        {
                return;
        }
        if (GetSprite()->GetFlipbook() != WantedFlipbook)
        {
                GetSprite()->SetFlipbook(WantedFlipbook);
        }
}
void AUnshackledCharacterBase::UpdateSpriteColor(float DeltaTime)
{
        FLinearColor NewColor = BaseSpriteColor;
        if (HitFlashTimeLeft > 0.0f)
        {
                HitFlashTimeLeft = HitFlashTimeLeft - DeltaTime;
                NewColor = HitFlashColor;
        }
        if (Health->IsDead())
        {
                NewColor = DeathColor;
        }
        GetSprite()->SetSpriteColor(NewColor);
}
void AUnshackledCharacterBase::UpdateLunge(float DeltaTime)
{
        if (LungeTimeLeft <= 0.0f)
        {
                return;
        }
        LungeTimeLeft = LungeTimeLeft - DeltaTime;
        if (Health->IsDead())
        {
                LungeTimeLeft = 0.0f;
        }
        if (LungeTimeLeft <= 0.0f)
        {
                GetSprite()->SetRelativeLocation(BaseSpriteLocation);
                return;
        }
        float HalfDuration = LungeDuration / 2.0f;
        float LungeStrength = LungeTimeLeft / HalfDuration;
        if (LungeTimeLeft > HalfDuration)
        {
                LungeStrength = (LungeDuration - LungeTimeLeft) / HalfDuration;
        }
        FVector LungeOffset = LungeDirection * (LungeDistance * LungeStrength);
        GetSprite()->SetRelativeLocation(BaseSpriteLocation + LungeOffset);
}
void AUnshackledCharacterBase::StartHitFlash(float DamageDealt)
{
        float MinDamage = Health->MaxHealth * HitFlashMinHealthFraction;
        if (DamageDealt <= MinDamage)
        {
                return;
        }
        HitFlashTimeLeft = HitFlashDuration;
}
void AUnshackledCharacterBase::StartLunge(FVector Direction)
{
        Direction.Z = 0.0f;
        if (Direction.IsNearlyZero())
        {
                return;
        }
        if (LungeDuration <= 0.0f)
        {
                return;
        }
        Direction.Normalize();
        LungeDirection = Direction;
        LungeTimeLeft = LungeDuration;
}
void AUnshackledCharacterBase::StartLungeToward(AActor* Target)
{
        if (Target == nullptr)
        {
                return;
        }
        if (Target == this)
        {
                return;
        }
        StartLunge(Target->GetActorLocation() - GetActorLocation());
}
void AUnshackledCharacterBase::ApplyStatEffects()
{
        float FinalSpeed = Stats->GetFinal(ECharacterStat::Speed);
        GetCharacterMovement()->MaxFlySpeed = FinalSpeed;
        float FinalMaxHealth = Stats->GetFinal(ECharacterStat::MaxHealth);
        Health->SetMaxHealthFromStats(FinalMaxHealth);
}
void AUnshackledCharacterBase::RegenerateMana(float DeltaTime)
{
        if (!Stats->bHasMana)
        {
                return;
        }
        if (Health->IsDead())
        {
                return;
        }
        float ManaGained = ManaRegenPerSecond * GetManaRegenScale() * DeltaTime;
        Stats->RestoreMana(ManaGained);
}
FVector AUnshackledCharacterBase::GetFacingDirection() const
{
        return FacingDirection;
}
void AUnshackledCharacterBase::MoveCharacter(FVector2D Direction)
{
        if (!Direction.IsNearlyZero())
        {
                FVector NewFacing = FVector(Direction.Y, Direction.X, 0.0f);
                NewFacing.Normalize();
                FacingDirection = NewFacing;
        }
        if (!Stats->CanMove())
        {
                return;
        }
        AddMovementInput(FVector(1.0f, 0.0f, 0.0f), Direction.Y);
        AddMovementInput(FVector(0.0f, 1.0f, 0.0f), Direction.X);
}
float AUnshackledCharacterBase::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
        AController* EventInstigator, AActor* DamageCauser)
{
        AUnshackledCharacterBase* Attacker = Cast<AUnshackledCharacterBase>(DamageCauser);
        return ApplyHit(DamageAmount, false, Attacker);
}
float AUnshackledCharacterBase::ApplyHit(float RawDamage, bool bTrueDamage, AUnshackledCharacterBase* Attacker)
{
        if (Health->IsDead())
        {
                return 0.0f;
        }
        if (bInvulnerable)
        {
                return 0.0f;
        }
        RawDamage = FilterIncomingDamage(RawDamage, bTrueDamage, Attacker);
        float FinalDamage = CalculateDamageAfterShield(RawDamage, bTrueDamage);
        Stats->ConsumeHit();
        float HealthBefore = Health->CurrentHealth;
        Health->TakeHit(FinalDamage);
        float HealthAfter = Health->CurrentHealth;
        float DamageDealt = HealthBefore - HealthAfter;
        StartHitFlash(DamageDealt);
        CheckForDeath(Attacker);
        if (Attacker != nullptr)
        {
                Attacker->OnDealtDamage(this, DamageDealt);
        }
        ReflectDamage(DamageDealt, Attacker);
        return DamageDealt;
}
bool AUnshackledCharacterBase::TakeExecute(AUnshackledCharacterBase* Attacker)
{
        if (Health->IsDead())
        {
                return false;
        }
        if (bInvulnerable)
        {
                return false;
        }
        Health->CurrentHealth = 0.0f;
        CheckForDeath(Attacker);
        return Health->IsDead();
}
float AUnshackledCharacterBase::CalculateFinalDamage(float RawDamage, bool bTrueDamage)
{
        float FinalDamage = RawDamage;
        if (!bTrueDamage)
        {
                float DefenseValue = Stats->GetFinal(ECharacterStat::Defense);
                float DefenseScale = Stats->DefenseScale;
                float Mitigation = DefenseScale / (DefenseScale + DefenseValue);
                FinalDamage = FinalDamage * Mitigation;
        }
        float IncomingMultiplier = Stats->GetFinal(ECharacterStat::IncomingDamage);
        FinalDamage = FinalDamage * IncomingMultiplier;
        return FinalDamage;
}
float AUnshackledCharacterBase::FilterIncomingDamage(float RawDamage, bool bTrueDamage, AUnshackledCharacterBase* Attacker)
{
        return RawDamage;
}
void AUnshackledCharacterBase::ReflectDamage(float DamageTaken, AUnshackledCharacterBase* Attacker)
{
        if (Attacker == nullptr)
        {
                return;
        }
        if (DamageTaken <= 0.0f)
        {
                return;
        }
        float ReflectFraction = Stats->GetFinal(ECharacterStat::Reflect);
        if (ReflectFraction <= 0.0f)
        {
                return;
        }
        Attacker->ApplyHit(DamageTaken * ReflectFraction, true, nullptr);
}
float AUnshackledCharacterBase::CalculateDamageAfterShield(float RawDamage, bool bTrueDamage)
{
        if (Health->Shield <= 0.0f)
        {
                return CalculateFinalDamage(RawDamage, bTrueDamage);
        }
        float ShieldHit = CalculateFinalDamage(RawDamage, true);
        if (ShieldHit <= 0.0f)
        {
                return 0.0f;
        }
        float Absorbed = Health->AbsorbWithShield(ShieldHit);
        float FractionLeft = (ShieldHit - Absorbed) / ShieldHit;
        float RawDamageLeft = RawDamage * FractionLeft;
        return CalculateFinalDamage(RawDamageLeft, bTrueDamage);
}
void AUnshackledCharacterBase::CheckForDeath(AUnshackledCharacterBase* Attacker)
{
        if (!Health->IsDead())
        {
                return;
        }
        bool bDeathCancelled = WouldDie();
        if (bDeathCancelled)
        {
                return;
        }
        Die();
        if (Attacker != nullptr)
        {
                Attacker->OnKilledTarget(this);
        }
}
void AUnshackledCharacterBase::DealDamage(AUnshackledCharacterBase* Target, float AbilityScale, bool bTrueDamage)
{
        if (Target == nullptr)
        {
                return;
        }
        float DamageStat = Stats->GetFinal(ECharacterStat::Damage);
        float RawDamage = DamageStat * AbilityScale;
        Target->ApplyHit(RawDamage, bTrueDamage, this);
}
void AUnshackledCharacterBase::OnDealtDamage(AUnshackledCharacterBase* Target, float DamageDealt)
{
        float LifestealFraction = Stats->GetFinal(ECharacterStat::Lifesteal);
        if (LifestealFraction > 0.0f)
        {
                float HealthToGain = DamageDealt * LifestealFraction;
                Health->Heal(HealthToGain);
        }
}
void AUnshackledCharacterBase::OnKilledTarget(AUnshackledCharacterBase* Target)
{
}
bool AUnshackledCharacterBase::WouldDie()
{
        return false;
}
void AUnshackledCharacterBase::Die()
{
        Health->Shield = 0.0f;
        GetCharacterMovement()->DisableMovement();
        SetActorEnableCollision(false);
}
void AUnshackledCharacterBase::BasicAttack()
{
        AttackInDirection(FacingDirection);
}
void AUnshackledCharacterBase::AttackInDirection(FVector Direction)
{
        Direction.Z = 0.0f;
        Direction.Normalize();
        if (!bCanAttack)
        {
                return;
        }
        if (Health->IsDead())
        {
                return;
        }
        if (!Stats->CanAct())
        {
                return;
        }
        bCanAttack = false;
        GetWorldTimerManager().SetTimer(AttackTimer, this, &AUnshackledCharacterBase::ResetAttack, AttackCooldown, false);
        StartLunge(Direction);
        PerformBasicAttack(Direction);
}
void AUnshackledCharacterBase::PerformBasicAttack(FVector Direction)
{
        FVector SphereCenter = GetActorLocation() + (Direction * AttackRange);
        TArray<FOverlapResult> OverlapResults;
        FCollisionQueryParams QueryParams;
        QueryParams.AddIgnoredActor(this);
        FCollisionObjectQueryParams ObjectParams;
        ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
        FCollisionShape Sphere = FCollisionShape::MakeSphere(AttackRadius);
        GetWorld()->OverlapMultiByObjectType(OverlapResults, SphereCenter, FQuat::Identity, ObjectParams, Sphere, QueryParams);
        TArray<AActor*> ActorsAlreadyHit;
        for (int32 i = 0; i < OverlapResults.Num(); i++)
        {
                AActor* HitActor = OverlapResults[i].GetActor();
                if (HitActor == nullptr)
                {
                        continue;
                }
                if (ActorsAlreadyHit.Contains(HitActor))
                {
                        continue;
                }
                ActorsAlreadyHit.Add(HitActor);
                AUnshackledCharacterBase* OtherCharacter = Cast<AUnshackledCharacterBase>(HitActor);
                if (OtherCharacter == nullptr)
                {
                        continue;
                }
                if (OtherCharacter->bIsEnemy == bIsEnemy)
                {
                        continue;
                }
                DealDamage(OtherCharacter, 1.0f, false);
        }
        DrawDebugSphere(GetWorld(), SphereCenter, AttackRadius, 12, FColor::Red, false, 0.2f);
}
void AUnshackledCharacterBase::ResetAttack()
{
        bCanAttack = true;
}
void AUnshackledCharacterBase::Dash()
{
        if (!bCanDash)
        {
                return;
        }
        if (Health->IsDead())
        {
                return;
        }
        if (!Stats->CanMove())
        {
                return;
        }
        bCanDash = false;
        bInvulnerable = true;
        FVector DashVelocity = FacingDirection * DashSpeed;
        LaunchCharacter(DashVelocity, true, true);
        GetWorldTimerManager().SetTimer(DashDurationTimer, this, &AUnshackledCharacterBase::EndDash, DashDuration, false);
        GetWorldTimerManager().SetTimer(DashImmunityTimer, this,
                &AUnshackledCharacterBase::EndInvulnerability, DashImmunityTime, false);
        GetWorldTimerManager().SetTimer(DashCooldownTimer,
                this, &AUnshackledCharacterBase::ResetDash, DashCooldown, false);
}
void AUnshackledCharacterBase::EndDash()
{
        GetCharacterMovement()->SetMovementMode(MOVE_Flying);
        GetCharacterMovement()->Velocity = FVector::ZeroVector;
}
void AUnshackledCharacterBase::EndInvulnerability()
{
        bInvulnerable = false;
}
void AUnshackledCharacterBase::ResetDash()
{
        bCanDash = true;
}
void AUnshackledCharacterBase::ReviveCharacter()
{
        if (!Health->IsDead())
        {
                return;
        }
        Health->Revive();
        SetActorEnableCollision(true);
        GetCharacterMovement()->SetMovementMode(MOVE_Flying);
}
void AUnshackledCharacterBase::ReviveCharacterAt(float HealthFraction)
{
        if (!Health->IsDead())
        {
                return;
        }
        float NewHealth = Health->MaxHealth * HealthFraction;
        if (NewHealth < 1.0f)
        {
                NewHealth = 1.0f;
        }
        if (NewHealth > Health->MaxHealth)
        {
                NewHealth = Health->MaxHealth;
        }
        Health->CurrentHealth = NewHealth;
        SetActorEnableCollision(true);
        GetCharacterMovement()->SetMovementMode(MOVE_Flying);
}
bool AUnshackledCharacterBase::TryPayMana(float ManaCost)
{
        if (ManaCost <= 0.0f)
        {
                return true;
        }
        bool bPaid = Stats->SpendMana(ManaCost);
        if (!bPaid)
        {
                ShowNotEnoughMana();
        }
        return bPaid;
}
void AUnshackledCharacterBase::ShowNotEnoughMana()
{
        if (!IsPlayerControlled())
        {
                return;
        }
        AUnshackledHUD* Hud = AUnshackledHUD::FindPlayerHUD(this);
        if (Hud == nullptr)
        {
                return;
        }
        Hud->AddMessage(TEXT("Not enough mana"), FLinearColor(1.0f, 0.6f, 0.2f, 1.0f), 1.0f);
}
FVector AUnshackledCharacterBase::CleanAimDirection(FVector AimDirection)
{
        AimDirection.Z = 0.0f;
        if (AimDirection.IsNearlyZero())
        {
                return FacingDirection;
        }
        AimDirection.Normalize();
        return AimDirection;
}
void AUnshackledCharacterBase::UseSpecial(FVector AimDirection)
{
        if (!bCanUseSpecial)
        {
                return;
        }
        if (Health->IsDead())
        {
                return;
        }
        if (!Stats->CanAct())
        {
                return;
        }
        bool bPaid = TryPayMana(SpecialManaCost);
        if (!bPaid)
        {
                return;
        }
        if (SpecialCooldown > 0.0f)
        {
                bCanUseSpecial = false;
                float SpecialCooldownTime = SpecialCooldown * GetCooldownScale();
                GetWorldTimerManager().SetTimer(SpecialCooldownTimer, this,
                        &AUnshackledCharacterBase::ResetSpecial, SpecialCooldownTime, false);
        }
        PendingSpecialAim = CleanAimDirection(AimDirection);
        if (SpecialWindup > 0.0f)
        {
                GetWorldTimerManager().SetTimer(SpecialWindupTimer, this,
                        &AUnshackledCharacterBase::FinishSpecialWindup, SpecialWindup, false);
        }
        else
        {
                FinishSpecialWindup();
        }
}
void AUnshackledCharacterBase::FinishSpecialWindup()
{
        if (Health->IsDead())
        {
                return;
        }
        if (!Stats->CanAct())
        {
                return;
        }
        StartLunge(PendingSpecialAim);
        PerformSpecial(PendingSpecialAim);
}
void AUnshackledCharacterBase::ResetSpecial()
{
        bCanUseSpecial = true;
}
void AUnshackledCharacterBase::UseUltimate(FVector AimDirection)
{
        if (!bCanUseUltimate)
        {
                return;
        }
        if (Health->IsDead())
        {
                return;
        }
        if (!Stats->CanAct())
        {
                return;
        }
        bool bPaid = TryPayMana(UltimateManaCost);
        if (!bPaid)
        {
                return;
        }
        if (UltimateCooldown > 0.0f)
        {
                bCanUseUltimate = false;
                float UltimateCooldownTime = UltimateCooldown * GetCooldownScale();
                GetWorldTimerManager().SetTimer(UltimateCooldownTimer, this,
                        &AUnshackledCharacterBase::ResetUltimate, UltimateCooldownTime, false);
        }
        PendingUltimateAim = CleanAimDirection(AimDirection);
        if (UltimateWindup > 0.0f)
        {
                GetWorldTimerManager().SetTimer(UltimateWindupTimer, this,
                        &AUnshackledCharacterBase::FinishUltimateWindup, UltimateWindup, false);
        }
        else
        {
                FinishUltimateWindup();
        }
}
void AUnshackledCharacterBase::FinishUltimateWindup()
{
        if (Health->IsDead())
        {
                return;
        }
        if (!Stats->CanAct())
        {
                return;
        }
        StartLunge(PendingUltimateAim);
        PerformUltimate(PendingUltimateAim);
}
void AUnshackledCharacterBase::ResetUltimate()
{
        bCanUseUltimate = true;
}
void AUnshackledCharacterBase::PerformSpecial(FVector AimDirection)
{
}
void AUnshackledCharacterBase::PerformUltimate(FVector AimDirection)
{
}
float AUnshackledCharacterBase::GetDistanceToWall(FVector StartLocation, FVector EndLocation)
{
        FHitResult WallHit;
        FCollisionObjectQueryParams ObjectParams;
        ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
        FCollisionQueryParams QueryParams;
        QueryParams.AddIgnoredActor(this);
        bool bHitWall = GetWorld()->LineTraceSingleByObjectType(WallHit, StartLocation, EndLocation, ObjectParams, QueryParams);
        if (!bHitWall)
        {
                return -1.0f;
        }
        return WallHit.Distance;
}
bool AUnshackledCharacterBase::HasWallBetween(FVector StartLocation, FVector EndLocation)
{
        FVector TraceStart = StartLocation;
        TraceStart.Z = GetActorLocation().Z;
        FVector TraceEnd = EndLocation;
        TraceEnd.Z = GetActorLocation().Z;
        float DistanceToWall = GetDistanceToWall(TraceStart, TraceEnd);
        if (DistanceToWall < 0.0f)
        {
                return false;
        }
        return true;
}
FVector AUnshackledCharacterBase::GetWallSafeLocation(FVector StartLocation, FVector DesiredLocation)
{
        FVector TraceStart = StartLocation;
        TraceStart.Z = DesiredLocation.Z;
        FVector MoveDirection = DesiredLocation - TraceStart;
        float MoveLength = MoveDirection.Size();
        if (MoveLength <= 0.0f)
        {
                return DesiredLocation;
        }
        MoveDirection = MoveDirection / MoveLength;
        float Padding = GetCapsuleComponent()->GetScaledCapsuleRadius() + WallGap;
        FVector TraceEnd = DesiredLocation + (MoveDirection * Padding);
        float DistanceToWall = GetDistanceToWall(TraceStart, TraceEnd);
        if (DistanceToWall < 0.0f)
        {
                return DesiredLocation;
        }
        float SafeDistance = DistanceToWall - Padding;
        if (SafeDistance < 0.0f)
        {
                SafeDistance = 0.0f;
        }
        FVector SafeLocation = TraceStart + (MoveDirection * SafeDistance);
        return SafeLocation;
}
void AUnshackledCharacterBase::MoveWithoutPassingWalls(FVector DesiredLocation)
{
        FVector SafeLocation = GetWallSafeLocation(GetActorLocation(), DesiredLocation);
        SetActorLocation(SafeLocation);
}
