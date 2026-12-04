#include "Components/CharacterInfoComponent.h"
#include "Components/GameMenuComponent.h"
#include "Components/ItemMenuComponent.h"
#include "Characters/PartyMemberCharacter.h"
#include "Game/UnshackledGameInstance.h"
#include "Battle/BattleMoveRow.h"
#include "UI/CharacterInfoRow.h"
#include "Engine/DataTable.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
UCharacterInfoComponent::UCharacterInfoComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}
void UCharacterInfoComponent::Open(TArray<APartyMemberCharacter*> NewMembers, int32 StartMemberIndex, bool bStartOnTurnBased, bool bFromArtifacts)
{
	if (bOpen)
	{
		return;
	}
	Members = NewMembers;
	if (Members.Num() == 0)
	{
		return;
	}
	MemberIndex = StartMemberIndex;
	if (MemberIndex < 0)
	{
		MemberIndex = 0;
	}
	if (MemberIndex >= Members.Num())
	{
		MemberIndex = Members.Num() - 1;
	}
	bPreferTurnBased = bStartOnTurnBased;
	bReturnToArtifacts = bFromArtifacts;
	bNavigateLatched = bFromArtifacts;
	LoadTables();
	BuildEntries();
	bOpen = true;
	UGameplayStatics::SetGamePaused(this, true);
	AddMenuInput();
}
void UCharacterInfoComponent::Close()
{
	if (!bOpen)
	{
		return;
	}
	bOpen = false;
	RemoveMenuInput();
	UGameplayStatics::SetGamePaused(this, false);
}
void UCharacterInfoComponent::Back()
{
	if (!bOpen)
	{
		return;
	}
	if (bReturnToArtifacts)
	{
		ReturnToArtifacts(false);
		return;
	}
	Close();
}
bool UCharacterInfoComponent::IsOpen() const
{
	return bOpen;
}
bool UCharacterInfoComponent::IsFromArtifacts() const
{
	return bReturnToArtifacts;
}
void UCharacterInfoComponent::ReturnToArtifacts(bool bNavigationHeld)
{
	Close();
	UItemMenuComponent* ItemMenu = GetOwner()->FindComponentByClass<UItemMenuComponent>();
	if (ItemMenu == nullptr)
	{
		return;
	}
	ItemMenu->ReturnFromCharacterPages(bNavigationHeld);
}
void UCharacterInfoComponent::AddMenuInput()
{
	APlayerController* Controller = Cast<APlayerController>(GetOwner());
	if (Controller == nullptr)
	{
		return;
	}
	UGameMenuComponent* GameMenu = Controller->FindComponentByClass<UGameMenuComponent>();
	if (GameMenu == nullptr)
	{
		return;
	}
	if (GameMenu->MenuMappingContext == nullptr)
	{
		return;
	}
	UEnhancedInputLocalPlayerSubsystem* InputSystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Controller->GetLocalPlayer());
	if (InputSystem == nullptr)
	{
		return;
	}
	InputSystem->AddMappingContext(GameMenu->MenuMappingContext, GameMenu->MenuMappingPriority);
}
void UCharacterInfoComponent::RemoveMenuInput()
{
	APlayerController* Controller = Cast<APlayerController>(GetOwner());
	if (Controller == nullptr)
	{
		return;
	}
	UGameMenuComponent* GameMenu = Controller->FindComponentByClass<UGameMenuComponent>();
	if (GameMenu == nullptr)
	{
		return;
	}
	if (GameMenu->MenuMappingContext == nullptr)
	{
		return;
	}
	UEnhancedInputLocalPlayerSubsystem* InputSystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Controller->GetLocalPlayer());
	if (InputSystem == nullptr)
	{
		return;
	}
	InputSystem->RemoveMappingContext(GameMenu->MenuMappingContext);
}
void UCharacterInfoComponent::LoadTables()
{
	if (InfoTable == nullptr)
	{
		InfoTable = LoadObject<UDataTable>(nullptr, *InfoTablePath);
		if (InfoTable == nullptr)
		{
			UE_LOG(LogTemp, Warning, TEXT("Character info: no data table at %s"), *InfoTablePath);
		}
	}
	if (MoveTable == nullptr)
	{
		MoveTable = LoadObject<UDataTable>(nullptr, *MoveTablePath);
		if (MoveTable == nullptr)
		{
			UE_LOG(LogTemp, Warning, TEXT("Character info: no data table at %s"), *MoveTablePath);
		}
	}
}
FString UCharacterInfoComponent::FindBattleMoveText(FName MoveId)
{
	LoadTables();
	if (InfoTable == nullptr)
	{
		return FString();
	}
	if (MoveId.IsNone())
	{
		return FString();
	}
	TArray<FName> AllNames = InfoTable->GetRowNames();
	for (int32 i = 0; i < AllNames.Num(); i++)
	{
		const FCharacterInfoRow* Row = InfoTable->FindRow<FCharacterInfoRow>(AllNames[i], TEXT("CharacterInfo"), false);
		if (Row != nullptr)
		{
			if (Row->BattleMoveId == MoveId)
			{
				return Row->Text.ToString();
			}
		}
	}
	return FString();
}
void UCharacterInfoComponent::BuildEntries()
{
	EntryRowNames.Empty();
	EntryIndex = 0;
	if (InfoTable == nullptr)
	{
		return;
	}
	APartyMemberCharacter* Member = GetMember(MemberIndex);
	if (Member == nullptr)
	{
		return;
	}
	TArray<FName> AllNames = InfoTable->GetRowNames();
	for (int32 i = 0; i < AllNames.Num(); i++)
	{
		const FCharacterInfoRow* Row = InfoTable->FindRow<FCharacterInfoRow>(AllNames[i], TEXT("CharacterInfo"), false);
		if (Row != nullptr)
		{
			if (Row->MemberId == Member->StatsRowName)
			{
				EntryRowNames.Add(AllNames[i]);
			}
		}
	}
	PickStartEntry();
}
void UCharacterInfoComponent::PickStartEntry()
{
	bool bFound = false;
	for (int32 i = 0; i < EntryRowNames.Num(); i++)
	{
		if (!bFound)
		{
			if (IsEntryTurnBased(i) == bPreferTurnBased)
			{
				EntryIndex = i;
				bFound = true;
			}
		}
	}
}
void UCharacterInfoComponent::HandleNavigate(FVector2D Axis)
{
	if (!bOpen)
	{
		return;
	}
	float AbsX = FMath::Abs(Axis.X);
	float AbsY = FMath::Abs(Axis.Y);
	if (bNavigateLatched)
	{
		if (AbsX < ReleaseThreshold)
		{
			if (AbsY < ReleaseThreshold)
			{
				bNavigateLatched = false;
			}
		}
		return;
	}
	float Strongest = AbsX;
	if (AbsY > Strongest)
	{
		Strongest = AbsY;
	}
	if (Strongest < PressThreshold)
	{
		return;
	}
	bNavigateLatched = true;
	if (AbsX > AbsY)
	{
		if (Axis.X > 0.0f)
		{
			StepMember(1);
		}
		else
		{
			StepMember(-1);
		}
		return;
	}
	if (Axis.Y > 0.0f)
	{
		StepEntry(-1);
	}
	else
	{
		StepEntry(1);
	}
}
void UCharacterInfoComponent::HandleNavigateReleased()
{
	bNavigateLatched = false;
}
void UCharacterInfoComponent::StepMember(int32 Direction)
{
	int32 Count = Members.Num();
	if (Count == 0)
	{
		return;
	}
	bool bPastEnd = false;
	int32 NewIndex = MemberIndex + Direction;
	if (NewIndex < 0)
	{
		bPastEnd = true;
		NewIndex = Count - 1;
	}
	if (NewIndex >= Count)
	{
		bPastEnd = true;
		NewIndex = 0;
	}
	if (bPastEnd)
	{
		if (bReturnToArtifacts)
		{
			ReturnToArtifacts(true);
			return;
		}
	}
	if (EntryRowNames.Num() > 0)
	{
		bPreferTurnBased = IsEntryTurnBased(EntryIndex);
	}
	MemberIndex = NewIndex;
	BuildEntries();
}
void UCharacterInfoComponent::StepEntry(int32 Direction)
{
	int32 Count = EntryRowNames.Num();
	if (Count == 0)
	{
		return;
	}
	EntryIndex = EntryIndex + Direction;
	if (EntryIndex < 0)
	{
		EntryIndex = Count - 1;
	}
	if (EntryIndex >= Count)
	{
		EntryIndex = 0;
	}
}
int32 UCharacterInfoComponent::GetMemberCount() const
{
	return Members.Num();
}
APartyMemberCharacter* UCharacterInfoComponent::GetMember(int32 Index) const
{
	if (Index < 0)
	{
		return nullptr;
	}
	if (Index >= Members.Num())
	{
		return nullptr;
	}
	return Members[Index];
}
int32 UCharacterInfoComponent::GetMemberIndex() const
{
	return MemberIndex;
}
int32 UCharacterInfoComponent::GetEntryCount() const
{
	return EntryRowNames.Num();
}
int32 UCharacterInfoComponent::GetEntryIndex() const
{
	return EntryIndex;
}
const FCharacterInfoRow* UCharacterInfoComponent::GetEntryRow(int32 Index) const
{
	if (InfoTable == nullptr)
	{
		return nullptr;
	}
	if (Index < 0)
	{
		return nullptr;
	}
	if (Index >= EntryRowNames.Num())
	{
		return nullptr;
	}
	return InfoTable->FindRow<FCharacterInfoRow>(EntryRowNames[Index], TEXT("CharacterInfo"), false);
}
FString UCharacterInfoComponent::GetEntryTitle(int32 Index) const
{
	const FCharacterInfoRow* Row = GetEntryRow(Index);
	if (Row == nullptr)
	{
		return FString();
	}
	return Row->Title.ToString();
}
bool UCharacterInfoComponent::IsEntryTurnBased(int32 Index) const
{
	const FCharacterInfoRow* Row = GetEntryRow(Index);
	if (Row == nullptr)
	{
		return false;
	}
	return Row->bTurnBased;
}
FString UCharacterInfoComponent::GetSelectedText() const
{
	const FCharacterInfoRow* Row = GetEntryRow(EntryIndex);
	if (Row == nullptr)
	{
		return FString();
	}
	return Row->Text.ToString();
}
FString UCharacterInfoComponent::GetSelectedCostText() const
{
	const FCharacterInfoRow* Row = GetEntryRow(EntryIndex);
	if (Row == nullptr)
	{
		return FString();
	}
	if (!Row->BattleMoveId.IsNone())
	{
		return GetBattleCostText(Row->BattleMoveId);
	}
	if (!Row->OverworldSlot.IsNone())
	{
		return GetOverworldCostText(GetMember(MemberIndex), Row->OverworldSlot);
	}
	return FString();
}
FString UCharacterInfoComponent::GetOverworldCostText(APartyMemberCharacter* Member, FName Slot) const
{
	if (Member == nullptr)
	{
		return FString();
	}
	float CooldownScale = GetCooldownScale();
	if (Slot == FName(TEXT("Attack")))
	{
		return FString::Printf(TEXT("Cooldown %.2f s"), Member->AttackCooldown);
	}
	if (Slot == FName(TEXT("Dash")))
	{
		return FString::Printf(TEXT("Cooldown %.0f s"), Member->DashCooldown);
	}
	if (Slot == FName(TEXT("Grounded")))
	{
		return FString::Printf(TEXT("Drains %.0f mana per second   Grounding cooldown %.0f s"), Member->GroundManaDrainPerSecond, Member->GroundCooldown);
	}
	FString CostText;
	if (Slot == FName(TEXT("Special")))
	{
		CostText = FString::Printf(TEXT("Mana %d   Cooldown %.1f s"), FMath::RoundToInt(Member->SpecialManaCost), Member->SpecialCooldown * CooldownScale);
		if (Member->SpecialWindup > 0.0f)
		{
			CostText = CostText + FString::Printf(TEXT("   Wind-up %.1f s"), Member->SpecialWindup);
		}
	}
	if (Slot == FName(TEXT("Ultimate")))
	{
		CostText = FString::Printf(TEXT("Mana %d   Cooldown %.1f s"), FMath::RoundToInt(Member->UltimateManaCost), Member->UltimateCooldown * CooldownScale);
		if (Member->UltimateWindup > 0.0f)
		{
			CostText = CostText + FString::Printf(TEXT("   Wind-up %.1f s"), Member->UltimateWindup);
		}
	}
	return CostText;
}
FString UCharacterInfoComponent::GetBattleCostText(FName MoveId) const
{
	if (MoveTable == nullptr)
	{
		return FString();
	}
	const FBattleMoveRow* Move = MoveTable->FindRow<FBattleMoveRow>(MoveId, TEXT("CharacterInfo"), false);
	if (Move == nullptr)
	{
		return FString();
	}
	int32 Cost = FMath::RoundToInt(Move->ManaCost * GetBattleCostScale());
	FString CostText = TEXT("No mana cost");
	if (Cost > 0)
	{
		CostText = FString::Printf(TEXT("Mana %d"), Cost);
	}
	if (Move->UnlockFloor > GetCurrentFloor())
	{
		CostText = CostText + FString::Printf(TEXT("   Unlocks on floor %d"), Move->UnlockFloor);
	}
	return CostText;
}
float UCharacterInfoComponent::GetBattleCostScale() const
{
	UUnshackledGameInstance* GameInstanceRef = Cast<UUnshackledGameInstance>(UGameplayStatics::GetGameInstance(this));
	if (GameInstanceRef == nullptr)
	{
		return 1.0f;
	}
	float CostScale = GameInstanceRef->GetPartyManaCostScale() * (1.0f - GameInstanceRef->GetCooldownReduction());
	return CostScale;
}
float UCharacterInfoComponent::GetCooldownScale() const
{
	UUnshackledGameInstance* GameInstanceRef = Cast<UUnshackledGameInstance>(UGameplayStatics::GetGameInstance(this));
	if (GameInstanceRef == nullptr)
	{
		return 1.0f;
	}
	return 1.0f - GameInstanceRef->GetCooldownReduction();
}
int32 UCharacterInfoComponent::GetCurrentFloor() const
{
	UUnshackledGameInstance* GameInstanceRef = Cast<UUnshackledGameInstance>(UGameplayStatics::GetGameInstance(this));
	if (GameInstanceRef == nullptr)
	{
		return 1;
	}
	return GameInstanceRef->CurrentFloor;
}
