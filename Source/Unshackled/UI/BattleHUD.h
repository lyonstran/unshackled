#pragma once
#include "CoreMinimal.h"
#include "UI/UnshackledHUD.h"
#include "Stats/StatTypes.h"
#include "UI/StatusInfoRow.h"
#include "BattleHUD.generated.h"
class ATurnBattleManager;
class AUnshackledCharacterBase;
class UDataTable;
UCLASS()
class UNSHACKLED_API ABattleHUD : public AUnshackledHUD
{
	GENERATED_BODY()
public:
	virtual void DrawExtraHUD() override;
	UPROPERTY(EditAnywhere, Category = "Battle Cards")
	float BattleCardWidth = 112.0f;
	UPROPERTY(EditAnywhere, Category = "Battle Cards")
	float BattleCardHeight = 150.0f;
	UPROPERTY(EditAnywhere, Category = "Battle Cards")
	float BattleCardGap = 16.0f;
	UPROPERTY(EditAnywhere, Category = "Battle Cards")
	float BattleCardsLeft = 24.0f;
	UPROPERTY(EditAnywhere, Category = "Battle Cards")
	float BattleBottomMargin = 16.0f;
	UPROPERTY(EditAnywhere, Category = "Battle Actions")
	float CommandPanelWidth = 150.0f;
	UPROPERTY(EditAnywhere, Category = "Battle Actions")
	float SubmenuWidth = 290.0f;
	UPROPERTY(EditAnywhere, Category = "Battle Actions")
	float ActionRowHeight = 26.0f;
	UPROPERTY(EditAnywhere, Category = "Battle Actions")
	int32 SubmenuVisibleRows = 9;
	UPROPERTY(EditAnywhere, Category = "Battle Actions")
	float DetailPanelWidth = 300.0f;
	UPROPERTY(EditAnywhere, Category = "Battle Overlays")
	float MemberBarWidth = 96.0f;
	UPROPERTY(EditAnywhere, Category = "Battle Overlays")
	float SummonBarWidth = 120.0f;
	UPROPERTY(EditAnywhere, Category = "Battle Overlays")
	float BossBarWidth = 280.0f;
	UPROPERTY(EditAnywhere, Category = "Battle Overlays")
	float BossBarHeight = 16.0f;
	UPROPERTY(EditAnywhere, Category = "Battle Overlays")
	float StatusBoxSize = 22.0f;
	UPROPERTY(EditAnywhere, Category = "Battle Overlays")
	float OverlayMinHeadOffset = 90.0f;
	UPROPERTY(EditAnywhere, Category = "Battle Overlays")
	float TooltipWidth = 320.0f;
	UPROPERTY(EditAnywhere, Category = "Battle Telegraphs")
	float TelegraphWidth = 220.0f;
	UPROPERTY(EditAnywhere, Category = "Battle Telegraphs")
	float TelegraphHeight = 40.0f;
	UPROPERTY(EditAnywhere, Category = "Battle Telegraphs")
	float TelegraphGap = 6.0f;
	UPROPERTY(EditAnywhere, Category = "Battle Telegraphs")
	float TelegraphRightMargin = 16.0f;
	UPROPERTY(EditAnywhere, Category = "Battle Telegraphs")
	float TelegraphTopMargin = 120.0f;
	UPROPERTY(EditAnywhere, Category = "Battle Debug")
	bool bShowIncomingAttacks = true;
	UPROPERTY(EditAnywhere, Category = "Battle Boss")
	float BossTopMargin = 14.0f;
	UPROPERTY(EditAnywhere, Category = "Battle Messages")
	float BattleMessageTopOffset = 52.0f;
	UPROPERTY(EditAnywhere, Category = "Battle Overlays")
	FString StatusTablePath = TEXT("/Game/Data/DT_StatusInfo.DT_StatusInfo");
	UPROPERTY(EditAnywhere, Category = "Battle Log")
	float LogPanelMaxWidth = 1060.0f;
	UPROPERTY(EditAnywhere, Category = "Battle Log")
	float LogRowHeight = 24.0f;
protected:
	virtual bool ShouldDrawWorldBars(AUnshackledCharacterBase* Character) override;
	virtual bool ShouldCenterMessages() override;
	virtual float GetMessagesTop() override;
	ATurnBattleManager* FindManager() const;
	void ReadMouse();
	void OfferTooltip(float Left, float Top, float Width, float Height, FString Title, FString Body);
	void DrawTooltip();
	void DrawPhaseLabel(ATurnBattleManager* Manager);
	void DrawHintText(ATurnBattleManager* Manager);
	void DrawTelegraphList(ATurnBattleManager* Manager);
	FVector2D GetHeadScreenPoint(AUnshackledCharacterBase* Character);
	void DrawMemberOverlay(ATurnBattleManager* Manager, int32 MemberIndex);
	void DrawEnemyOverlay(ATurnBattleManager* Manager, int32 EnemyIndex);
	FLinearColor GetEnemyTargetColor(ATurnBattleManager* Manager, int32 EnemyIndex);
	bool IsAllyTargeted(ATurnBattleManager* Manager, int32 MemberIndex);
	void GatherStatusBoxes(ATurnBattleManager* Manager, AUnshackledCharacterBase* Character, int32 MemberIndex, int32 EnemyIndex);
	void GatherModifierBoxes(ATurnBattleManager* Manager, AUnshackledCharacterBase* Character);
	void AddStatusBox(FString Label, FString Title, FString Body, bool bHarmful);
	float DrawStatusBoxRow(float CenterX, float Bottom);
	FString GetSourceDisplayName(ATurnBattleManager* Manager, FName SourceId);
	FString MakeShortLabel(FString Name);
	bool ShouldShowModifier(FStatModifier Modifier);
	FString DescribeModifier(FStatModifier Modifier);
	FString GetStatName(ECharacterStat Stat);
	FString FormatSigned(float Value, bool bPercent);
	void DrawPartyCards(ATurnBattleManager* Manager);
	void DrawPartyCard(ATurnBattleManager* Manager, int32 MemberIndex, float Left, float Top);
	bool IsMenuOpenFor(ATurnBattleManager* Manager, int32 MemberIndex);
	void DrawCommandBubble(ATurnBattleManager* Manager, float CardLeft, float CardTop);
	void DrawMoveSubmenu(ATurnBattleManager* Manager, float Left, float Bottom);
	void DrawItemSubmenu(ATurnBattleManager* Manager, float Left, float Bottom);
	void DrawSubmenuRow(FString Label, float Left, float Top, float Width, bool bSelected, bool bUsable);
	void DrawDetailPanel(FString Title, FString Body, float Left, float Bottom);
	FString GetMoveTooltipText(ATurnBattleManager* Manager, FName EntryName);
	FString GetCommandTooltipText(ATurnBattleManager* Manager, int32 CommandIndex);
	FString GetItemTooltipText(FName ItemId);
	void DrawBattleRetribution(ATurnBattleManager* Manager);
	const FStatusInfoRow* FindStatusRow(FString Key);
	void AddNoteBoxes(FString Note, bool bDefaultHarmful);
	void AddNoteBox(FString Key, FString Value, bool bDefaultHarmful);
	bool DrawBattleLog(ATurnBattleManager* Manager);
	FString GetLogDetails(ATurnBattleManager* Manager, int32 Index);
private:
	float MouseX = -1.0f;
	float MouseY = -1.0f;
	bool bMouseValid = false;
	bool bHasTooltip = false;
	FString TooltipTitle;
	FString TooltipBody;
	TArray<FString> BoxLabels;
	TArray<FString> BoxTitles;
	TArray<FString> BoxBodies;
	TArray<bool> BoxHarmful;
	UPROPERTY()
	UDataTable* StatusTable = nullptr;
};
