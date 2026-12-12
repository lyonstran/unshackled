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
        float MenuBottomMargin = 175.0f;
        UPROPERTY(EditAnywhere, Category = "Switch Menu")
        float CardBorder = 4.0f;
        UPROPERTY(EditAnywhere, Category = "Banner")
        float BannerScale = 3.0f;
        UPROPERTY(EditAnywhere, Category = "Banner")
        float BannerTopFraction = 0.2f;
        UPROPERTY(EditAnywhere, Category = "Banner")
        float BannerFadeTime = 1.0f;
        UPROPERTY(EditAnywhere, Category = "Banner")
        float BannerPadding = 28.0f;
        UPROPERTY(EditAnywhere, Category = "Banner")
        float BannerStripeHeight = 6.0f;
        UPROPERTY(EditAnywhere, Category = "Prompt")
        float PromptScale = 1.4f;
        UPROPERTY(EditAnywhere, Category = "Prompt")
        float PromptTopFraction = 0.72f;
        UPROPERTY(EditAnywhere, Category = "Prompt")
        float PromptHoldTime = 0.15f;
        UPROPERTY(EditAnywhere, Category = "Prompt")
        float PromptPadding = 12.0f;
        UPROPERTY(EditAnywhere, Category = "Messages")
        int32 MaxMessages = 5;
        UPROPERTY(EditAnywhere, Category = "Messages")
        float MessageScale = 1.1f;
        UPROPERTY(EditAnywhere, Category = "Messages")
        float MessageSideMargin = 16.0f;
        UPROPERTY(EditAnywhere, Category = "Messages")
        float MessageTopMargin = 16.0f;
        UPROPERTY(EditAnywhere, Category = "Messages")
        float MessageGap = 6.0f;
        UPROPERTY(EditAnywhere, Category = "Messages")
        float MessageMaxWidth = 460.0f;
        UPROPERTY(EditAnywhere, Category = "Messages")
        float MessagePadding = 8.0f;
        UPROPERTY(EditAnywhere, Category = "Messages")
        float MessageStripeWidth = 6.0f;
        UPROPERTY(EditAnywhere, Category = "Messages")
        float MessageFadeInTime = 0.15f;
        UPROPERTY(EditAnywhere, Category = "Messages")
        float MessageFadeTime = 0.5f;
        UPROPERTY(EditAnywhere, Category = "Retribution")
        float RetributionPortraitSize = 50.0f;
        UPROPERTY(EditAnywhere, Category = "Retribution")
        float RetributionLinkLength = 26.0f;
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
        float MenuQuestionScale = 1.5f;
        UPROPERTY(EditAnywhere, Category = "Game Menu")
        float MenuRowHeight = 36.0f;
        UPROPERTY(EditAnywhere, Category = "Game Menu")
        float MenuPanelWidth = 360.0f;
        UPROPERTY(EditAnywhere, Category = "Game Menu")
        float MenuBackdropAlpha = 0.65f;
        UPROPERTY(EditAnywhere, Category = "Item Menu")
        float ItemMenuTopFraction = 0.1f;
        UPROPERTY(EditAnywhere, Category = "Item Menu")
        float ItemMenuRowHeight = 28.0f;
        UPROPERTY(EditAnywhere, Category = "Item Menu")
        float ItemMenuPanelWidth = 420.0f;
        UPROPERTY(EditAnywhere, Category = "Item Menu")
        float ItemSidePanelWidth = 460.0f;
        UPROPERTY(EditAnywhere, Category = "Item Menu")
        float ItemMenuGap = 40.0f;
        UPROPERTY(EditAnywhere, Category = "UI Style")
        FLinearColor UiPanelColor = FLinearColor(0.86f, 0.86f, 0.86f, 0.95f);
        UPROPERTY(EditAnywhere, Category = "UI Style")
        FLinearColor UiBorderColor = FLinearColor(0.04f, 0.04f, 0.04f, 1.0f);
        UPROPERTY(EditAnywhere, Category = "UI Style")
        FLinearColor UiTextColor = FLinearColor(0.08f, 0.08f, 0.08f, 1.0f);
        UPROPERTY(EditAnywhere, Category = "UI Style")
        FLinearColor UiMutedTextColor = FLinearColor(0.42f, 0.42f, 0.42f, 1.0f);
        UPROPERTY(EditAnywhere, Category = "UI Style")
        FLinearColor UiHighlightColor = FLinearColor(1.0f, 0.75f, 0.1f, 1.0f);
        UPROPERTY(EditAnywhere, Category = "UI Style")
        FLinearColor UiSelectedFillColor = FLinearColor(1.0f, 0.9f, 0.55f, 1.0f);
        UPROPERTY(EditAnywhere, Category = "UI Style")
        FLinearColor UiBarBackColor = FLinearColor(0.55f, 0.55f, 0.55f, 1.0f);
        UPROPERTY(EditAnywhere, Category = "UI Style")
        FLinearColor UiHealthColor = FLinearColor(0.3f, 0.72f, 0.32f, 1.0f);
        UPROPERTY(EditAnywhere, Category = "UI Style")
        FLinearColor UiManaColor = FLinearColor(0.3f, 0.52f, 0.95f, 1.0f);
        UPROPERTY(EditAnywhere, Category = "UI Style")
        FLinearColor UiDownColor = FLinearColor(0.75f, 0.12f, 0.12f, 1.0f);
        UPROPERTY(EditAnywhere, Category = "UI Style")
        float UiBorderThickness = 3.0f;
        UPROPERTY(EditAnywhere, Category = "Overworld UI")
        bool bShowPartyWorldBars = false;
        UPROPERTY(EditAnywhere, Category = "Overworld UI")
        float WavePanelLeft = 16.0f;
        UPROPERTY(EditAnywhere, Category = "Overworld UI")
        float WavePanelTop = 14.0f;
        UPROPERTY(EditAnywhere, Category = "Overworld UI")
        float PartyPanelTop = 210.0f;
        UPROPERTY(EditAnywhere, Category = "Overworld UI")
        float PartyPanelWidth = 230.0f;
        UPROPERTY(EditAnywhere, Category = "Overworld UI")
        float PartyRowHeight = 56.0f;
        UPROPERTY(EditAnywhere, Category = "Overworld UI")
        float BottomPanelWidth = 560.0f;
        UPROPERTY(EditAnywhere, Category = "Overworld UI")
        float BottomPanelHeight = 132.0f;
        UPROPERTY(EditAnywhere, Category = "Overworld UI")
        float BottomPanelMargin = 10.0f;
        UPROPERTY(EditAnywhere, Category = "Overworld UI")
        float BottomPortraitSize = 104.0f;
        UPROPERTY(EditAnywhere, Category = "Overworld UI")
        float KeyHintWidth = 100.0f;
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
        float CrawlTextScale = 3.0f;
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
        void DrawBox(FLinearColor BorderColor, FLinearColor FillColor, float Left, float Top, float Width, float Height);
        void DrawPanel(float Left, float Top, float Width, float Height);
        void DrawPanelText(FString Text, FLinearColor Color, float Left, float Top, float Scale);
        void DrawPanelTextCentered(FString Text, FLinearColor Color, float CenterX, float Top, float Scale);
        void DrawShadowedText(FString Text, FLinearColor Color, float Left, float Top, float Scale);
        void DrawResourceBar(float Left, float Top, float Width, float Height, float Current, float Max, FLinearColor FillColor, bool bShowNumbers);
        void DrawPortraitBox(class UTexture2D* Portrait, float Left, float Top, float Size, FLinearColor BorderColor);
        float DrawTextPanel(FString Title, TArray<FString> Bullets, float Left, float Top, float Width, float MinHeight);
        void DrawScreenHint(FString Hint, FString Status);
        FString GetMemberStatusText(class APartyMemberCharacter* Member);
        FLinearColor GetMemberStatusColor(class APartyMemberCharacter* Member);
        virtual bool ShouldDrawWorldBars(class AUnshackledCharacterBase* Character);
        void DrawOrderChain(TArray<class APartyMemberCharacter*> Members, int32 Progress, bool bFailed, bool bDone, FString Label);
        void DrawOverworldPanels();
        void DrawWavePanel();
        void DrawPartyPanel(class AUnshackledPlayerController* MyController);
        void DrawPartyPanelRow(class APartyMemberCharacter* Member, float Left, float Top, float Width, bool bLeader);
        void DrawLeaderPanel(class APartyMemberCharacter* Leader);
        void DrawAbilityBox(FString KeyLabel, float Left, float Top, float Width, float Height, float CooldownFraction, bool bEnoughMana);
        void DrawKeyHint(FString KeyLabel, FString Caption, float Left, float Top);
        void DrawRetributionBar(class AUnshackledPlayerController* MyController);
        void DrawItemMenu();
        void DrawItemView(class UItemMenuComponent* ItemMenu);
        void DrawArtifactView(class UItemMenuComponent* ItemMenu);
        void DrawEntryRows(class UItemMenuComponent* ItemMenu, float Left, float Top, float Width, float Height);
        void DrawItemPartyPanel(class UItemMenuComponent* ItemMenu, float Left, float Top, float Width);
        TArray<FString> GetEquippedArtifactNames();
        TArray<FString> GetEquippedArtifactEffects();
        void DrawCharacterInfo();
        void DrawInfoTabs(class UCharacterInfoComponent* Info, float CenterX, float Top);
        float DrawInfoMemberHeader(class UCharacterInfoComponent* Info, float Left, float Top, float Width);
        void DrawInfoList(class UCharacterInfoComponent* Info, float Left, float Top, float Width, float Bottom);
        void DrawInfoDetails(class UCharacterInfoComponent* Info, float Left, float Top, float Width);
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
        void DrawBanner();
        void DrawPrompt();
        void DrawMessages();
        void RemoveExpiredMessages();
        float DrawMessageCard(int32 Index, float Top, float Now);
        float GetMessageAlpha(int32 Index, float Now);
        void DrawFadedPanel(float Left, float Top, float Width, float Height, float Alpha);
        FLinearColor FadeColor(FLinearColor Color, float Alpha);
        virtual bool ShouldCenterMessages();
        virtual float GetMessagesTop();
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
        TArray<float> MessageStartTimes;
        TArray<float> MessageEndTimes;
};
