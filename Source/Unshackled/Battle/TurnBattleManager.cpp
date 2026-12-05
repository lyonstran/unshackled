#include "Battle/TurnBattleManager.h"
#include "Characters/PartyMemberCharacter.h"
#include "Characters/BossCharacter.h"
#include "Characters/BattleSummonCharacter.h"
#include "UI/UnshackledHUD.h"
#include "Game/UnshackledGameInstance.h"
#include "Components/DialogueComponent.h"
#include "Items/ItemRows.h"
#include "InputCoreTypes.h"
#include "EngineUtils.h"
#include "Engine/Engine.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
ATurnBattleManager::ATurnBattleManager()
{
	PrimaryActorTick.bCanEverTick = true;
	PartyPositions.Add(FVector(0.0f, 0.0f, 0.0f));
	PartyPositions.Add(FVector(-140.0f, 230.0f, 0.0f));
	PartyPositions.Add(FVector(-280.0f, 0.0f, 0.0f));
	PartyPositions.Add(FVector(-420.0f, 230.0f, 0.0f));
}
void ATurnBattleManager::BeginPlay()
{
	Super::BeginPlay();
	if (bGiveAllItemsForTesting)
	{
		UUnshackledGameInstance* GameInstanceRef = GetUnshackledGameInstance();
		if (GameInstanceRef != nullptr)
		{
			GameInstanceRef->GiveAllItems();
		}
	}
	SpawnMissingParty();
	SpawnBossIfMissing();
	FindBoss();
	FindParty();
	SpawnDebugSummons();
	BuildBossRows();
	StartPlayerPhase();
	PlayBossIntroScene();
}
UDialogueComponent* ATurnBattleManager::FindDialogue() const
{
	APlayerController* Controller = UGameplayStatics::GetPlayerController(this, 0);
	if (Controller == nullptr)
	{
		return nullptr;
	}
	return Controller->FindComponentByClass<UDialogueComponent>();
}
void ATurnBattleManager::PlayBossIntroScene()
{
	UDialogueComponent* Dialogue = FindDialogue();
	if (Dialogue == nullptr)
	{
		return;
	}
	UUnshackledGameInstance* GameInstanceRef = GetUnshackledGameInstance();
	if (GameInstanceRef == nullptr)
	{
		return;
	}
	IntroSceneId = GameInstanceRef->GetFloorSceneId(TEXT("BossIntro"));
	bIntroPlaying = Dialogue->PlayScene(IntroSceneId);
	if (bIntroPlaying)
	{
		PrepareStoryStage(Dialogue);
	}
}
void ATurnBattleManager::PrepareStoryStage(UDialogueComponent* Dialogue)
{
	if (Boss == nullptr)
	{
		return;
	}
	if (!Dialogue->SceneHasCue(IntroSceneId, FName("RevealBoss")))
	{
		return;
	}
	Boss->SetActorHiddenInGame(true);
	SetExcludedMembersHidden(false);
}
void ATurnBattleManager::UpdateIntroScene()
{
	if (!bIntroPlaying)
	{
		return;
	}
	UDialogueComponent* Dialogue = FindDialogue();
	if (Dialogue != nullptr)
	{
		if (Dialogue->IsSceneActive(IntroSceneId))
		{
			return;
		}
	}
	bIntroPlaying = false;
	RevealBoss();
}
bool ATurnBattleManager::IsIntroPlaying() const
{
	return bIntroPlaying;
}
void ATurnBattleManager::WinForTesting()
{
	if (bIntroPlaying)
	{
		return;
	}
	if (Boss == nullptr)
	{
		return;
	}
	Boss->TakeExecute(nullptr);
	CheckForEnd();
}
void ATurnBattleManager::RunStoryCue(FName Cue)
{
	if (Cue == FName("RevealBoss"))
	{
		RevealBoss();
	}
	if (Cue == FName("RevealSummons"))
	{
		RevealSummons();
	}
}
void ATurnBattleManager::RevealBoss()
{
	if (Boss == nullptr)
	{
		return;
	}
	Boss->SetActorHiddenInGame(false);
	SetExcludedMembersHidden(true);
}
void ATurnBattleManager::RevealSummons()
{
	if (Boss == nullptr)
	{
		return;
	}
	Boss->SpawnStorySummons(this);
}
void ATurnBattleManager::SetExcludedMembersHidden(bool bHideMembers)
{
	for (TActorIterator<APartyMemberCharacter> It(GetWorld()); It; ++It)
	{
		APartyMemberCharacter* Member = *It;
		if (IsExcludedFromBattle(Member))
		{
			Member->SetActorHiddenInGame(bHideMembers);
		}
	}
}
bool ATurnBattleManager::IsLastFloor() const
{
	UUnshackledGameInstance* GameInstanceRef = GetUnshackledGameInstance();
	if (GameInstanceRef == nullptr)
	{
		return false;
	}
	return GameInstanceRef->IsLastFloor();
}
void ATurnBattleManager::StartBossVanish()
{
	if (Boss == nullptr)
	{
		return;
	}
	if (IsLastFloor())
	{
		Boss->StartVanish();
	}
}
float ATurnBattleManager::GetWinDelay() const
{
	if (Boss == nullptr)
	{
		return WinInputDelay;
	}
	if (IsLastFloor())
	{
		return WinInputDelay + Boss->VanishDuration;
	}
	return WinInputDelay;
}
bool ATurnBattleManager::UpdateWinScene()
{
	UDialogueComponent* Dialogue = FindDialogue();
	if (Dialogue == nullptr)
	{
		return false;
	}
	if (!bWinSceneStarted)
	{
		bWinSceneStarted = true;
		UUnshackledGameInstance* GameInstanceRef = GetUnshackledGameInstance();
		if (GameInstanceRef == nullptr)
		{
			return false;
		}
		WinSceneId = GameInstanceRef->GetFloorSceneId(TEXT("BossWin"));
		bWinScenePlaying = Dialogue->PlayScene(WinSceneId);
	}
	if (!bWinScenePlaying)
	{
		return false;
	}
	if (Dialogue->IsSceneActive(WinSceneId))
	{
		return true;
	}
	bWinScenePlaying = false;
	bEndHandled = true;
	LeaveAfterWin();
	return true;
}
FVector ATurnBattleManager::GetBattleOrigin() const
{
	APawn* LeaderPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (LeaderPawn != nullptr)
	{
		return LeaderPawn->GetActorLocation();
	}
	return GetActorLocation();
}
APartyMemberCharacter* ATurnBattleManager::FindMemberByRow(FName CharacterId) const
{
	for (TActorIterator<APartyMemberCharacter> It(GetWorld()); It; ++It)
	{
		APartyMemberCharacter* Member = *It;
		if (Member->StatsRowName == CharacterId)
		{
			return Member;
		}
	}
	return nullptr;
}
void ATurnBattleManager::SpawnMissingParty()
{
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}
	UUnshackledGameInstance* GameInstanceRef = Cast<UUnshackledGameInstance>(GetGameInstance());
	FVector Origin = GetBattleOrigin();
	int32 SpawnedCount = 0;
	for (int32 i = 0; i < PartySlots.Num(); i++)
	{
		FBattlePartySlot Slot = PartySlots[i];
		bool bShouldSpawn = bSpawnWholePartyForTesting;
		if (GameInstanceRef != nullptr)
		{
			if (GameInstanceRef->IsRecruited(Slot.CharacterId))
			{
				bShouldSpawn = true;
			}
		}
		if (Slot.MemberClass == nullptr)
		{
			bShouldSpawn = false;
		}
		if (bShouldSpawn)
		{
			if (FindMemberByRow(Slot.CharacterId) == nullptr)
			{
				SpawnedCount = SpawnedCount + 1;
				FVector SpawnLocation = Origin + GetPartySpawnOffset(SpawnedCount);
				FActorSpawnParameters SpawnParams;
				SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				World->SpawnActor<APartyMemberCharacter>(Slot.MemberClass, SpawnLocation, FRotator::ZeroRotator, SpawnParams);
			}
		}
	}
}
FVector ATurnBattleManager::GetPartySpawnOffset(int32 SpawnIndex) const
{
	if (SpawnIndex < PartyPositions.Num())
	{
		return PartyPositions[SpawnIndex];
	}
	return PartyStepOffset * (float)SpawnIndex;
}
void ATurnBattleManager::SpawnBossIfMissing()
{
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}
	TActorIterator<ABossCharacter> ExistingBoss(World);
	if (ExistingBoss)
	{
		return;
	}
	if (DebugBossOverride != nullptr)
	{
		FActorSpawnParameters DebugSpawnParams;
		DebugSpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		World->SpawnActor<ABossCharacter>(DebugBossOverride, GetBattleOrigin() + BossOffset, FRotator::ZeroRotator, DebugSpawnParams);
		return;
	}
	int32 Floor = 1;
	UUnshackledGameInstance* GameInstanceRef = Cast<UUnshackledGameInstance>(GetGameInstance());
	if (GameInstanceRef != nullptr)
	{
		Floor = GameInstanceRef->CurrentFloor;
	}
	for (int32 i = 0; i < BossSlots.Num(); i++)
	{
		FBattleBossSlot Slot = BossSlots[i];
		if (Slot.Floor == Floor && Slot.BossClass != nullptr)
		{
			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			World->SpawnActor<ABossCharacter>(Slot.BossClass, GetBattleOrigin() + BossOffset, FRotator::ZeroRotator, SpawnParams);
			return;
		}
	}
}
void ATurnBattleManager::FindParty()
{
	Party.Empty();
	for (TActorIterator<APartyMemberCharacter> It(GetWorld()); It; ++It)
	{
		APartyMemberCharacter* Member = *It;
		Member->CameraArm->TargetOffset = BattleCameraOffset;
		if (IsExcludedFromBattle(Member))
		{
			Member->SetActorHiddenInGame(true);
			Member->SetActorEnableCollision(false);
		}
		else
		{
			Party.Add(Member);
		}
	}
	HasActed.Init(false, Party.Num());
	IsBlocking.Init(false, Party.Num());
	BonusActionsNow.Init(0, Party.Num());
	BonusActionsNext.Init(0, Party.Num());
}
bool ATurnBattleManager::IsExcludedFromBattle(APartyMemberCharacter* Member) const
{
	if (Boss == nullptr)
	{
		return false;
	}
	if (Boss->ExcludedMemberId.IsNone())
	{
		return false;
	}
	return Member->StatsRowName == Boss->ExcludedMemberId;
}
void ATurnBattleManager::FindBoss()
{
	Boss = nullptr;
	for (TActorIterator<ABossCharacter> It(GetWorld()); It; ++It)
	{
		if (Boss == nullptr)
		{
			Boss = *It;
		}
	}
	Enemies.Empty();
	if (Boss != nullptr)
	{
		Enemies.Add(Boss);
	}
}
void ATurnBattleManager::SpawnDebugSummons()
{
	if (Boss == nullptr)
	{
		return;
	}
	for (int32 i = 0; i < DebugStartingSummons.Num(); i++)
	{
		float SummonHealth = Boss->Health->CurrentHealth * DebugSummonHealthFraction;
		SpawnSummon(DebugStartingSummons[i], SummonHealth);
	}
}
void ATurnBattleManager::BuildBossRows()
{
	BossRowNames.Empty();
	if (TelegraphTable == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("Battle: no telegraph table set"));
		return;
	}
	if (Boss == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("Battle: no boss in the level"));
		return;
	}
	FName BossKey = Boss->BossId;
	if (BossKey.IsNone())
	{
		BossKey = Boss->StatsRowName;
	}
	TArray<FName> AllNames = TelegraphTable->GetRowNames();
	for (int32 i = 0; i < AllNames.Num(); i++)
	{
		const FTelegraphRow* Row = GetRow(AllNames[i]);
		if (Row != nullptr)
		{
			if (Row->BossId == BossKey)
			{
				BossRowNames.Add(AllNames[i]);
			}
		}
	}
	FString Report = FString::Printf(TEXT("Battle: %d of %d table rows match boss '%s'"), BossRowNames.Num(), AllNames.Num(), *BossKey.ToString());
	if (BossRowNames.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s"), *Report);
	}
}
const FTelegraphRow* ATurnBattleManager::GetRow(FName RowName) const
{
	if (TelegraphTable == nullptr)
	{
		return nullptr;
	}
	return TelegraphTable->FindRow<FTelegraphRow>(RowName, TEXT("TurnBattleManager"));
}
void ATurnBattleManager::StartPlayerPhase()
{
	State = EBattleState::PlayerPhase;
	HasActed.Init(false, Party.Num());
	BonusActionsNow = BonusActionsNext;
	FreeActions = 0;
	RollRetributionOrder();
	BonusActionsNext.Init(0, Party.Num());
	if (Round > 1)
	{
		RestoreManaForNewRound();
	}
	bPhaseStartPending = true;
	ResetMenuToNextMember();
	ShowMessage(FString::Printf(TEXT("Round %d: your turn"), Round), FColor::Cyan);
}
void ATurnBattleManager::ResetMenuToNextMember()
{
	MenuStage = EBattleMenuStage::PickMember;
	MenuActionIndex = 0;
	MenuCommandIndex = 0;
	FirstEnemyPick = -1;
	bPickingItemTarget = false;
	int32 NextIndex = FindNextActingMember();
	if (NextIndex >= 0)
	{
		MenuMemberIndex = NextIndex;
	}
}
void ATurnBattleManager::MoveMemberSelection(int32 Step)
{
	int32 Count = Party.Num();
	if (Count == 0)
	{
		return;
	}
	int32 Candidate = MenuMemberIndex;
	for (int32 i = 0; i < Count; i++)
	{
		Candidate = Candidate + Step;
		if (Candidate < 0)
		{
			Candidate = Count - 1;
		}
		if (Candidate >= Count)
		{
			Candidate = 0;
		}
		if (CanMemberAct(Candidate))
		{
			MenuMemberIndex = Candidate;
			return;
		}
	}
}
void ATurnBattleManager::MenuStep(int32 Horizontal, int32 Vertical)
{
	if (State != EBattleState::PlayerPhase)
	{
		return;
	}
	if (MenuStage == EBattleMenuStage::PickMember)
	{
		if (Horizontal != 0)
		{
			MoveMemberSelection(Horizontal);
		}
		return;
	}
	if (MenuStage == EBattleMenuStage::PickTarget)
	{
		if (Horizontal != 0)
		{
			MoveTargetSelection(Horizontal);
		}
		return;
	}
	if (MenuStage == EBattleMenuStage::PickEnemy)
	{
		if (Horizontal != 0)
		{
			MoveEnemySelection(Horizontal);
		}
		return;
	}
	if (MenuStage == EBattleMenuStage::PickCommand)
	{
		if (Vertical != 0)
		{
			int32 CommandCount = GetMenuCommandCount();
			MenuCommandIndex = MenuCommandIndex - Vertical;
			if (MenuCommandIndex < 0)
			{
				MenuCommandIndex = CommandCount - 1;
			}
			if (MenuCommandIndex >= CommandCount)
			{
				MenuCommandIndex = 0;
			}
		}
		return;
	}
	if (MenuStage == EBattleMenuStage::PickItem)
	{
		if (Vertical != 0)
		{
			int32 ItemCount = ItemEntries.Num();
			if (ItemCount > 0)
			{
				MenuItemIndex = MenuItemIndex - Vertical;
				if (MenuItemIndex < 0)
				{
					MenuItemIndex = ItemCount - 1;
				}
				if (MenuItemIndex >= ItemCount)
				{
					MenuItemIndex = 0;
				}
			}
		}
		return;
	}
	if (Vertical != 0)
	{
		int32 Count = GetMenuActionCount();
		MenuActionIndex = MenuActionIndex - Vertical;
		if (MenuActionIndex < 0)
		{
			MenuActionIndex = Count - 1;
		}
		if (MenuActionIndex >= Count)
		{
			MenuActionIndex = 0;
		}
	}
}
void ATurnBattleManager::MenuConfirm()
{
	if (bIntroPlaying)
	{
		return;
	}
	if (State == EBattleState::Won)
	{
		if (bWaitingForContinue)
		{
			if (!bEndHandled)
			{
				bEndHandled = true;
				bWaitingForContinue = false;
				LeaveAfterWin();
			}
		}
		return;
	}
	if (State != EBattleState::PlayerPhase)
	{
		return;
	}
	if (MenuStage == EBattleMenuStage::PickMember)
	{
		if (CanMemberAct(MenuMemberIndex))
		{
			BuildMenuEntries(MenuMemberIndex);
			MenuStage = EBattleMenuStage::PickCommand;
			MenuCommandIndex = 0;
			MenuActionIndex = 0;
		}
		return;
	}
	if (MenuStage == EBattleMenuStage::PickCommand)
	{
		ConfirmCommand();
		return;
	}
	if (MenuStage == EBattleMenuStage::PickItem)
	{
		ConfirmItemChoice();
		return;
	}
	if (MenuStage == EBattleMenuStage::PickAction)
	{
		ChooseEntry(GetMenuEntry(MenuActionIndex));
		return;
	}
	FName EntryName = ChosenEntry;
	int32 TargetIndex = MenuMemberIndex;
	SecondTargetIndex = -1;
	if (MenuStage == EBattleMenuStage::PickEnemy)
	{
		if (NeedsTwoEnemyTargets(EntryName))
		{
			if (FirstEnemyPick < 0)
			{
				FirstEnemyPick = MenuEnemyIndex;
				ShowMessage(TEXT("Choose the second target"), FColor::Cyan);
				return;
			}
			TargetIndex = FirstEnemyPick;
			SecondTargetIndex = MenuEnemyIndex;
		}
		else
		{
			TargetIndex = MenuEnemyIndex;
			SecondTargetIndex = MenuEnemyIndex;
		}
	}
	if (MenuStage == EBattleMenuStage::PickTarget)
	{
		TargetIndex = MenuTargetIndex;
		if (!CanTargetMember(TargetIndex))
		{
			ShowMessage(TEXT("Choose someone else"), FColor::Orange);
			return;
		}
	}
	bool bActed = TryPlayerMove(MenuMemberIndex, EntryName, TargetIndex);
	if (bActed)
	{
		ResetMenuToNextMember();
	}
}
void ATurnBattleManager::ConfirmCommand()
{
	if (!IsCommandUsable(MenuCommandIndex))
	{
		if (MenuCommandIndex == 1)
		{
			ShowMessage(TEXT("No moves available yet"), FColor::Orange);
		}
		else
		{
			ShowMessage(TEXT("Cannot use that right now"), FColor::Orange);
		}
		return;
	}
	if (MenuCommandIndex == 1)
	{
		MenuStage = EBattleMenuStage::PickAction;
		return;
	}
	ChooseEntry(GetCommandEntry(MenuCommandIndex));
}
void ATurnBattleManager::ChooseEntry(FName EntryName)
{
	if (!IsEntryUsable(MenuMemberIndex, EntryName))
	{
		ShowMessage(TEXT("Cannot use that right now"), FColor::Orange);
		return;
	}
	ChosenEntry = EntryName;
	ReturnStage = MenuStage;
	SecondTargetIndex = -1;
	if (IsItemEntry(EntryName))
	{
		StartItemPick();
		return;
	}
	if (NeedsAllyTarget(EntryName))
	{
		StartTargetPick();
		return;
	}
	int32 TargetIndex = MenuMemberIndex;
	if (NeedsEnemyTarget(EntryName))
	{
		if (CountLivingEnemies() > 1)
		{
			StartEnemyPick();
			return;
		}
		TargetIndex = FindFirstLivingEnemy();
		SecondTargetIndex = TargetIndex;
	}
	bool bActed = TryPlayerMove(MenuMemberIndex, EntryName, TargetIndex);
	if (bActed)
	{
		ResetMenuToNextMember();
	}
}
int32 ATurnBattleManager::GetMenuCommandIndex() const
{
	return MenuCommandIndex;
}
int32 ATurnBattleManager::GetMenuCommandCount() const
{
	return 4;
}
FString ATurnBattleManager::GetCommandLabel(int32 Index) const
{
	if (Index == 0)
	{
		return TEXT("Attack");
	}
	if (Index == 1)
	{
		return TEXT("Moves");
	}
	if (Index == 2)
	{
		return TEXT("Items");
	}
	return TEXT("Block");
}
FName ATurnBattleManager::GetCommandEntry(int32 Index) const
{
	if (Index == 0)
	{
		return AttackEntry;
	}
	if (Index == 1)
	{
		return NAME_None;
	}
	if (Index == 2)
	{
		return FName(TEXT("Item"));
	}
	return FName(TEXT("Block"));
}
bool ATurnBattleManager::IsCommandUsable(int32 Index) const
{
	if (Index == 0)
	{
		if (AttackEntry.IsNone())
		{
			return false;
		}
		return IsEntryUsable(MenuMemberIndex, AttackEntry);
	}
	if (Index == 1)
	{
		return MenuEntries.Num() > 0;
	}
	return IsEntryUsable(MenuMemberIndex, GetCommandEntry(Index));
}
FName ATurnBattleManager::GetChosenEntry() const
{
	return ChosenEntry;
}
EBattleMenuStage ATurnBattleManager::GetReturnStage() const
{
	return ReturnStage;
}
FName ATurnBattleManager::GetMenuItemId(int32 Index) const
{
	if (Index < 0)
	{
		return NAME_None;
	}
	if (Index >= ItemEntries.Num())
	{
		return NAME_None;
	}
	return ItemEntries[Index];
}
void ATurnBattleManager::MenuBack()
{
	if (State != EBattleState::PlayerPhase)
	{
		return;
	}
	if (MenuStage == EBattleMenuStage::PickEnemy)
	{
		if (FirstEnemyPick >= 0)
		{
			MenuEnemyIndex = FirstEnemyPick;
			FirstEnemyPick = -1;
			return;
		}
		MenuStage = ReturnStage;
		return;
	}
	if (MenuStage == EBattleMenuStage::PickTarget)
	{
		if (bPickingItemTarget)
		{
			bPickingItemTarget = false;
			MenuStage = EBattleMenuStage::PickItem;
		}
		else
		{
			MenuStage = ReturnStage;
		}
		return;
	}
	if (MenuStage == EBattleMenuStage::PickItem)
	{
		MenuStage = EBattleMenuStage::PickCommand;
		return;
	}
	if (MenuStage == EBattleMenuStage::PickAction)
	{
		MenuStage = EBattleMenuStage::PickCommand;
		return;
	}
	if (MenuStage == EBattleMenuStage::PickCommand)
	{
		MenuStage = EBattleMenuStage::PickMember;
	}
}
EBattleMenuStage ATurnBattleManager::GetMenuStage() const
{
	return MenuStage;
}
int32 ATurnBattleManager::GetMenuMemberIndex() const
{
	return MenuMemberIndex;
}
int32 ATurnBattleManager::GetMenuActionIndex() const
{
	return MenuActionIndex;
}
int32 ATurnBattleManager::GetMenuActionCount() const
{
	return MenuEntries.Num();
}
FName ATurnBattleManager::GetMenuEntry(int32 Index) const
{
	if (Index < 0)
	{
		return NAME_None;
	}
	if (Index >= MenuEntries.Num())
	{
		return NAME_None;
	}
	return MenuEntries[Index];
}
int32 ATurnBattleManager::GetMenuTargetIndex() const
{
	return MenuTargetIndex;
}
bool ATurnBattleManager::IsBlockEntry(FName EntryName) const
{
	return EntryName == FName(TEXT("Block"));
}
bool ATurnBattleManager::IsItemEntry(FName EntryName) const
{
	return EntryName == FName(TEXT("Item"));
}
const FBattleMoveRow* ATurnBattleManager::GetMove(FName MoveId) const
{
	if (MoveTable == nullptr)
	{
		return nullptr;
	}
	if (MoveId.IsNone())
	{
		return nullptr;
	}
	return MoveTable->FindRow<FBattleMoveRow>(MoveId, TEXT("TurnBattleManager"), false);
}
float ATurnBattleManager::GetMoveManaCost(const FBattleMoveRow* Move) const
{
	if (Move == nullptr)
	{
		return 0.0f;
	}
	UUnshackledGameInstance* GameInstanceRef = Cast<UUnshackledGameInstance>(GetGameInstance());
	if (GameInstanceRef == nullptr)
	{
		return Move->ManaCost;
	}
	float CostScale = GameInstanceRef->GetPartyManaCostScale() * (1.0f - GameInstanceRef->GetCooldownReduction());
	return Move->ManaCost * CostScale;
}
const FBossMoveRow* ATurnBattleManager::GetBossMove(FName MoveId) const
{
	if (BossMoveTable == nullptr)
	{
		return nullptr;
	}
	if (MoveId.IsNone())
	{
		return nullptr;
	}
	return BossMoveTable->FindRow<FBossMoveRow>(MoveId, TEXT("TurnBattleManager"), false);
}
int32 ATurnBattleManager::GetBattleFloor() const
{
	UUnshackledGameInstance* GameInstanceRef = Cast<UUnshackledGameInstance>(GetGameInstance());
	if (GameInstanceRef == nullptr)
	{
		return 1;
	}
	return GameInstanceRef->CurrentFloor;
}
bool ATurnBattleManager::IsMoveUnlocked(const FBattleMoveRow* Move) const
{
	if (Move == nullptr)
	{
		return false;
	}
	if (bUnlockAllMovesForTesting)
	{
		return true;
	}
	return GetBattleFloor() >= Move->UnlockFloor;
}
void ATurnBattleManager::BuildMenuEntries(int32 MemberIndex)
{
	MenuEntries.Empty();
	AttackEntry = NAME_None;
	APartyMemberCharacter* Member = GetPartyMember(MemberIndex);
	if (Member == nullptr)
	{
		return;
	}
	if (MoveTable == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("Battle: no move table set"));
	}
	else
	{
		TArray<FName> AllNames = MoveTable->GetRowNames();
		for (int32 i = 0; i < AllNames.Num(); i++)
		{
			const FBattleMoveRow* Move = GetMove(AllNames[i]);
			if (Move != nullptr)
			{
				if (Move->MemberId == Member->StatsRowName)
				{
					bool bIsAttack = false;
					if (Move->Category == EBattleAction::Attack)
					{
						if (AttackEntry.IsNone())
						{
							bIsAttack = true;
						}
					}
					if (bIsAttack)
					{
						AttackEntry = AllNames[i];
					}
					else
					{
						MenuEntries.Add(AllNames[i]);
					}
				}
			}
		}
	}
}
FString ATurnBattleManager::GetEntryLabel(FName EntryName) const
{
	if (IsBlockEntry(EntryName))
	{
		return TEXT("Block");
	}
	if (IsItemEntry(EntryName))
	{
		return TEXT("Item");
	}
	const FBattleMoveRow* Move = GetMove(EntryName);
	if (Move == nullptr)
	{
		return EntryName.ToString();
	}
	FString Label = Move->DisplayName.ToString();
	float ManaCost = GetMoveManaCost(Move);
	if (ManaCost > 0.0f)
	{
		Label = Label + FString::Printf(TEXT(" (%d MP)"), FMath::RoundToInt(ManaCost));
	}
	return Label;
}
FString ATurnBattleManager::GetEntryDescription(FName EntryName) const
{
	if (IsBlockEntry(EntryName))
	{
		return TEXT("Take less damage until this member acts again");
	}
	if (IsItemEntry(EntryName))
	{
		if (HasUsableItems())
		{
			return TEXT("Use an item (uses this member's action)");
		}
		return TEXT("No usable items");
	}
	const FBattleMoveRow* Move = GetMove(EntryName);
	if (Move == nullptr)
	{
		return FString();
	}
	if (!IsMoveUnlocked(Move))
	{
		return FString::Printf(TEXT("Unlocks on Floor %d"), Move->UnlockFloor);
	}
	if (IsEntryLockedByEnemy(MenuMemberIndex, EntryName))
	{
		return TEXT("Caged: this move is locked this round");
	}
	return Move->Description.ToString();
}
bool ATurnBattleManager::IsEntryUsable(int32 MemberIndex, FName EntryName) const
{
	if (MemberIndex < 0 || MemberIndex >= Party.Num())
	{
		return false;
	}
	if (IsBlockEntry(EntryName))
	{
		return true;
	}
	if (IsItemEntry(EntryName))
	{
		return HasUsableItems();
	}
	const FBattleMoveRow* Move = GetMove(EntryName);
	if (Move == nullptr)
	{
		return false;
	}
	if (!IsMoveUnlocked(Move))
	{
		return false;
	}
	if (IsEntryLockedByEnemy(MemberIndex, EntryName))
	{
		return false;
	}
	APartyMemberCharacter* Member = Party[MemberIndex];
	if (!Member->CanUseBattleMove(EntryName))
	{
		return false;
	}
	return Member->Stats->CurrentMana >= GetMoveManaCost(Move);
}
bool ATurnBattleManager::NeedsAllyTarget(FName EntryName) const
{
	const FBattleMoveRow* Move = GetMove(EntryName);
	if (Move == nullptr)
	{
		return false;
	}
	return Move->TargetKind == EBattleTargetKind::Ally;
}
EBattleAction ATurnBattleManager::GetEntryCategory(FName EntryName) const
{
	if (IsBlockEntry(EntryName))
	{
		return EBattleAction::Block;
	}
	if (IsItemEntry(EntryName))
	{
		return EBattleAction::Item;
	}
	const FBattleMoveRow* Move = GetMove(EntryName);
	if (Move == nullptr)
	{
		return EBattleAction::None;
	}
	return Move->Category;
}
bool ATurnBattleManager::NeedsEnemyTarget(FName EntryName) const
{
	const FBattleMoveRow* Move = GetMove(EntryName);
	if (Move == nullptr)
	{
		return false;
	}
	if (Move->TargetKind == EBattleTargetKind::Enemy)
	{
		return true;
	}
	if (Move->TargetKind == EBattleTargetKind::TwoEnemies)
	{
		return true;
	}
	return false;
}
bool ATurnBattleManager::NeedsTwoEnemyTargets(FName EntryName) const
{
	const FBattleMoveRow* Move = GetMove(EntryName);
	if (Move == nullptr)
	{
		return false;
	}
	return Move->TargetKind == EBattleTargetKind::TwoEnemies;
}
void ATurnBattleManager::StartEnemyPick()
{
	MenuStage = EBattleMenuStage::PickEnemy;
	FirstEnemyPick = -1;
	MenuEnemyIndex = FindFirstLivingEnemy();
}
void ATurnBattleManager::MoveEnemySelection(int32 Step)
{
	int32 Count = Enemies.Num();
	if (Count == 0)
	{
		return;
	}
	int32 Candidate = MenuEnemyIndex;
	for (int32 i = 0; i < Count; i++)
	{
		Candidate = Candidate + Step;
		if (Candidate < 0)
		{
			Candidate = Count - 1;
		}
		if (Candidate >= Count)
		{
			Candidate = 0;
		}
		if (IsEnemyAlive(Candidate))
		{
			MenuEnemyIndex = Candidate;
			return;
		}
	}
}
void ATurnBattleManager::StartTargetPick()
{
	MenuStage = EBattleMenuStage::PickTarget;
	bPickingItemTarget = false;
	MenuTargetIndex = MenuMemberIndex;
}
void ATurnBattleManager::MoveTargetSelection(int32 Step)
{
	int32 Count = Party.Num();
	if (Count == 0)
	{
		return;
	}
	int32 Candidate = MenuTargetIndex;
	for (int32 i = 0; i < Count; i++)
	{
		Candidate = Candidate + Step;
		if (Candidate < 0)
		{
			Candidate = Count - 1;
		}
		if (Candidate >= Count)
		{
			Candidate = 0;
		}
		if (CanTargetMember(Candidate))
		{
			MenuTargetIndex = Candidate;
			return;
		}
	}
}
int32 ATurnBattleManager::FindPartyIndex(APartyMemberCharacter* Member) const
{
	for (int32 i = 0; i < Party.Num(); i++)
	{
		if (Party[i] == Member)
		{
			return i;
		}
	}
	return -1;
}
void ATurnBattleManager::HoldPartyInPlace()
{
	for (int32 i = 0; i < Party.Num(); i++)
	{
		if (Party[i]->IsFollowing())
		{
			Party[i]->SetFollowing(false);
		}
	}
}
void ATurnBattleManager::StopRealTimeManaRegen()
{
	for (int32 i = 0; i < Party.Num(); i++)
	{
		Party[i]->ManaRegenPerSecond = 0.0f;
	}
}
void ATurnBattleManager::RestoreManaForNewRound()
{
	float RegenScale = 1.0f;
	UUnshackledGameInstance* GameInstanceRef = GetUnshackledGameInstance();
	if (GameInstanceRef != nullptr)
	{
		RegenScale = 1.0f + GameInstanceRef->GetManaRegenBonus();
	}
	for (int32 i = 0; i < Party.Num(); i++)
	{
		if (!Party[i]->Health->IsDead())
		{
			float MaxMana = Party[i]->Stats->GetFinal(ECharacterStat::MaxMana);
			Party[i]->Stats->RestoreMana(MaxMana * ManaRestoreFraction * RegenScale);
		}
	}
}
void ATurnBattleManager::TickPoisonOn(AUnshackledCharacterBase* Target, FString TargetName)
{
	if (Target == nullptr)
	{
		return;
	}
	if (Target->Health->IsDead())
	{
		return;
	}
	float PoisonFraction = Target->Stats->GetFinal(ECharacterStat::Poison);
	if (PoisonFraction <= 0.0f)
	{
		return;
	}
	float PoisonDamage = Target->Health->MaxHealth * PoisonFraction;
	float DamageDealt = Target->ApplyHit(PoisonDamage, true, nullptr);
	ShowMessage(FString::Printf(TEXT("%s takes %d poison damage"), *TargetName, FMath::RoundToInt(DamageDealt)), FColor::Purple);
}
void ATurnBattleManager::TickPoison()
{
	for (int32 i = 0; i < Party.Num(); i++)
	{
		if (Party[i] != nullptr)
		{
			TickPoisonOn(Party[i], Party[i]->DisplayName);
		}
	}
	for (int32 i = 0; i < Enemies.Num(); i++)
	{
		TickPoisonOn(Enemies[i], GetEnemyName(i));
	}
}
void ATurnBattleManager::NotifyPlayerPhaseStart()
{
	TickPoison();
	RunArtifactPulses();
	for (int32 i = 0; i < Party.Num(); i++)
	{
		if (Party[i] != nullptr)
		{
			Party[i]->OnBattlePlayerPhaseStart(this);
		}
	}
	for (int32 i = 0; i < Enemies.Num(); i++)
	{
		ABattleEnemyCharacter* Enemy = Cast<ABattleEnemyCharacter>(Enemies[i]);
		if (Enemy != nullptr)
		{
			if (!Enemy->Health->IsDead())
			{
				Enemy->OnBattleRoundStart(this);
			}
		}
	}
}
void ATurnBattleManager::FlushPhaseStart()
{
	if (bIntroPlaying)
	{
		return;
	}
	if (!bPhaseStartPending)
	{
		return;
	}
	bPhaseStartPending = false;
	NotifyPlayerPhaseStart();
	CheckForEnd();
}
void ATurnBattleManager::NotifyPlayerPhaseEnd()
{
	for (int32 i = 0; i < Party.Num(); i++)
	{
		if (Party[i] != nullptr)
		{
			Party[i]->OnBattlePlayerPhaseEnd(this);
		}
	}
}
void ATurnBattleManager::GrantExtraActionNextRound(APartyMemberCharacter* Member)
{
	int32 MemberIndex = FindPartyIndex(Member);
	if (MemberIndex < 0)
	{
		return;
	}
	if (MemberIndex >= BonusActionsNext.Num())
	{
		return;
	}
	BonusActionsNext[MemberIndex] = BonusActionsNext[MemberIndex] + 1;
}
void ATurnBattleManager::SkipBossTurns(int32 Count)
{
	if (Count <= 0)
	{
		return;
	}
	BossTurnsToSkip = BossTurnsToSkip + Count;
}
void ATurnBattleManager::NegateBossTurns(int32 Count)
{
	if (Count <= 0)
	{
		return;
	}
	NegatedBossTurnsLeft = NegatedBossTurnsLeft + Count;
}
void ATurnBattleManager::AddBossTurns(int32 Count)
{
	if (Count <= 0)
	{
		return;
	}
	BossTurnsLeft = BossTurnsLeft + Count;
}
int32 ATurnBattleManager::GetNegatedBossTurnsLeft() const
{
	return NegatedBossTurnsLeft;
}
void ATurnBattleManager::NotifyEnemyTurn(int32 EnemyIndex)
{
	for (int32 i = 0; i < Party.Num(); i++)
	{
		if (Party[i] != nullptr)
		{
			Party[i]->OnBattleEnemyTurn(this, EnemyIndex);
		}
	}
}
void ATurnBattleManager::UseBonusActionIfAny(int32 MemberIndex)
{
	if (MemberIndex < 0 || MemberIndex >= BonusActionsNow.Num())
	{
		return;
	}
	if (BonusActionsNow[MemberIndex] <= 0)
	{
		return;
	}
	if (Party[MemberIndex]->Health->IsDead())
	{
		return;
	}
	BonusActionsNow[MemberIndex] = BonusActionsNow[MemberIndex] - 1;
	HasActed[MemberIndex] = false;
	ShowMessage(FString::Printf(TEXT("%s can act again"), *Party[MemberIndex]->DisplayName), FColor::Yellow);
}
void ATurnBattleManager::StartBossPhase()
{
	NotifyPlayerPhaseEnd();
	State = EBattleState::BossPhase;
	NotifyEnemiesBossPhaseStart();
	CheckForEnd();
	if (State != EBattleState::BossPhase)
	{
		return;
	}
	int32 Turns = CountLivingMembers();
	if (Boss != nullptr)
	{
		float HealthFraction = Boss->Health->CurrentHealth / Boss->Health->MaxHealth;
		if (HealthFraction <= ExtraTurnHealthFraction)
		{
			Turns = Turns + 1;
		}
		Turns = Boss->GetBossTurnCount(this, Turns);
	}
	if (BossTurnsToSkip > 0)
	{
		ShowMessage(FString::Printf(TEXT("The boss is dazed and loses %d turn(s)"), BossTurnsToSkip), FColor::Green);
		Turns = Turns - BossTurnsToSkip;
		if (Turns < 0)
		{
			Turns = 0;
		}
		BossTurnsToSkip = 0;
	}
	BossTurnsLeft = Turns;
	BossTurnTimer = BossTurnDelay;
	BuildSummonTurnQueue();
	if (SummonTurnQueue.Num() > 0)
	{
		ShowMessage(FString::Printf(TEXT("Boss phase: %d boss turns, %d summon turns"), Turns, SummonTurnQueue.Num()), FColor::Orange);
	}
	else
	{
		ShowMessage(FString::Printf(TEXT("Boss phase: %d turns"), Turns), FColor::Orange);
	}
}
void ATurnBattleManager::BuildSummonTurnQueue()
{
	SummonTurnQueue.Empty();
	for (int32 i = 0; i < Enemies.Num(); i++)
	{
		if (Enemies[i] != Boss)
		{
			if (IsEnemyAlive(i))
			{
				SummonTurnQueue.Add(i);
			}
		}
	}
}
int32 ATurnBattleManager::TakeNextSummonTurn()
{
	while (SummonTurnQueue.Num() > 0)
	{
		int32 EnemyIndex = SummonTurnQueue[0];
		SummonTurnQueue.RemoveAt(0);
		if (IsEnemyAlive(EnemyIndex))
		{
			return EnemyIndex;
		}
	}
	return -1;
}
void ATurnBattleManager::DoSummonTurn(int32 EnemyIndex)
{
	ABattleSummonCharacter* Summon = Cast<ABattleSummonCharacter>(GetEnemy(EnemyIndex));
	if (Summon == nullptr)
	{
		return;
	}
	NotifyEnemyTurn(EnemyIndex);
	CheckForEnd();
	if (State != EBattleState::BossPhase)
	{
		return;
	}
	if (Summon->Health->IsDead())
	{
		return;
	}
	Summon->TakeBattleTurn(this);
	CheckForEnd();
}
void ATurnBattleManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	StopRealTimeManaRegen();
	HoldPartyInPlace();
	UpdateIntroScene();
	if (bIntroPlaying)
	{
		return;
	}
	CheckDebugKeys();
	if (State == EBattleState::PlayerPhase)
	{
		FlushPhaseStart();
	}
	if (State == EBattleState::BossPhase)
	{
		TickBossPhase(DeltaTime);
	}
	if (State == EBattleState::Won || State == EBattleState::Lost)
	{
		TickEnd(DeltaTime);
	}
}
void ATurnBattleManager::TickEnd(float DeltaTime)
{
	if (bEndHandled)
	{
		return;
	}
	EndTimer = EndTimer + DeltaTime;
	if (State == EBattleState::Won)
	{
		if (EndTimer >= GetWinDelay())
		{
			if (UpdateWinScene())
			{
				return;
			}
			bWaitingForContinue = true;
			AUnshackledHUD* Hud = AUnshackledHUD::FindPlayerHUD(this);
			if (Hud != nullptr)
			{
				Hud->ShowPrompt(TEXT("Press Space to continue"), FLinearColor(0.4f, 1.0f, 0.5f, 1.0f));
			}
		}
		return;
	}
	if (EndTimer < EndDelay)
	{
		return;
	}
	bEndHandled = true;
	LeaveAfterLoss();
}
void ATurnBattleManager::CheckDebugKeys()
{
	if (!bDebugLoseKey)
	{
		return;
	}
	if (State == EBattleState::Won || State == EBattleState::Lost)
	{
		return;
	}
	APlayerController* Controller = UGameplayStatics::GetPlayerController(this, 0);
	if (Controller == nullptr)
	{
		return;
	}
	if (Controller->WasInputKeyJustPressed(EKeys::L))
	{
		State = EBattleState::Lost;
		ShowBanner(TEXT("Game Over"), FLinearColor::Red);
	}
}
void ATurnBattleManager::ReviveFallenMembers()
{
	for (int32 i = 0; i < Party.Num(); i++)
	{
		if (Party[i]->Health->IsDead())
		{
			Party[i]->ReviveCharacter();
		}
	}
}
void ATurnBattleManager::LeaveAfterWin()
{
	UUnshackledGameInstance* GameInstanceRef = Cast<UUnshackledGameInstance>(GetGameInstance());
	if (GameInstanceRef == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("Battle: set Game Instance Class in Project Settings"));
		return;
	}
	ReviveFallenMembers();
	if (GameInstanceRef->IsLastFloor())
	{
		if (!PlayEndingScene(GameInstanceRef))
		{
			ShowBanner(TEXT("Finish"), FLinearColor(1.0f, 0.85f, 0.2f, 1.0f));
		}
		return;
	}
	GameInstanceRef->AdvanceFloor();
	FName NextLevelName = OverworldLevelName;
	if (GameInstanceRef->IsLastFloor())
	{
		NextLevelName = GameInstanceRef->FinalLevelName;
	}
	GameInstanceRef->ReachCheckpoint(NextLevelName);
	UGameplayStatics::OpenLevel(this, NextLevelName);
}
bool ATurnBattleManager::PlayEndingScene(UUnshackledGameInstance* GameInstanceRef)
{
	UDialogueComponent* Dialogue = FindDialogue();
	if (Dialogue == nullptr)
	{
		return false;
	}
	return Dialogue->PlaySceneThenOpenLevel(GameInstanceRef->EndingSceneId, GameInstanceRef->TitleLevelName);
}
void ATurnBattleManager::LeaveAfterLoss()
{
	UUnshackledGameInstance* GameInstanceRef = GetUnshackledGameInstance();
	if (GameInstanceRef != nullptr)
	{
		GameInstanceRef->RestoreFloorStartInventory();
	}
	FString CurrentLevelName = UGameplayStatics::GetCurrentLevelName(this, true);
	UGameplayStatics::OpenLevel(this, FName(*CurrentLevelName));
}
void ATurnBattleManager::TickBossPhase(float DeltaTime)
{
	BossTurnTimer = BossTurnTimer - DeltaTime;
	if (BossTurnTimer > 0.0f)
	{
		return;
	}
	if (BossTurnsLeft > 0)
	{
		DoBossTurn();
		BossTurnsLeft = BossTurnsLeft - 1;
		BossTurnTimer = BossTurnDelay;
		return;
	}
	int32 SummonIndex = TakeNextSummonTurn();
	if (SummonIndex >= 0)
	{
		DoSummonTurn(SummonIndex);
		BossTurnTimer = BossTurnDelay;
		return;
	}
	EndRound();
	CheckForEnd();
	if (State != EBattleState::BossPhase)
	{
		return;
	}
	Round = Round + 1;
	StartPlayerPhase();
}
void ATurnBattleManager::EndRound()
{
	for (int32 i = 0; i < Party.Num(); i++)
	{
		if (Party[i] != nullptr)
		{
			Party[i]->OnBattleRoundEnd(this);
		}
	}
	for (int32 i = 0; i < Party.Num(); i++)
	{
		if (Party[i] != nullptr)
		{
			Party[i]->Stats->CountDownTurns();
			Party[i]->CountDownItemShieldRound();
		}
	}
	for (int32 i = 0; i < Enemies.Num(); i++)
	{
		if (Enemies[i] != nullptr)
		{
			Enemies[i]->Stats->CountDownTurns();
		}
	}
}
void ATurnBattleManager::DoBossTurn()
{
	if (NegatedBossTurnsLeft > 0)
	{
		NegatedBossTurnsLeft = NegatedBossTurnsLeft - 1;
		ShowMessage(FString::Printf(TEXT("The boss is frozen in time (%d left)"), NegatedBossTurnsLeft), FColor::Cyan);
		return;
	}
	NotifyEnemyTurn(0);
	CheckForEnd();
	if (State != EBattleState::BossPhase)
	{
		return;
	}
	if (Boss != nullptr)
	{
		if (Boss->TakeTurnFromMoveTable(this))
		{
			CheckForEnd();
			return;
		}
	}
	if (BossRowNames.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("Battle: boss has no telegraphs to set up"));
		return;
	}
	int32 RowIndex = FMath::RandRange(0, BossRowNames.Num() - 1);
	FName ChosenName = BossRowNames[RowIndex];
	const FTelegraphRow* Row = GetRow(ChosenName);
	if (Row == nullptr)
	{
		return;
	}
	FPendingTelegraph NewTelegraph;
	NewTelegraph.RowName = ChosenName;
	NewTelegraph.ActionsLeft = Row->CountdownActions;
	NewTelegraph.TargetIndex = PickTargetIndex(Row->TargetMode);
	Pending.Add(NewTelegraph);
	ShowMessage(FString::Printf(TEXT("Boss sets up %s"), *Row->DisplayName.ToString()), FColor::Orange);
}
bool ATurnBattleManager::TryPlayerMove(int32 MemberIndex, FName EntryName, int32 TargetIndex)
{
	if (State != EBattleState::PlayerPhase)
	{
		return false;
	}
	FlushPhaseStart();
	if (State != EBattleState::PlayerPhase)
	{
		return false;
	}
	if (!CanMemberAct(MemberIndex))
	{
		return false;
	}
	if (!IsEntryUsable(MemberIndex, EntryName))
	{
		ShowMessage(TEXT("Cannot use that right now"), FColor::Orange);
		return false;
	}
	APartyMemberCharacter* Member = Party[MemberIndex];
	const FBattleMoveRow* Move = nullptr;
	bool bMoveFails = false;
	bool bIsItem = IsItemEntry(EntryName);
	if (bIsItem)
	{
		if (!CanUsePendingItem(TargetIndex))
		{
			ShowMessage(TEXT("That item cannot be used right now"), FColor::Orange);
			return false;
		}
		bMoveFails = DoesMoveFail(MemberIndex, EntryName, EBattleAction::Item);
	}
	else if (!IsBlockEntry(EntryName))
	{
		Move = GetMove(EntryName);
		if (Move == nullptr)
		{
			return false;
		}
		bMoveFails = DoesMoveFail(MemberIndex, EntryName, Move->Category);
		if (!bMoveFails)
		{
			float ManaCost = GetMoveManaCost(Move);
			if (ManaCost > 0.0f)
			{
				if (!Member->Stats->SpendMana(ManaCost))
				{
					ShowMessage(TEXT("Not enough mana"), FColor::Orange);
					return false;
				}
			}
		}
	}
	bool bUsingFreeAction = HasActed[MemberIndex];
	HasActed[MemberIndex] = true;
	if (bUsingFreeAction)
	{
		FreeActions = FreeActions - 1;
	}
	IsBlocking[MemberIndex] = false;
	EBattleAction Category = GetEntryCategory(EntryName);
	int32 CounterIndex = -1;
	if (!bMoveFails)
	{
		CounterIndex = FindCounterIndex(Member, Category);
	}
	if (CounterIndex >= 0)
	{
		FPendingTelegraph Countered = Pending[CounterIndex];
		RemovePending(CounterIndex);
		ShowMessage(TEXT("Counter!"), FColor::Green);
		ResolveTelegraph(Countered, true);
	}
	Member->OnBattleActionChosen(this, EntryName);
	NotifyEnemiesBeforeAction(MemberIndex, EntryName);
	if (Member->Health->IsDead())
	{
		ShowMessage(FString::Printf(TEXT("%s falls before acting"), *Member->DisplayName), FColor::Orange);
	}
	else if (bIsItem)
	{
		if (bMoveFails)
		{
			ShowMessage(FString::Printf(TEXT("%s fumbles the item (it is kept)"), *Member->DisplayName), FColor::Orange);
		}
		else
		{
			UseChosenItem(MemberIndex, TargetIndex);
		}
	}
	else if (Move == nullptr)
	{
		IsBlocking[MemberIndex] = true;
		ShowMessage(FString::Printf(TEXT("%s blocks"), *Member->DisplayName), FColor::Cyan);
	}
	else if (bMoveFails)
	{
		ShowMoveMessage(FString::Printf(TEXT("%s's %s fails"), *Member->DisplayName, *Move->DisplayName.ToString()), FColor::Orange, EntryName, false);
	}
	else
	{
		ShowMoveMessage(FString::Printf(TEXT("%s uses %s"), *Member->DisplayName, *Move->DisplayName.ToString()), FColor::Cyan, EntryName, false);
		Member->UseBattleMove(this, EntryName, Move, TargetIndex);
	}
	NotifyEnemiesAfterAction(MemberIndex, EntryName);
	if (!Member->Health->IsDead())
	{
		AdvanceRetribution(MemberIndex);
	}
	UseBonusActionIfAny(MemberIndex);
	CheckForEnd();
	if (State == EBattleState::Won)
	{
		return true;
	}
	AdvanceTelegraphs();
	CheckForEnd();
	if (State == EBattleState::PlayerPhase)
	{
		if (AllLivingMembersActed())
		{
			StartBossPhase();
		}
	}
	return true;
}
void ATurnBattleManager::AdvanceTelegraphs()
{
	TArray<FPendingTelegraph> StillWaiting;
	TArray<FPendingTelegraph> ToResolve;
	for (int32 i = 0; i < Pending.Num(); i++)
	{
		FPendingTelegraph Item = Pending[i];
		Item.ActionsLeft = Item.ActionsLeft - 1;
		if (Item.ActionsLeft <= 0)
		{
			ToResolve.Add(Item);
		}
		else
		{
			StillWaiting.Add(Item);
		}
	}
	Pending = StillWaiting;
	for (int32 i = 0; i < ToResolve.Num(); i++)
	{
		ResolveTelegraph(ToResolve[i], false);
	}
}
void ATurnBattleManager::ResolveTelegraph(FPendingTelegraph Telegraph, bool bCountered)
{
	const FTelegraphRow* Row = GetRow(Telegraph.RowName);
	if (Row == nullptr)
	{
		return;
	}
	float Multiplier = 1.0f;
	if (bCountered)
	{
		Multiplier = Row->CounterMultiplier;
	}
	ShowMessage(FString::Printf(TEXT("%s lands"), *Row->DisplayName.ToString()), FColor::Red);
	if (Row->TargetMode == EBossTargetMode::WholeParty)
	{
		for (int32 i = 0; i < Party.Num(); i++)
		{
			HitMember(i, Row, Multiplier);
		}
		return;
	}
	int32 TargetIndex = Telegraph.TargetIndex;
	bool bTargetAlive = false;
	if (TargetIndex >= 0 && TargetIndex < Party.Num())
	{
		if (!Party[TargetIndex]->Health->IsDead())
		{
			bTargetAlive = true;
		}
	}
	if (!bTargetAlive)
	{
		TargetIndex = PickRandomLivingMember();
	}
	HitMember(TargetIndex, Row, Multiplier);
}
void ATurnBattleManager::HitMember(int32 MemberIndex, const FTelegraphRow* Row, float Multiplier)
{
	if (MemberIndex < 0 || MemberIndex >= Party.Num())
	{
		return;
	}
	APartyMemberCharacter* Member = Party[MemberIndex];
	if (Member->Health->IsDead() || Boss == nullptr)
	{
		return;
	}
	float FinalMultiplier = Multiplier;
	if (IsBlocking[MemberIndex])
	{
		FinalMultiplier = FinalMultiplier * Row->BlockMultiplier;
	}
	if (FinalMultiplier <= 0.0f)
	{
		return;
	}
	Boss->DealDamage(Member, Row->DamageScale * FinalMultiplier, false);
}
void ATurnBattleManager::RemovePending(int32 Index)
{
	TArray<FPendingTelegraph> Remaining;
	for (int32 i = 0; i < Pending.Num(); i++)
	{
		if (i != Index)
		{
			Remaining.Add(Pending[i]);
		}
	}
	Pending = Remaining;
}
void ATurnBattleManager::CheckForEnd()
{
	if (State == EBattleState::Won || State == EBattleState::Lost)
	{
		return;
	}
	if (Boss != nullptr)
	{
		if (Boss->Health->IsDead())
		{
			State = EBattleState::Won;
			HideSummons();
			StartBossVanish();
			ShowBanner(TEXT("Victory!"), FLinearColor::Green);
			return;
		}
	}
	if (CountLivingMembers() == 0)
	{
		State = EBattleState::Lost;
		ShowBanner(TEXT("Game Over"), FLinearColor::Red);
	}
}
bool ATurnBattleManager::CanMemberAct(int32 MemberIndex) const
{
	if (MemberIndex < 0 || MemberIndex >= Party.Num())
	{
		return false;
	}
	if (Party[MemberIndex] == nullptr)
	{
		return false;
	}
	if (Party[MemberIndex]->Health->IsDead())
	{
		return false;
	}
	if (!HasActed[MemberIndex])
	{
		return true;
	}
	if (FreeActions > 0)
	{
		return true;
	}
	return false;
}
bool ATurnBattleManager::AllLivingMembersActed() const
{
	for (int32 i = 0; i < Party.Num(); i++)
	{
		if (CanMemberAct(i))
		{
			return false;
		}
	}
	return true;
}
int32 ATurnBattleManager::CountLivingMembers() const
{
	int32 Count = 0;
	for (int32 i = 0; i < Party.Num(); i++)
	{
		if (!Party[i]->Health->IsDead())
		{
			Count = Count + 1;
		}
	}
	return Count;
}
int32 ATurnBattleManager::FindNextActingMember() const
{
	for (int32 i = 0; i < Party.Num(); i++)
	{
		if (CanMemberAct(i))
		{
			return i;
		}
	}
	return -1;
}
int32 ATurnBattleManager::FindCounterIndex(APartyMemberCharacter* Member, EBattleAction Action) const
{
	for (int32 i = 0; i < Pending.Num(); i++)
	{
		const FTelegraphRow* Row = GetRow(Pending[i].RowName);
		if (Row != nullptr)
		{
			if (Row->CounterMemberId == Member->StatsRowName && Row->CounterAction == Action)
			{
				return i;
			}
		}
	}
	return -1;
}
int32 ATurnBattleManager::PickRandomLivingMember() const
{
	TArray<int32> LivingIndices;
	for (int32 i = 0; i < Party.Num(); i++)
	{
		if (!Party[i]->Health->IsDead())
		{
			LivingIndices.Add(i);
		}
	}
	if (LivingIndices.Num() == 0)
	{
		return -1;
	}
	int32 Pick = FMath::RandRange(0, LivingIndices.Num() - 1);
	return LivingIndices[Pick];
}
int32 ATurnBattleManager::FindLeaderIndex() const
{
	APawn* LeaderPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	for (int32 i = 0; i < Party.Num(); i++)
	{
		if (Party[i] == LeaderPawn && !Party[i]->Health->IsDead())
		{
			return i;
		}
	}
	return PickRandomLivingMember();
}
int32 ATurnBattleManager::PickTargetIndex(EBossTargetMode Mode) const
{
	if (Mode == EBossTargetMode::WholeParty)
	{
		return -1;
	}
	if (Mode == EBossTargetMode::Leader)
	{
		return FindLeaderIndex();
	}
	return PickRandomLivingMember();
}
void ATurnBattleManager::ShowMessage(FString Text, FColor Color)
{
	ShowMoveMessage(Text, Color, NAME_None, false);
}
void ATurnBattleManager::ShowMoveMessage(FString Text, FColor Color, FName MoveId, bool bBossMove)
{
	FLinearColor MessageColor = FLinearColor(Color);
	AddLogEntry(Text, MessageColor, MoveId, bBossMove);
	AUnshackledHUD* Hud = AUnshackledHUD::FindPlayerHUD(this);
	if (Hud == nullptr)
	{
		return;
	}
	Hud->AddMessage(Text, MessageColor, MessageDuration);
}
void ATurnBattleManager::AddLogEntry(FString Text, FLinearColor Color, FName MoveId, bool bBossMove)
{
	LogTexts.Add(Text);
	LogColors.Add(Color);
	LogRounds.Add(Round);
	LogMoveIds.Add(MoveId);
	LogBossMoves.Add(bBossMove);
	while (LogTexts.Num() > MaxLogEntries)
	{
		LogTexts.RemoveAt(0);
		LogColors.RemoveAt(0);
		LogRounds.RemoveAt(0);
		LogMoveIds.RemoveAt(0);
		LogBossMoves.RemoveAt(0);
	}
}
FName ATurnBattleManager::FindBossMoveId(const FBossMoveRow* Move) const
{
	if (Move == nullptr)
	{
		return NAME_None;
	}
	if (BossMoveTable == nullptr)
	{
		return NAME_None;
	}
	TArray<FName> AllNames = BossMoveTable->GetRowNames();
	for (int32 i = 0; i < AllNames.Num(); i++)
	{
		const FBossMoveRow* Row = BossMoveTable->FindRow<FBossMoveRow>(AllNames[i], TEXT("TurnBattleManager"), false);
		if (Row == Move)
		{
			return AllNames[i];
		}
	}
	return NAME_None;
}
int32 ATurnBattleManager::GetLogCount() const
{
	return LogTexts.Num();
}
FString ATurnBattleManager::GetLogText(int32 Index) const
{
	if (Index < 0)
	{
		return FString();
	}
	if (Index >= LogTexts.Num())
	{
		return FString();
	}
	return LogTexts[Index];
}
FLinearColor ATurnBattleManager::GetLogColor(int32 Index) const
{
	if (Index < 0)
	{
		return FLinearColor::White;
	}
	if (Index >= LogColors.Num())
	{
		return FLinearColor::White;
	}
	return LogColors[Index];
}
int32 ATurnBattleManager::GetLogRound(int32 Index) const
{
	if (Index < 0)
	{
		return 0;
	}
	if (Index >= LogRounds.Num())
	{
		return 0;
	}
	return LogRounds[Index];
}
FName ATurnBattleManager::GetLogMoveId(int32 Index) const
{
	if (Index < 0)
	{
		return NAME_None;
	}
	if (Index >= LogMoveIds.Num())
	{
		return NAME_None;
	}
	return LogMoveIds[Index];
}
bool ATurnBattleManager::IsLogBossMove(int32 Index) const
{
	if (Index < 0)
	{
		return false;
	}
	if (Index >= LogBossMoves.Num())
	{
		return false;
	}
	return LogBossMoves[Index];
}
void ATurnBattleManager::ShowBanner(FString Text, FLinearColor Color)
{
	APlayerController* Controller = UGameplayStatics::GetPlayerController(this, 0);
	if (Controller == nullptr)
	{
		return;
	}
	AUnshackledHUD* Hud = Cast<AUnshackledHUD>(Controller->GetHUD());
	if (Hud != nullptr)
	{
		Hud->ShowBanner(Text, Color, 5.0f);
	}
}
void ATurnBattleManager::GrantFreeAction()
{
	FreeActions = FreeActions + 1;
	ShowMessage(TEXT("Free action: any member can act once more"), FColor::Yellow);
}
TArray<int32> ATurnBattleManager::ShuffleIndices(TArray<int32> Indices) const
{
	for (int32 i = 0; i < Indices.Num() - 1; i++)
	{
		int32 SwapIndex = FMath::RandRange(i, Indices.Num() - 1);
		Indices.Swap(i, SwapIndex);
	}
	return Indices;
}
void ATurnBattleManager::RollRetributionOrder()
{
	RetributionOrder.Empty();
	RetributionProgress = 0;
	bRetributionFailed = false;
	bRetributionDone = false;
	bUnityActive = false;
	TArray<int32> LivingIndices;
	for (int32 i = 0; i < Party.Num(); i++)
	{
		if (!Party[i]->Health->IsDead())
		{
			LivingIndices.Add(i);
		}
	}
	if (LivingIndices.Num() < 2)
	{
		return;
	}
	RetributionOrder = ShuffleIndices(LivingIndices);
}
void ATurnBattleManager::RestartRetributionOn(APartyMemberCharacter* Starter, float ShieldFraction, float DamageCut, int32 Rounds)
{
	int32 StarterIndex = FindPartyIndex(Starter);
	if (StarterIndex < 0)
	{
		return;
	}
	TArray<int32> Others;
	for (int32 i = 0; i < Party.Num(); i++)
	{
		if (i != StarterIndex)
		{
			if (!Party[i]->Health->IsDead())
			{
				if (!HasActed[i])
				{
					Others.Add(i);
				}
			}
		}
	}
	Others = ShuffleIndices(Others);
	RetributionOrder.Empty();
	RetributionOrder.Add(StarterIndex);
	for (int32 i = 0; i < Others.Num(); i++)
	{
		RetributionOrder.Add(Others[i]);
	}
	RetributionProgress = 0;
	bRetributionFailed = false;
	bRetributionDone = false;
	bUnityActive = true;
	UnityShieldFraction = ShieldFraction;
	UnityDamageCut = DamageCut;
	UnityRounds = Rounds;
	ShowMessage(FString::Printf(TEXT("Unity: the Retribution order restarts on %s"), *Starter->DisplayName), FColor::Yellow);
}
bool ATurnBattleManager::HasOtherMemberToAct(const APartyMemberCharacter* Member) const
{
	for (int32 i = 0; i < Party.Num(); i++)
	{
		if (Party[i] != Member)
		{
			if (!Party[i]->Health->IsDead())
			{
				if (!HasActed[i])
				{
					return true;
				}
			}
		}
	}
	return false;
}
void ATurnBattleManager::SkipDeadRetributionSteps()
{
	while (RetributionProgress < RetributionOrder.Num())
	{
		int32 StepIndex = RetributionOrder[RetributionProgress];
		if (!Party[StepIndex]->Health->IsDead())
		{
			return;
		}
		RetributionProgress = RetributionProgress + 1;
	}
}
void ATurnBattleManager::AdvanceRetribution(int32 MemberIndex)
{
	if (RetributionOrder.Num() == 0)
	{
		return;
	}
	if (bRetributionDone)
	{
		return;
	}
	if (bRetributionFailed)
	{
		return;
	}
	SkipDeadRetributionSteps();
	if (RetributionProgress >= RetributionOrder.Num())
	{
		return;
	}
	if (RetributionOrder[RetributionProgress] != MemberIndex)
	{
		bRetributionFailed = true;
		bUnityActive = false;
		ShowMessage(TEXT("Retribution order broken"), FColor::Orange);
		return;
	}
	if (bUnityActive)
	{
		if (RetributionProgress > 0)
		{
			GiveUnityShields();
		}
	}
	RetributionProgress = RetributionProgress + 1;
	SkipDeadRetributionSteps();
	if (RetributionProgress >= RetributionOrder.Num())
	{
		CompleteRetribution(MemberIndex);
	}
}
void ATurnBattleManager::CompleteRetribution(int32 MemberIndex)
{
	bRetributionDone = true;
	APartyMemberCharacter* Finisher = Party[MemberIndex];
	ShowMessage(FString::Printf(TEXT("Retribution! %s finishes the order"), *Finisher->DisplayName), FColor::Yellow);
	Finisher->PerformBattleRetribution(this);
	NotifyEnemiesRetribution(MemberIndex);
	if (!bUnityActive)
	{
		return;
	}
	bUnityActive = false;
	TArray<AUnshackledCharacterBase*> LivingEnemies = GetLivingEnemies();
	if (LivingEnemies.Num() == 0)
	{
		return;
	}
	FStatModifier UnityCut;
	UnityCut.SourceId = FName("MalkholmUnity");
	UnityCut.Stat = ECharacterStat::Damage;
	UnityCut.Kind = EModifierKind::Percent;
	UnityCut.Amount = 0.0f - UnityDamageCut;
	UnityCut.Duration = 0.0f;
	UnityCut.TurnsLeft = UnityRounds;
	UnityCut.Rule = EStackRule::RefreshSameSource;
	for (int32 i = 0; i < LivingEnemies.Num(); i++)
	{
		LivingEnemies[i]->Stats->AddModifier(UnityCut);
	}
	ShowMessage(TEXT("Unity holds: the boss deals less damage"), FColor::Yellow);
}
void ATurnBattleManager::GiveUnityShields()
{
	for (int32 i = 0; i < Party.Num(); i++)
	{
		if (!Party[i]->Health->IsDead())
		{
			Party[i]->Health->AddShield(Party[i]->Health->MaxHealth * UnityShieldFraction);
		}
	}
	ShowMessage(TEXT("Unity pass: every ally gains a shield"), FColor::Yellow);
}
int32 ATurnBattleManager::GetRetributionLength() const
{
	return RetributionOrder.Num();
}
APartyMemberCharacter* ATurnBattleManager::GetRetributionMember(int32 Index) const
{
	if (Index < 0 || Index >= RetributionOrder.Num())
	{
		return nullptr;
	}
	return GetPartyMember(RetributionOrder[Index]);
}
int32 ATurnBattleManager::GetRetributionProgress() const
{
	return RetributionProgress;
}
bool ATurnBattleManager::IsRetributionFailed() const
{
	return bRetributionFailed;
}
bool ATurnBattleManager::IsRetributionDone() const
{
	return bRetributionDone;
}
bool ATurnBattleManager::IsUnityActive() const
{
	return bUnityActive;
}
EBattleState ATurnBattleManager::GetState() const
{
	return State;
}
int32 ATurnBattleManager::GetRound() const
{
	return Round;
}
bool ATurnBattleManager::IsMemberBlocking(int32 MemberIndex) const
{
	if (MemberIndex < 0 || MemberIndex >= IsBlocking.Num())
	{
		return false;
	}
	return IsBlocking[MemberIndex];
}
int32 ATurnBattleManager::GetPartyCount() const
{
	return Party.Num();
}
APartyMemberCharacter* ATurnBattleManager::GetPartyMember(int32 Index) const
{
	if (Index < 0 || Index >= Party.Num())
	{
		return nullptr;
	}
	return Party[Index];
}
ABossCharacter* ATurnBattleManager::GetBoss() const
{
	return Boss;
}
int32 ATurnBattleManager::GetPendingCount() const
{
	return Pending.Num();
}
FString ATurnBattleManager::GetPendingName(int32 Index) const
{
	if (Index < 0 || Index >= Pending.Num())
	{
		return FString();
	}
	const FTelegraphRow* Row = GetRow(Pending[Index].RowName);
	if (Row == nullptr)
	{
		return FString();
	}
	return Row->DisplayName.ToString();
}
int32 ATurnBattleManager::GetPendingActionsLeft(int32 Index) const
{
	if (Index < 0 || Index >= Pending.Num())
	{
		return 0;
	}
	return Pending[Index].ActionsLeft;
}
int32 ATurnBattleManager::GetEnemyCount() const
{
	return Enemies.Num();
}
AUnshackledCharacterBase* ATurnBattleManager::GetEnemy(int32 Index) const
{
	if (Index < 0 || Index >= Enemies.Num())
	{
		return nullptr;
	}
	return Enemies[Index];
}
bool ATurnBattleManager::IsEnemyAlive(int32 Index) const
{
	AUnshackledCharacterBase* Enemy = GetEnemy(Index);
	if (Enemy == nullptr)
	{
		return false;
	}
	if (Enemy->Health->IsDead())
	{
		return false;
	}
	return true;
}
FString ATurnBattleManager::GetEnemyName(int32 Index) const
{
	AUnshackledCharacterBase* Enemy = GetEnemy(Index);
	if (Enemy == nullptr)
	{
		return FString();
	}
	ABattleEnemyCharacter* BattleEnemy = Cast<ABattleEnemyCharacter>(Enemy);
	if (BattleEnemy != nullptr)
	{
		return BattleEnemy->DisplayName;
	}
	return Enemy->GetName();
}
int32 ATurnBattleManager::FindFirstLivingEnemy() const
{
	for (int32 i = 0; i < Enemies.Num(); i++)
	{
		if (IsEnemyAlive(i))
		{
			return i;
		}
	}
	return -1;
}
AUnshackledCharacterBase* ATurnBattleManager::GetTargetEnemy(int32 Index) const
{
	if (IsEnemyAlive(Index))
	{
		return Enemies[Index];
	}
	if (Boss != nullptr)
	{
		if (!Boss->Health->IsDead())
		{
			return Boss;
		}
	}
	int32 FirstLiving = FindFirstLivingEnemy();
	return GetEnemy(FirstLiving);
}
TArray<AUnshackledCharacterBase*> ATurnBattleManager::GetLivingEnemies() const
{
	TArray<AUnshackledCharacterBase*> LivingEnemies;
	for (int32 i = 0; i < Enemies.Num(); i++)
	{
		if (IsEnemyAlive(i))
		{
			LivingEnemies.Add(Enemies[i]);
		}
	}
	return LivingEnemies;
}
TArray<AUnshackledCharacterBase*> ATurnBattleManager::GetMoveEnemyTargets(const FBattleMoveRow* Move, int32 TargetIndex) const
{
	TArray<AUnshackledCharacterBase*> Targets;
	if (Move == nullptr)
	{
		return Targets;
	}
	if (Move->TargetKind == EBattleTargetKind::AllEnemies)
	{
		return GetLivingEnemies();
	}
	if (Move->TargetKind == EBattleTargetKind::Everyone)
	{
		return GetLivingEnemies();
	}
	if (Move->TargetKind == EBattleTargetKind::Enemy)
	{
		AUnshackledCharacterBase* Target = GetTargetEnemy(TargetIndex);
		if (Target != nullptr)
		{
			Targets.Add(Target);
		}
		return Targets;
	}
	if (Move->TargetKind == EBattleTargetKind::TwoEnemies)
	{
		AUnshackledCharacterBase* FirstTarget = GetTargetEnemy(TargetIndex);
		if (FirstTarget != nullptr)
		{
			Targets.Add(FirstTarget);
		}
		AUnshackledCharacterBase* SecondTarget = GetTargetEnemy(SecondTargetIndex);
		if (SecondTarget != nullptr)
		{
			if (SecondTarget != FirstTarget)
			{
				Targets.Add(SecondTarget);
			}
		}
	}
	return Targets;
}
float ATurnBattleManager::GetTotalEnemyHealth() const
{
	float Total = 0.0f;
	for (int32 i = 0; i < Enemies.Num(); i++)
	{
		if (IsEnemyAlive(i))
		{
			Total = Total + Enemies[i]->Health->CurrentHealth;
		}
	}
	return Total;
}
int32 ATurnBattleManager::PickRandomLivingEnemy() const
{
	TArray<int32> LivingIndices;
	for (int32 i = 0; i < Enemies.Num(); i++)
	{
		if (IsEnemyAlive(i))
		{
			LivingIndices.Add(i);
		}
	}
	if (LivingIndices.Num() == 0)
	{
		return -1;
	}
	int32 Pick = FMath::RandRange(0, LivingIndices.Num() - 1);
	return LivingIndices[Pick];
}
int32 ATurnBattleManager::CountLivingEnemies() const
{
	int32 Count = 0;
	for (int32 i = 0; i < Enemies.Num(); i++)
	{
		if (IsEnemyAlive(i))
		{
			Count = Count + 1;
		}
	}
	return Count;
}
int32 ATurnBattleManager::CountLivingSummons() const
{
	int32 Count = 0;
	for (int32 i = 0; i < Enemies.Num(); i++)
	{
		if (Enemies[i] != Boss)
		{
			if (IsEnemyAlive(i))
			{
				Count = Count + 1;
			}
		}
	}
	return Count;
}
bool ATurnBattleManager::IsSummonSlotFree(FVector Location) const
{
	for (int32 i = 0; i < Enemies.Num(); i++)
	{
		if (Enemies[i] != Boss)
		{
			if (IsEnemyAlive(i))
			{
				float Distance = FVector::Dist2D(Enemies[i]->GetActorLocation(), Location);
				if (Distance < 50.0f)
				{
					return false;
				}
			}
		}
	}
	return true;
}
FVector ATurnBattleManager::GetSummonLocation() const
{
	FVector Anchor = GetBattleOrigin() + BossOffset;
	if (Boss != nullptr)
	{
		Anchor = Boss->GetActorLocation();
	}
	FVector FirstSlot = Anchor + SummonFirstOffset;
	for (int32 Slot = 0; Slot < MaxSummonSlots; Slot++)
	{
		FVector SlotLocation = FirstSlot + (SummonStepOffset * (float)Slot);
		if (IsSummonSlotFree(SlotLocation))
		{
			return SlotLocation;
		}
	}
	return FirstSlot;
}
ABattleSummonCharacter* ATurnBattleManager::SpawnSummon(TSubclassOf<ABattleSummonCharacter> SummonClass, float MaxHealth)
{
	if (SummonClass == nullptr)
	{
		return nullptr;
	}
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return nullptr;
	}
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ABattleSummonCharacter* NewSummon = World->SpawnActor<ABattleSummonCharacter>(SummonClass, GetSummonLocation(), FRotator::ZeroRotator, SpawnParams);
	if (NewSummon == nullptr)
	{
		return nullptr;
	}
	if (MaxHealth > 0.0f)
	{
		NewSummon->SetBattleMaxHealth(MaxHealth);
	}
	Enemies.Add(NewSummon);
	ShowMessage(FString::Printf(TEXT("%s appears"), *NewSummon->DisplayName), FColor::Orange);
	return NewSummon;
}
void ATurnBattleManager::HideSummons()
{
	for (int32 i = 0; i < Enemies.Num(); i++)
	{
		if (Enemies[i] != nullptr)
		{
			if (Enemies[i] != Boss)
			{
				Enemies[i]->SetActorHiddenInGame(true);
			}
		}
	}
}
int32 ATurnBattleManager::GetSecondTargetIndex() const
{
	return SecondTargetIndex;
}
int32 ATurnBattleManager::GetMenuEnemyIndex() const
{
	return MenuEnemyIndex;
}
int32 ATurnBattleManager::GetFirstEnemyPick() const
{
	return FirstEnemyPick;
}
int32 ATurnBattleManager::GetBossTurnsLeft() const
{
	return BossTurnsLeft;
}
void ATurnBattleManager::NotifyEnemiesBeforeAction(int32 MemberIndex, FName EntryName)
{
	for (int32 i = 0; i < Enemies.Num(); i++)
	{
		ABattleEnemyCharacter* Enemy = Cast<ABattleEnemyCharacter>(Enemies[i]);
		if (Enemy != nullptr)
		{
			Enemy->BeforeMemberAction(this, MemberIndex, EntryName);
		}
	}
}
void ATurnBattleManager::NotifyEnemiesAfterAction(int32 MemberIndex, FName EntryName)
{
	for (int32 i = 0; i < Enemies.Num(); i++)
	{
		ABattleEnemyCharacter* Enemy = Cast<ABattleEnemyCharacter>(Enemies[i]);
		if (Enemy != nullptr)
		{
			Enemy->AfterMemberAction(this, MemberIndex, EntryName);
		}
	}
}
void ATurnBattleManager::NotifyEnemiesBossPhaseStart()
{
	for (int32 i = 0; i < Enemies.Num(); i++)
	{
		ABattleEnemyCharacter* Enemy = Cast<ABattleEnemyCharacter>(Enemies[i]);
		if (Enemy != nullptr)
		{
			if (!Enemy->Health->IsDead())
			{
				Enemy->OnBossPhaseStart(this);
			}
		}
	}
}
void ATurnBattleManager::NotifyEnemiesRetribution(int32 MemberIndex)
{
	for (int32 i = 0; i < Enemies.Num(); i++)
	{
		ABattleEnemyCharacter* Enemy = Cast<ABattleEnemyCharacter>(Enemies[i]);
		if (Enemy != nullptr)
		{
			if (!Enemy->Health->IsDead())
			{
				Enemy->OnRetributionCompleted(this, MemberIndex);
			}
		}
	}
}
bool ATurnBattleManager::DoesMoveFail(int32 MemberIndex, FName EntryName, EBattleAction Category)
{
	for (int32 i = 0; i < Enemies.Num(); i++)
	{
		ABattleEnemyCharacter* Enemy = Cast<ABattleEnemyCharacter>(Enemies[i]);
		if (Enemy != nullptr)
		{
			if (!Enemy->Health->IsDead())
			{
				if (Enemy->DoesMemberMoveFail(this, MemberIndex, EntryName, Category))
				{
					return true;
				}
			}
		}
	}
	return false;
}
bool ATurnBattleManager::IsEntryLockedByEnemy(int32 MemberIndex, FName EntryName) const
{
	for (int32 i = 0; i < Enemies.Num(); i++)
	{
		ABattleEnemyCharacter* Enemy = Cast<ABattleEnemyCharacter>(Enemies[i]);
		if (Enemy != nullptr)
		{
			if (!Enemy->Health->IsDead())
			{
				if (Enemy->IsMemberMoveLocked(this, MemberIndex, EntryName))
				{
					return true;
				}
			}
		}
	}
	return false;
}
FString ATurnBattleManager::GetEnemyNotesForMember(int32 MemberIndex) const
{
	FString Notes;
	for (int32 i = 0; i < Enemies.Num(); i++)
	{
		ABattleEnemyCharacter* Enemy = Cast<ABattleEnemyCharacter>(Enemies[i]);
		if (Enemy != nullptr)
		{
			if (!Enemy->Health->IsDead())
			{
				FString Note = Enemy->GetMemberNote(this, MemberIndex);
				if (!Note.IsEmpty())
				{
					Notes = Notes + Note + TEXT(" ");
				}
			}
		}
	}
	return Notes;
}
UUnshackledGameInstance* ATurnBattleManager::GetUnshackledGameInstance() const
{
	UUnshackledGameInstance* GameInstanceRef = Cast<UUnshackledGameInstance>(GetGameInstance());
	return GameInstanceRef;
}
void ATurnBattleManager::BuildItemEntries()
{
	ItemEntries.Empty();
	UUnshackledGameInstance* GameInstanceRef = GetUnshackledGameInstance();
	if (GameInstanceRef == nullptr)
	{
		return;
	}
	TArray<FName> HeldIds = GameInstanceRef->GetHeldItemIds();
	for (int32 i = 0; i < HeldIds.Num(); i++)
	{
		const FActiveItemRow* Row = GameInstanceRef->GetItemRow(HeldIds[i]);
		if (Row != nullptr)
		{
			if (!Row->bOverworldOnly)
			{
				ItemEntries.Add(HeldIds[i]);
			}
		}
	}
}
bool ATurnBattleManager::HasUsableItems() const
{
	UUnshackledGameInstance* GameInstanceRef = GetUnshackledGameInstance();
	if (GameInstanceRef == nullptr)
	{
		return false;
	}
	TArray<FName> HeldIds = GameInstanceRef->GetHeldItemIds();
	for (int32 i = 0; i < HeldIds.Num(); i++)
	{
		const FActiveItemRow* Row = GameInstanceRef->GetItemRow(HeldIds[i]);
		if (Row != nullptr)
		{
			if (!Row->bOverworldOnly)
			{
				return true;
			}
		}
	}
	return false;
}
void ATurnBattleManager::StartItemPick()
{
	BuildItemEntries();
	if (ItemEntries.Num() == 0)
	{
		ShowMessage(TEXT("No usable items"), FColor::Orange);
		return;
	}
	if (MenuItemIndex >= ItemEntries.Num())
	{
		MenuItemIndex = 0;
	}
	if (MenuItemIndex < 0)
	{
		MenuItemIndex = 0;
	}
	bPickingItemTarget = false;
	MenuStage = EBattleMenuStage::PickItem;
}
void ATurnBattleManager::ConfirmItemChoice()
{
	if (MenuItemIndex < 0)
	{
		return;
	}
	if (MenuItemIndex >= ItemEntries.Num())
	{
		return;
	}
	PendingItemId = ItemEntries[MenuItemIndex];
	UUnshackledGameInstance* GameInstanceRef = GetUnshackledGameInstance();
	if (GameInstanceRef == nullptr)
	{
		return;
	}
	const FActiveItemRow* Row = GameInstanceRef->GetItemRow(PendingItemId);
	if (Row == nullptr)
	{
		return;
	}
	if (Row->bWholeParty)
	{
		bool bActed = TryPlayerMove(MenuMemberIndex, FName(TEXT("Item")), -1);
		if (bActed)
		{
			ResetMenuToNextMember();
		}
		return;
	}
	StartItemTargetPick();
}
void ATurnBattleManager::StartItemTargetPick()
{
	bPickingItemTarget = true;
	int32 FirstValid = -1;
	if (CanTargetMember(MenuMemberIndex))
	{
		FirstValid = MenuMemberIndex;
	}
	if (FirstValid < 0)
	{
		for (int32 i = 0; i < Party.Num(); i++)
		{
			if (FirstValid < 0)
			{
				if (CanTargetMember(i))
				{
					FirstValid = i;
				}
			}
		}
	}
	if (FirstValid < 0)
	{
		bPickingItemTarget = false;
		ShowMessage(TEXT("Nobody can use that right now"), FColor::Orange);
		return;
	}
	MenuTargetIndex = FirstValid;
	MenuStage = EBattleMenuStage::PickTarget;
}
bool ATurnBattleManager::CanTargetMember(int32 MemberIndex) const
{
	if (MemberIndex < 0)
	{
		return false;
	}
	if (MemberIndex >= Party.Num())
	{
		return false;
	}
	if (!bPickingItemTarget)
	{
		return !Party[MemberIndex]->Health->IsDead();
	}
	UUnshackledGameInstance* GameInstanceRef = GetUnshackledGameInstance();
	if (GameInstanceRef == nullptr)
	{
		return false;
	}
	const FActiveItemRow* Row = GameInstanceRef->GetItemRow(PendingItemId);
	return Party[MemberIndex]->CanReceiveItem(Row);
}
bool ATurnBattleManager::CanUsePendingItem(int32 TargetIndex) const
{
	UUnshackledGameInstance* GameInstanceRef = GetUnshackledGameInstance();
	if (GameInstanceRef == nullptr)
	{
		return false;
	}
	if (GameInstanceRef->GetItemCount(PendingItemId) <= 0)
	{
		return false;
	}
	const FActiveItemRow* Row = GameInstanceRef->GetItemRow(PendingItemId);
	if (Row == nullptr)
	{
		return false;
	}
	if (Row->bOverworldOnly)
	{
		return false;
	}
	if (Row->bWholeParty)
	{
		for (int32 i = 0; i < Party.Num(); i++)
		{
			if (Party[i]->CanReceiveItem(Row))
			{
				return true;
			}
		}
		return false;
	}
	if (TargetIndex < 0)
	{
		return false;
	}
	if (TargetIndex >= Party.Num())
	{
		return false;
	}
	return Party[TargetIndex]->CanReceiveItem(Row);
}
void ATurnBattleManager::UseChosenItem(int32 MemberIndex, int32 TargetIndex)
{
	UUnshackledGameInstance* GameInstanceRef = GetUnshackledGameInstance();
	if (GameInstanceRef == nullptr)
	{
		return;
	}
	const FActiveItemRow* Row = GameInstanceRef->GetItemRow(PendingItemId);
	if (Row == nullptr)
	{
		return;
	}
	FString ItemName = GameInstanceRef->GetItemName(PendingItemId);
	FString TargetText = TEXT("the party");
	if (Row->bWholeParty)
	{
		for (int32 i = 0; i < Party.Num(); i++)
		{
			GiveItemTo(i, Row);
		}
	}
	else
	{
		GiveItemTo(TargetIndex, Row);
		TargetText = Party[TargetIndex]->DisplayName;
	}
	GameInstanceRef->ConsumeItem(PendingItemId);
	ShowMessage(FString::Printf(TEXT("%s uses %s on %s"), *Party[MemberIndex]->DisplayName, *ItemName, *TargetText), FColor::Green);
}
void ATurnBattleManager::GiveItemTo(int32 TargetIndex, const FActiveItemRow* Row)
{
	APartyMemberCharacter* Target = GetPartyMember(TargetIndex);
	if (Target == nullptr)
	{
		return;
	}
	bool bWasDead = Target->Health->IsDead();
	bool bUsed = Target->ReceiveItem(Row, true);
	if (!bUsed)
	{
		return;
	}
	if (bWasDead)
	{
		if (TargetIndex < HasActed.Num())
		{
			HasActed[TargetIndex] = true;
		}
		ShowMessage(FString::Printf(TEXT("%s is back on their feet (acts next round)"), *Target->DisplayName), FColor::Green);
	}
}
void ATurnBattleManager::RunArtifactPulses()
{
	UUnshackledGameInstance* GameInstanceRef = GetUnshackledGameInstance();
	if (GameInstanceRef == nullptr)
	{
		return;
	}
	TArray<FName> EquippedIds = GameInstanceRef->GetEquippedArtifactIds();
	for (int32 i = 0; i < EquippedIds.Num(); i++)
	{
		const FArtifactRow* Row = GameInstanceRef->GetArtifactRow(EquippedIds[i]);
		if (Row != nullptr)
		{
			if (Row->PulseRounds > 0)
			{
				if (Round % Row->PulseRounds == 0)
				{
					PulseArtifactOnParty(Row);
					if (Row->MarkBonus > 0.0f)
					{
						MarkRandomEnemy(Row->MarkBonus);
					}
				}
			}
		}
	}
}
void ATurnBattleManager::PulseArtifactOnParty(const FArtifactRow* Row)
{
	bool bDidSomething = false;
	for (int32 i = 0; i < Party.Num(); i++)
	{
		APartyMemberCharacter* Member = Party[i];
		if (!Member->Health->IsDead())
		{
			float HealAmount = (Row->PulseHealPercent * Member->Health->MaxHealth) + Row->PulseHealFlat;
			if (HealAmount > 0.0f)
			{
				Member->Health->Heal(HealAmount);
				bDidSomething = true;
			}
			if (Row->BattleShieldPercent > 0.0f)
			{
				float ShieldAmount = Member->Health->CurrentHealth * Row->BattleShieldPercent;
				float ShieldCap = Member->Health->MaxHealth * Row->ShieldCapPercent;
				Member->AddCappedShield(ShieldAmount, ShieldCap);
				bDidSomething = true;
			}
		}
	}
	if (bDidSomething)
	{
		ShowMessage(FString::Printf(TEXT("%s helps the party"), *Row->DisplayName.ToString()), FColor::Green);
	}
}
void ATurnBattleManager::MarkRandomEnemy(float Bonus)
{
	int32 EnemyIndex = PickRandomLivingEnemy();
	AUnshackledCharacterBase* Enemy = GetEnemy(EnemyIndex);
	if (Enemy == nullptr)
	{
		return;
	}
	FStatModifier Mark;
	Mark.SourceId = FName("CompassMark");
	Mark.Stat = ECharacterStat::IncomingDamage;
	Mark.Kind = EModifierKind::Percent;
	Mark.Amount = Bonus;
	Mark.Duration = 0.0f;
	Mark.TurnsLeft = 1;
	Mark.Rule = EStackRule::RefreshSameSource;
	Enemy->Stats->AddModifier(Mark);
	ShowMessage(FString::Printf(TEXT("The compass marks %s this round"), *GetEnemyName(EnemyIndex)), FColor::Purple);
}
int32 ATurnBattleManager::GetMenuItemIndex() const
{
	return MenuItemIndex;
}
int32 ATurnBattleManager::GetMenuItemCount() const
{
	return ItemEntries.Num();
}
FString ATurnBattleManager::GetMenuItemLabel(int32 Index) const
{
	if (Index < 0)
	{
		return FString();
	}
	if (Index >= ItemEntries.Num())
	{
		return FString();
	}
	UUnshackledGameInstance* GameInstanceRef = GetUnshackledGameInstance();
	if (GameInstanceRef == nullptr)
	{
		return ItemEntries[Index].ToString();
	}
	int32 Count = GameInstanceRef->GetItemCount(ItemEntries[Index]);
	return FString::Printf(TEXT("%s  x%d"), *GameInstanceRef->GetItemName(ItemEntries[Index]), Count);
}
FString ATurnBattleManager::GetMenuItemDescription() const
{
	if (MenuItemIndex < 0)
	{
		return FString();
	}
	if (MenuItemIndex >= ItemEntries.Num())
	{
		return FString();
	}
	UUnshackledGameInstance* GameInstanceRef = GetUnshackledGameInstance();
	if (GameInstanceRef == nullptr)
	{
		return FString();
	}
	const FActiveItemRow* Row = GameInstanceRef->GetItemRow(ItemEntries[MenuItemIndex]);
	if (Row == nullptr)
	{
		return FString();
	}
	return Row->Description.ToString();
}
bool ATurnBattleManager::IsPickingItemTarget() const
{
	return bPickingItemTarget;
}
