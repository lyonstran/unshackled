#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CharacterInfoComponent.generated.h"
class APartyMemberCharacter;
class UDataTable;
struct FCharacterInfoRow;
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class UNSHACKLED_API UCharacterInfoComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UCharacterInfoComponent();
	UPROPERTY(EditAnywhere, Category = "Character Info")
	FString InfoTablePath = TEXT("/Game/Data/DT_CharacterInfo.DT_CharacterInfo");
	UPROPERTY(EditAnywhere, Category = "Character Info")
	FString MoveTablePath = TEXT("/Game/Data/DT_BattleMoves.DT_BattleMoves");
	UPROPERTY(EditAnywhere, Category = "Character Info")
	float PressThreshold = 0.5f;
	UPROPERTY(EditAnywhere, Category = "Character Info")
	float ReleaseThreshold = 0.3f;
	void Open(TArray<APartyMemberCharacter*> NewMembers, int32 StartMemberIndex, bool bStartOnTurnBased, bool bFromArtifacts);
	void Close();
	void Back();
	bool IsOpen() const;
	bool IsFromArtifacts() const;
	void HandleNavigate(FVector2D Axis);
	void HandleNavigateReleased();
	int32 GetMemberCount() const;
	APartyMemberCharacter* GetMember(int32 Index) const;
	int32 GetMemberIndex() const;
	int32 GetEntryCount() const;
	int32 GetEntryIndex() const;
	FString GetEntryTitle(int32 Index) const;
	bool IsEntryTurnBased(int32 Index) const;
	FString GetSelectedText() const;
	FString GetSelectedCostText() const;
	FString FindBattleMoveText(FName MoveId);
private:
	bool bOpen = false;
	bool bNavigateLatched = false;
	bool bPreferTurnBased = false;
	bool bReturnToArtifacts = false;
	int32 MemberIndex = 0;
	int32 EntryIndex = 0;
	UPROPERTY()
	TArray<APartyMemberCharacter*> Members;
	TArray<FName> EntryRowNames;
	UPROPERTY()
	UDataTable* InfoTable = nullptr;
	UPROPERTY()
	UDataTable* MoveTable = nullptr;
	void LoadTables();
	const FCharacterInfoRow* GetEntryRow(int32 Index) const;
	void BuildEntries();
	void PickStartEntry();
	void StepMember(int32 Direction);
	void StepEntry(int32 Direction);
	void ReturnToArtifacts(bool bNavigationHeld);
	FString GetOverworldCostText(APartyMemberCharacter* Member, FName Slot) const;
	FString GetBattleCostText(FName MoveId) const;
	float GetBattleCostScale() const;
	float GetCooldownScale() const;
	int32 GetCurrentFloor() const;
	void AddMenuInput();
	void RemoveMenuInput();
};
