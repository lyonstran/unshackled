#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "UnshackledHUD.generated.h"
UCLASS()
class UNSHACKLED_API AUnshackledHUD : public AHUD
{
        GENERATED_BODY()
public:
        virtual void DrawHUD() override;
        void ShowBanner(FString Text, FLinearColor Color, float Duration);
        void ShowPrompt(FString Text, FLinearColor Color);
        void AddMessage(FString Text, FLinearColor Color, float Duration);
        static AUnshackledHUD* FindPlayerHUD(const UObject* WorldContextObject);
        UPROPERTY(EditAnywhere, Category = "Health Bars")
        float BarWidth = 70.0f;
        UPROPERTY(EditAnywhere, Category = "Health Bars")
        float BarHeight = 8.0f;
        UPROPERTY(EditAnywhere, Category = "Health Bars")
        float BarWorldOffset = 90.0f;
        UPROPERTY(EditAnywhere, Category = "Health Bars")
        float ManaBarHeight = 5.0f;
        UPROPERTY(EditAnywhere, Category = "Health Bars")
        float ManaBarGap = 2.0f;
        UPROPERTY(EditAnywhere, Category = "Switch Menu")
        float CardWidth = 110.0f;
        UPROPERTY(EditAnywhere, Category = "Switch Menu")
        float CardHeight = 176.0f;
        UPROPERTY(EditAnywhere, Category = "Switch Menu")
        float CardGap = 14.0f;
        UPROPERTY(EditAnywhere, Category = "Switch Menu")
        float MenuBottomMargin = 40.0f;
        UPROPERTY(EditAnywhere, Category = "Switch Menu")
        float CardBorder = 4.0f;
        UPROPERTY(EditAnywhere, Category = "Banner")
        float BannerScale = 3.0f;
        UPROPERTY(EditAnywhere, Category = "Banner")
        float BannerTopFraction = 0.2f;
        UPROPERTY(EditAnywhere, Category = "Banner")
        float BannerFadeTime = 1.0f;
        UPROPERTY(EditAnywhere, Category = "Prompt")
        float PromptScale = 1.4f;
        UPROPERTY(EditAnywhere, Category = "Prompt")
        float PromptTopFraction = 0.72f;
        UPROPERTY(EditAnywhere, Category = "Prompt")
        float PromptHoldTime = 0.15f;
        UPROPERTY(EditAnywhere, Category = "Messages")
        int32 MaxMessages = 5;
        UPROPERTY(EditAnywhere, Category = "Messages")
        float MessageScale = 1.1f;
        UPROPERTY(EditAnywhere, Category = "Messages")
        float MessageLeftMargin = 24.0f;
        UPROPERTY(EditAnywhere, Category = "Messages")
        float MessageTopMargin = 120.0f;
        UPROPERTY(EditAnywhere, Category = "Messages")
        float MessageLineHeight = 22.0f;
        UPROPERTY(EditAnywhere, Category = "Messages")
        float MessageFadeTime = 0.5f;
        UPROPERTY(EditAnywhere, Category = "Retribution")
        float RetributionStepWidth = 110.0f;
        UPROPERTY(EditAnywhere, Category = "Retribution")
        float RetributionStepHeight = 28.0f;
        UPROPERTY(EditAnywhere, Category = "Retribution")
        float RetributionStepGap = 8.0f;
        UPROPERTY(EditAnywhere, Category = "Retribution")
        float RetributionRightMargin = 24.0f;
        UPROPERTY(EditAnywhere, Category = "Retribution")
        float RetributionBottomMargin = 24.0f;
        UPROPERTY(EditAnywhere, Category = "Game Menu")
        float MenuTopFraction = 0.3f;
        UPROPERTY(EditAnywhere, Category = "Game Menu")
        float MenuTitleScale = 2.4f;
        UPROPERTY(EditAnywhere, Category = "Game Menu")
        float MenuOptionScale = 1.5f;
        UPROPERTY(EditAnywhere, Category = "Game Menu")
        float MenuHintScale = 1.0f;
        UPROPERTY(EditAnywhere, Category = "Game Menu")
        float MenuRowHeight = 36.0f;
        UPROPERTY(EditAnywhere, Category = "Game Menu")
        float MenuPanelWidth = 360.0f;
        UPROPERTY(EditAnywhere, Category = "Game Menu")
        float MenuBackdropAlpha = 0.65f;
        UPROPERTY(EditAnywhere, Category = "Item Menu")
        float ItemMenuTopFraction = 0.12f;
        UPROPERTY(EditAnywhere, Category = "Item Menu")
        float ItemMenuRowHeight = 26.0f;
        UPROPERTY(EditAnywhere, Category = "Item Menu")
        int32 ItemMenuVisibleRows = 12;
        UPROPERTY(EditAnywhere, Category = "Item Menu")
        float ItemMenuPanelWidth = 420.0f;
        UPROPERTY(EditAnywhere, Category = "Character Info")
        float InfoTopFraction = 0.06f;
        UPROPERTY(EditAnywhere, Category = "Character Info")
        float InfoPanelMaxWidth = 1100.0f;
        UPROPERTY(EditAnywhere, Category = "Character Info")
        float InfoListWidth = 300.0f;
        UPROPERTY(EditAnywhere, Category = "Character Info")
        float InfoRowHeight = 24.0f;
        UPROPERTY(EditAnywhere, Category = "Character Info")
        int32 InfoVisibleRows = 14;
        UPROPERTY(EditAnywhere, Category = "Character Info")
        float InfoTextScale = 1.1f;
        UPROPERTY(EditAnywhere, Category = "Character Info")
        float InfoPortraitSize = 96.0f;
        UPROPERTY(EditAnywhere, Category = "Character Info")
        float InfoBackdropAlpha = 0.88f;
        UPROPERTY(EditAnywhere, Category = "Dialogue")
        float DialogueMargin = 40.0f;
        UPROPERTY(EditAnywhere, Category = "Dialogue")
        float DialogueBoxHeight = 180.0f;
        UPROPERTY(EditAnywhere, Category = "Dialogue")
        float DialogueTextScale = 1.35f;
        UPROPERTY(EditAnywhere, Category = "Dialogue")
        float DialogueSpeakerScale = 1.6f;
        UPROPERTY(EditAnywhere, Category = "Dialogue")
        float TutorialPanelWidth = 640.0f;
        UPROPERTY(EditAnywhere, Category = "Dialogue")
        float TutorialTopFraction = 0.18f;
        UPROPERTY(EditAnywhere, Category = "Dialogue")
        float CrawlTextScale = 1.6f;
        UPROPERTY(EditAnywhere, Category = "Dialogue")
        float CrawlWidthFraction = 0.6f;
        UPROPERTY(EditAnywhere, Category = "Dialogue")
        float TitleTextScale = 4.0f;
protected:
        virtual void DrawExtraHUD();
        void DrawDialogue();
        void DrawDialogueBox(class UDialogueComponent* Dialogue);
        void DrawDialogueChoices(class UDialogueComponent* Dialogue, float BoxTop);
        void DrawTutorialPanel(class UDialogueComponent* Dialogue);
        void DrawCrawl(class UDialogueComponent* Dialogue);
        TArray<FString> WrapParagraphs(FString Text, float MaxWidth, float Scale);
        void DrawTitleCard(class UDialogueComponent* Dialogue);
        void DrawBlackout(class UDialogueComponent* Dialogue);
        void DrawDialogueHint(class UDialogueComponent* Dialogue);
        void DrawRevealedLines(TArray<FString> Lines, int32 VisibleCount, float Left, float Top, float Scale, FLinearColor Color);
        TArray<FString> WrapText(FString Text, float MaxWidth, float Scale);
        float GetLineHeight(float Scale);
        void DrawGameMenu();
        void DrawItemMenu();
        float DrawItemMenuRows(class UItemMenuComponent* ItemMenu, float CenterX, float Top);
        void DrawItemMemberRow(class UItemMenuComponent* ItemMenu, float CenterX, float Top);
        void DrawPartyStats(class UItemMenuComponent* ItemMenu, float CenterX, float Top);
        void DrawCharacterInfo();
        void DrawInfoTabs(class UCharacterInfoComponent* Info, float CenterX, float Top);
        float DrawInfoMemberHeader(class UCharacterInfoComponent* Info, float Left, float Top);
        void DrawInfoList(class UCharacterInfoComponent* Info, float Left, float Top);
        void DrawInfoDetails(class UCharacterInfoComponent* Info, float Left, float Top, float Width);
        void DrawInfoText(FString Text, FLinearColor Color, float Left, float Top, float Scale);
        FString GetInfoSectionName(bool bTurnBased);
        FLinearColor GetInfoSectionColor(bool bTurnBased);
        void DrawMenuRows(class UGameMenuComponent* GameMenu, float CenterX, float Top);
        void DrawConfirmRows(class UGameMenuComponent* GameMenu, float CenterX, float Top);
        void DrawMenuRow(FString Label, float CenterX, float Top, bool bSelected, bool bEnabled);
        void DrawMenuText(FString Text, FLinearColor Color, float CenterX, float Top, float Scale);
        void DrawHealthBar(class AUnshackledCharacterBase* Character);
        void DrawManaBar(class AUnshackledCharacterBase* Character);
        void DrawGroundedTag(class APartyMemberCharacter* Member);
        void DrawSwitchMenu();
        void DrawRetributionTracker();
        void DrawBanner();
        void DrawPrompt();
        void DrawMessages();
        void RemoveExpiredMessages();
        void DrawSwitchCard(class APartyMemberCharacter* Member, float Left, float Top, bool bSelected, bool bChoosable);
        void DrawCardStatusText(class APartyMemberCharacter* Member, float Left, float TextTop);
private:
        FString BannerText;
        FLinearColor BannerColor = FLinearColor::White;
        float BannerEndTime = 0.0f;
        FString PromptText;
        FLinearColor PromptColor = FLinearColor::White;
        float PromptEndTime = 0.0f;
        TArray<FString> MessageTexts;
        TArray<FLinearColor> MessageColors;
        TArray<float> MessageEndTimes;
};
