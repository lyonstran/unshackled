#include "UI/UnshackledHUD.h"
#include "Characters/UnshackledCharacterBase.h"
#include "Characters/PartyMemberCharacter.h"
#include "Player/UnshackledPlayerController.h"
#include "Components/HealthComponent.h"
#include "Components/StatsComponent.h"
#include "Components/RetributionComponent.h"
#include "Components/GameMenuComponent.h"
#include "Components/ItemMenuComponent.h"
#include "Components/CharacterInfoComponent.h"
#include "Components/DialogueComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
void AUnshackledHUD::DrawHUD()
{
        Super::DrawHUD();
        for (TActorIterator<AUnshackledCharacterBase> It(GetWorld()); It; ++It)
        {
                AUnshackledCharacterBase* Character = *It;
                bool bShowBars = false;
                if (Character != nullptr)
                {
                        if (!Character->IsHidden())
                        {
                                bShowBars = ShouldDrawWorldBars(Character);
                        }
                }
                if (bShowBars)
                {
                        DrawHealthBar(Character);
                        DrawManaBar(Character);
                        APartyMemberCharacter* PartyMember = Cast<APartyMemberCharacter>(Character);
                        if (PartyMember != nullptr)
                        {
                                DrawGroundedTag(PartyMember);
                        }
                }
        }
        DrawOverworldPanels();
        DrawSwitchMenu();
        DrawMessages();
        DrawPrompt();
        DrawBanner();
        DrawExtraHUD();
        DrawItemMenu();
        DrawCharacterInfo();
        DrawGameMenu();
        DrawDialogue();
}
void AUnshackledHUD::DrawDialogue()
{
        APlayerController* OwningController = GetOwningPlayerController();
        if (OwningController == nullptr)
        {
                return;
        }
        UDialogueComponent* Dialogue = OwningController->FindComponentByClass<UDialogueComponent>();
        if (Dialogue == nullptr)
        {
                return;
        }
        if (!Dialogue->IsPlaying())
        {
                return;
        }
        EDialogueLineKind Kind = Dialogue->GetKind();
        if (Kind == EDialogueLineKind::Crawl)
        {
                DrawCrawl(Dialogue);
                DrawDialogueHint(Dialogue);
                return;
        }
        if (Kind == EDialogueLineKind::Title)
        {
                DrawTitleCard(Dialogue);
                if (Dialogue->GetTitleAlpha() >= 1.0f)
                {
                        DrawDialogueHint(Dialogue);
                }
                return;
        }
        if (Kind == EDialogueLineKind::Tutorial)
        {
                DrawTutorialPanel(Dialogue);
                DrawDialogueHint(Dialogue);
                return;
        }
        DrawDialogueBox(Dialogue);
        DrawDialogueHint(Dialogue);
        DrawBlackout(Dialogue);
}
void AUnshackledHUD::DrawBlackout(UDialogueComponent* Dialogue)
{
        float Alpha = Dialogue->GetBlackoutAlpha();
        if (Alpha <= 0.0f)
        {
                return;
        }
        DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, Alpha), 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY);
}
void AUnshackledHUD::DrawTitleCard(UDialogueComponent* Dialogue)
{
        float Alpha = Dialogue->GetTitleAlpha();
        DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, Alpha), 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY);
        if (Alpha < 1.0f)
        {
                return;
        }
        float CenterX = Canvas->SizeX / 2.0f;
        float TextTop = (Canvas->SizeY - GetLineHeight(TitleTextScale)) / 2.0f;
        FLinearColor TitleColor = FLinearColor(1.0f, 0.85f, 0.4f, 1.0f);
        DrawMenuText(Dialogue->GetCurrentFullText(), TitleColor, CenterX, TextTop, TitleTextScale);
}
TArray<FString> AUnshackledHUD::WrapParagraphs(FString Text, float MaxWidth, float Scale)
{
        TArray<FString> AllLines;
        TArray<FString> Paragraphs;
        Text.ParseIntoArray(Paragraphs, TEXT("|"), false);
        for (int32 i = 0; i < Paragraphs.Num(); i++)
        {
                TArray<FString> Wrapped = WrapText(Paragraphs[i], MaxWidth, Scale);
                if (Wrapped.Num() == 0)
                {
                        AllLines.Add(TEXT(""));
                }
                for (int32 j = 0; j < Wrapped.Num(); j++)
                {
                        AllLines.Add(Wrapped[j]);
                }
        }
        return AllLines;
}
float AUnshackledHUD::GetLineHeight(float Scale)
{
        float TextWidth = 0.0f;
        float TextHeight = 0.0f;
        GetTextSize(TEXT("Ag"), TextWidth, TextHeight, nullptr, Scale);
        return TextHeight * 1.25f;
}
TArray<FString> AUnshackledHUD::WrapText(FString Text, float MaxWidth, float Scale)
{
        TArray<FString> Lines;
        TArray<FString> Words;
        Text.ParseIntoArray(Words, TEXT(" "), true);
        FString CurrentLine = TEXT("");
        for (int32 i = 0; i < Words.Num(); i++)
        {
                FString Candidate = Words[i];
                if (!CurrentLine.IsEmpty())
                {
                        Candidate = CurrentLine + TEXT(" ") + Words[i];
                }
                float CandidateWidth = 0.0f;
                float CandidateHeight = 0.0f;
                GetTextSize(Candidate, CandidateWidth, CandidateHeight, nullptr, Scale);
                if (CandidateWidth <= MaxWidth)
                {
                        CurrentLine = Candidate;
                }
                else
                {
                        if (CurrentLine.IsEmpty())
                        {
                                Lines.Add(Candidate);
                        }
                        else
                        {
                                Lines.Add(CurrentLine);
                                CurrentLine = Words[i];
                        }
                }
        }
        if (!CurrentLine.IsEmpty())
        {
                Lines.Add(CurrentLine);
        }
        return Lines;
}
void AUnshackledHUD::DrawRevealedLines(TArray<FString> Lines, int32 VisibleCount, float Left, float Top, float Scale, FLinearColor Color)
{
        float LineHeight = GetLineHeight(Scale);
        int32 Remaining = VisibleCount;
        for (int32 i = 0; i < Lines.Num(); i++)
        {
                if (Remaining <= 0)
                {
                        return;
                }
                FString LineText = Lines[i];
                if (Remaining < LineText.Len())
                {
                        LineText = LineText.Left(Remaining);
                }
                float LineTop = Top + (LineHeight * i);
                DrawText(LineText, FLinearColor::Black, Left + 2.0f, LineTop + 2.0f, nullptr, Scale);
                DrawText(LineText, Color, Left, LineTop, nullptr, Scale);
                Remaining = Remaining - (Lines[i].Len() + 1);
        }
}
void AUnshackledHUD::DrawDialogueBox(UDialogueComponent* Dialogue)
{
        float BoxLeft = DialogueMargin;
        float BoxWidth = Canvas->SizeX - (DialogueMargin * 2.0f);
        float BoxTop = Canvas->SizeY - DialogueMargin - DialogueBoxHeight;
        FLinearColor PanelColor = FLinearColor(0.03f, 0.03f, 0.06f, 0.9f);
        FLinearColor TrimColor = FLinearColor(1.0f, 0.85f, 0.2f, 0.8f);
        DrawRect(PanelColor, BoxLeft, BoxTop, BoxWidth, DialogueBoxHeight);
        DrawRect(TrimColor, BoxLeft, BoxTop, BoxWidth, 3.0f);
        float TextLeft = BoxLeft + 24.0f;
        UTexture2D* Portrait = Dialogue->GetPortrait();
        if (Portrait != nullptr)
        {
                float PortraitSize = DialogueBoxHeight - 24.0f;
                DrawTexture(Portrait, BoxLeft + 12.0f, BoxTop + 12.0f, PortraitSize, PortraitSize, 0.0f, 0.0f, 1.0f, 1.0f);
                TextLeft = BoxLeft + PortraitSize + 32.0f;
        }
        float TextTop = BoxTop + 16.0f;
        FString Speaker = Dialogue->GetSpeaker();
        FLinearColor TextColor = FLinearColor::White;
        if (Dialogue->GetKind() == EDialogueLineKind::Narration)
        {
                TextColor = FLinearColor(0.7f, 0.75f, 0.85f, 1.0f);
        }
        else
        {
                if (!Speaker.IsEmpty())
                {
                        DrawText(Speaker, FLinearColor::Black, TextLeft + 2.0f, TextTop + 2.0f, nullptr, DialogueSpeakerScale);
                        DrawText(Speaker, TrimColor, TextLeft, TextTop, nullptr, DialogueSpeakerScale);
                        TextTop = TextTop + GetLineHeight(DialogueSpeakerScale) + 4.0f;
                }
        }
        float TextWidth = (BoxLeft + BoxWidth - 24.0f) - TextLeft;
        TArray<FString> Lines = WrapText(Dialogue->GetCurrentFullText(), TextWidth, DialogueTextScale);
        int32 VisibleCount = Dialogue->GetVisibleText().Len();
        DrawRevealedLines(Lines, VisibleCount, TextLeft, TextTop, DialogueTextScale, TextColor);
        if (Dialogue->AreChoicesShown())
        {
                DrawDialogueChoices(Dialogue, BoxTop);
        }
}
void AUnshackledHUD::DrawDialogueChoices(UDialogueComponent* Dialogue, float BoxTop)
{
        int32 Count = Dialogue->GetChoiceCount();
        float CenterX = Canvas->SizeX / 2.0f;
        float ChoicesHeight = MenuRowHeight * Count;
        float ChoicesTop = BoxTop - ChoicesHeight - 16.0f;
        float PanelWidth = MenuPanelWidth + 80.0f;
        FLinearColor PanelColor = FLinearColor(0.03f, 0.03f, 0.06f, 0.9f);
        DrawRect(PanelColor, CenterX - (PanelWidth / 2.0f), ChoicesTop - 8.0f, PanelWidth, ChoicesHeight + 8.0f);
        int32 Selected = Dialogue->GetSelectedChoice();
        for (int32 i = 0; i < Count; i++)
        {
                bool bSelected = false;
                if (i == Selected)
                {
                        bSelected = true;
                }
                float RowTop = ChoicesTop + (MenuRowHeight * i);
                DrawMenuRow(Dialogue->GetChoiceLabel(i), CenterX, RowTop, bSelected, true);
        }
}
void AUnshackledHUD::DrawTutorialPanel(UDialogueComponent* Dialogue)
{
        float PanelWidth = TutorialPanelWidth;
        float MaxWidth = Canvas->SizeX - (DialogueMargin * 2.0f);
        if (PanelWidth > MaxWidth)
        {
                PanelWidth = MaxWidth;
        }
        float PanelLeft = (Canvas->SizeX - PanelWidth) / 2.0f;
        float PanelTop = Canvas->SizeY * TutorialTopFraction;
        float TextLeft = PanelLeft + 24.0f;
        float TextWidth = PanelWidth - 48.0f;
        TArray<FString> Lines = WrapText(Dialogue->GetCurrentFullText(), TextWidth, DialogueTextScale);
        float HeaderHeight = GetLineHeight(DialogueSpeakerScale) + 8.0f;
        float PanelHeight = 32.0f + HeaderHeight + (GetLineHeight(DialogueTextScale) * Lines.Num());
        FLinearColor PanelColor = FLinearColor(0.02f, 0.06f, 0.08f, 0.92f);
        FLinearColor TrimColor = FLinearColor(0.3f, 0.9f, 1.0f, 0.9f);
        DrawRect(PanelColor, PanelLeft, PanelTop, PanelWidth, PanelHeight);
        DrawRect(TrimColor, PanelLeft, PanelTop, PanelWidth, 3.0f);
        FString Header = Dialogue->GetSpeaker();
        if (Header.IsEmpty())
        {
                Header = TEXT("Tutorial");
        }
        float TextTop = PanelTop + 16.0f;
        DrawText(Header, TrimColor, TextLeft, TextTop, nullptr, DialogueSpeakerScale);
        TextTop = TextTop + HeaderHeight;
        int32 VisibleCount = Dialogue->GetVisibleText().Len();
        DrawRevealedLines(Lines, VisibleCount, TextLeft, TextTop, DialogueTextScale, FLinearColor::White);
}
void AUnshackledHUD::DrawCrawl(UDialogueComponent* Dialogue)
{
        DrawRect(FLinearColor::Black, 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY);
        float CrawlWidth = Canvas->SizeX * CrawlWidthFraction;
        TArray<FString> Lines = WrapParagraphs(Dialogue->GetCurrentFullText(), CrawlWidth, CrawlTextScale);
        float LineHeight = GetLineHeight(CrawlTextScale);
        float TotalHeight = LineHeight * Lines.Num();
        Dialogue->SetCrawlTravel(Canvas->SizeY + TotalHeight);
        float FirstTop = Canvas->SizeY - Dialogue->GetCrawlOffset();
        float CenterX = Canvas->SizeX / 2.0f;
        FLinearColor CrawlColor = FLinearColor(1.0f, 0.85f, 0.4f, 1.0f);
        for (int32 i = 0; i < Lines.Num(); i++)
        {
                float LineTop = FirstTop + (LineHeight * i);
                if (LineTop > -LineHeight)
                {
                        if (LineTop < Canvas->SizeY)
                        {
                                DrawMenuText(Lines[i], CrawlColor, CenterX, LineTop, CrawlTextScale);
                        }
                }
        }
}
void AUnshackledHUD::DrawDialogueHint(UDialogueComponent* Dialogue)
{
        FString Hint = TEXT("Space / A: next");
        if (Dialogue->AreChoicesShown())
        {
                Hint = TEXT("Arrows / D-pad: choose     Space / A: confirm");
        }
        if (Dialogue->GetKind() == EDialogueLineKind::Crawl)
        {
                Hint = TEXT("Space / A: continue");
        }
        if (Dialogue->CanSkip())
        {
                Hint = Hint + TEXT("     Esc / B: skip");
        }
        float CenterX = Canvas->SizeX / 2.0f;
        float HintTop = Canvas->SizeY - (DialogueMargin * 0.75f);
        FLinearColor HintColor = FLinearColor(0.75f, 0.75f, 0.75f, 1.0f);
        DrawMenuText(Hint, HintColor, CenterX, HintTop, MenuHintScale);
}
AUnshackledHUD* AUnshackledHUD::FindPlayerHUD(const UObject* WorldContextObject)
{
        APlayerController* PlayerController = UGameplayStatics::GetPlayerController(WorldContextObject, 0);
        if (PlayerController == nullptr)
        {
                return nullptr;
        }
        AUnshackledHUD* Hud = Cast<AUnshackledHUD>(PlayerController->GetHUD());
        return Hud;
}
void AUnshackledHUD::ShowPrompt(FString Text, FLinearColor Color)
{
        PromptText = Text;
        PromptColor = Color;
        PromptEndTime = GetWorld()->GetRealTimeSeconds() + PromptHoldTime;
}
void AUnshackledHUD::DrawPrompt()
{
        float TimeLeft = PromptEndTime - GetWorld()->GetRealTimeSeconds();
        if (TimeLeft <= 0.0f)
        {
                return;
        }
        float TextWidth = 0.0f;
        float TextHeight = 0.0f;
        GetTextSize(PromptText, TextWidth, TextHeight, nullptr, PromptScale);
        float PromptWidth = TextWidth + (PromptPadding * 2.0f) + MessageStripeWidth;
        float PromptHeight = TextHeight + PromptPadding;
        float PromptLeft = (Canvas->SizeX - PromptWidth) / 2.0f;
        float PromptTop = Canvas->SizeY * PromptTopFraction;
        DrawPanel(PromptLeft, PromptTop, PromptWidth, PromptHeight);
        DrawRect(PromptColor, PromptLeft, PromptTop, MessageStripeWidth, PromptHeight);
        float TextLeft = PromptLeft + MessageStripeWidth + PromptPadding;
        float TextTop = PromptTop + (PromptPadding / 2.0f);
        DrawText(PromptText, UiTextColor, TextLeft, TextTop, nullptr, PromptScale);
}
void AUnshackledHUD::AddMessage(FString Text, FLinearColor Color, float Duration)
{
        float Now = GetWorld()->GetRealTimeSeconds();
        float EndTime = Now + Duration;
        MessageTexts.Add(Text);
        MessageColors.Add(Color);
        MessageStartTimes.Add(Now);
        MessageEndTimes.Add(EndTime);
        while (MessageTexts.Num() > MaxMessages)
        {
                MessageTexts.RemoveAt(0);
                MessageColors.RemoveAt(0);
                MessageStartTimes.RemoveAt(0);
                MessageEndTimes.RemoveAt(0);
        }
}
void AUnshackledHUD::RemoveExpiredMessages()
{
        float Now = GetWorld()->GetRealTimeSeconds();
        TArray<FString> KeptTexts;
        TArray<FLinearColor> KeptColors;
        TArray<float> KeptStartTimes;
        TArray<float> KeptEndTimes;
        for (int32 i = 0; i < MessageTexts.Num(); i++)
        {
                if (MessageEndTimes[i] > Now)
                {
                        KeptTexts.Add(MessageTexts[i]);
                        KeptColors.Add(MessageColors[i]);
                        KeptStartTimes.Add(MessageStartTimes[i]);
                        KeptEndTimes.Add(MessageEndTimes[i]);
                }
        }
        MessageTexts = KeptTexts;
        MessageColors = KeptColors;
        MessageStartTimes = KeptStartTimes;
        MessageEndTimes = KeptEndTimes;
}
void AUnshackledHUD::DrawMessages()
{
        RemoveExpiredMessages();
        float Now = GetWorld()->GetRealTimeSeconds();
        float ToastTop = GetMessagesTop();
        for (int32 i = 0; i < MessageTexts.Num(); i++)
        {
                float ToastHeight = DrawMessageCard(i, ToastTop, Now);
                ToastTop = ToastTop + ToastHeight + MessageGap + (UiBorderThickness * 2.0f);
        }
}
float AUnshackledHUD::DrawMessageCard(int32 Index, float Top, float Now)
{
        float Alpha = GetMessageAlpha(Index, Now);
        float TextOffset = MessageStripeWidth + MessagePadding;
        float MaxTextWidth = MessageMaxWidth - TextOffset - MessagePadding;
        TArray<FString> Lines = WrapText(MessageTexts[Index], MaxTextWidth, MessageScale);
        float LineHeight = GetLineHeight(MessageScale);
        float WidestLine = 0.0f;
        for (int32 i = 0; i < Lines.Num(); i++)
        {
                float LineWidth = 0.0f;
                float LineTextHeight = 0.0f;
                GetTextSize(Lines[i], LineWidth, LineTextHeight, nullptr, MessageScale);
                if (LineWidth > WidestLine)
                {
                        WidestLine = LineWidth;
                }
        }
        float ToastWidth = WidestLine + TextOffset + MessagePadding;
        float ToastHeight = (LineHeight * Lines.Num()) + (MessagePadding * 2.0f);
        float ToastLeft = Canvas->SizeX - MessageSideMargin - ToastWidth;
        if (ShouldCenterMessages())
        {
                ToastLeft = (Canvas->SizeX - ToastWidth) / 2.0f;
        }
        DrawFadedPanel(ToastLeft, Top, ToastWidth, ToastHeight, Alpha);
        FLinearColor StripeColor = FadeColor(MessageColors[Index], Alpha);
        DrawRect(StripeColor, ToastLeft, Top, MessageStripeWidth, ToastHeight);
        FLinearColor TextColor = FadeColor(UiTextColor, Alpha);
        for (int32 i = 0; i < Lines.Num(); i++)
        {
                float LineTop = Top + MessagePadding + (LineHeight * i);
                DrawText(Lines[i], TextColor, ToastLeft + TextOffset, LineTop, nullptr, MessageScale);
        }
        return ToastHeight;
}
float AUnshackledHUD::GetMessageAlpha(int32 Index, float Now)
{
        float Alpha = 1.0f;
        float TimeLeft = MessageEndTimes[Index] - Now;
        if (TimeLeft < MessageFadeTime)
        {
                Alpha = TimeLeft / MessageFadeTime;
        }
        float TimeShown = Now - MessageStartTimes[Index];
        if (TimeShown < MessageFadeInTime)
        {
                float FadeInAlpha = TimeShown / MessageFadeInTime;
                if (FadeInAlpha < Alpha)
                {
                        Alpha = FadeInAlpha;
                }
        }
        if (Alpha < 0.0f)
        {
                Alpha = 0.0f;
        }
        return Alpha;
}
void AUnshackledHUD::DrawFadedPanel(float Left, float Top, float Width, float Height, float Alpha)
{
        float Thickness = UiBorderThickness;
        FLinearColor BorderColor = FadeColor(UiBorderColor, Alpha);
        DrawRect(BorderColor, Left - Thickness, Top - Thickness, Width + (Thickness * 2.0f), Thickness);
        DrawRect(BorderColor, Left - Thickness, Top + Height, Width + (Thickness * 2.0f), Thickness);
        DrawRect(BorderColor, Left - Thickness, Top, Thickness, Height);
        DrawRect(BorderColor, Left + Width, Top, Thickness, Height);
        DrawRect(FadeColor(UiPanelColor, Alpha), Left, Top, Width, Height);
}
FLinearColor AUnshackledHUD::FadeColor(FLinearColor Color, float Alpha)
{
        FLinearColor Result = Color;
        Result.A = Color.A * Alpha;
        return Result;
}
bool AUnshackledHUD::ShouldCenterMessages()
{
        return false;
}
float AUnshackledHUD::GetMessagesTop()
{
        return MessageTopMargin;
}
void AUnshackledHUD::ShowBanner(FString Text, FLinearColor Color, float Duration)
{
        BannerText = Text;
        BannerColor = Color;
        BannerEndTime = GetWorld()->GetRealTimeSeconds() + Duration;
}
void AUnshackledHUD::DrawBanner()
{
        float TimeLeft = BannerEndTime - GetWorld()->GetRealTimeSeconds();
        if (TimeLeft <= 0.0f)
        {
                return;
        }
        float Alpha = 1.0f;
        if (TimeLeft < BannerFadeTime)
        {
                Alpha = TimeLeft / BannerFadeTime;
        }
        float TextWidth = 0.0f;
        float TextHeight = 0.0f;
        GetTextSize(BannerText, TextWidth, TextHeight, nullptr, BannerScale);
        float BannerWidth = TextWidth + (BannerPadding * 2.0f);
        float BannerHeight = TextHeight + BannerPadding;
        float BannerLeft = (Canvas->SizeX - BannerWidth) / 2.0f;
        float BannerTop = Canvas->SizeY * BannerTopFraction;
        DrawFadedPanel(BannerLeft, BannerTop, BannerWidth, BannerHeight, Alpha);
        FLinearColor StripeColor = FadeColor(BannerColor, Alpha);
        DrawRect(StripeColor, BannerLeft, BannerTop, BannerWidth, BannerStripeHeight);
        DrawRect(StripeColor, BannerLeft, BannerTop + BannerHeight - BannerStripeHeight, BannerWidth, BannerStripeHeight);
        float TextLeft = BannerLeft + BannerPadding;
        float TextTop = BannerTop + (BannerPadding / 2.0f);
        DrawText(BannerText, FadeColor(UiTextColor, Alpha), TextLeft, TextTop, nullptr, BannerScale);
}
void AUnshackledHUD::DrawHealthBar(AUnshackledCharacterBase* Character)
{
        if (Character->Health->IsDead())
        {
                return;
        }
        float MaxHealth = Character->Health->MaxHealth;
        if (MaxHealth <= 0.0f)
        {
                return;
        }
        float HealthFraction = Character->Health->CurrentHealth / MaxHealth;
        FVector WorldPosition = Character->GetActorLocation() + FVector(BarWorldOffset, 0.0f, 0.0f);
        FVector ScreenPosition = Project(WorldPosition);
        float BarLeft = ScreenPosition.X - (BarWidth / 2.0f);
        float BarTop = ScreenPosition.Y;
        FLinearColor BackColor = FLinearColor(0.05f, 0.05f, 0.05f, 0.8f);
        DrawRect(BackColor, BarLeft, BarTop, BarWidth, BarHeight);
        FLinearColor FrontColor = FLinearColor(0.1f, 0.9f, 0.2f, 1.0f);
        if (Character->bIsEnemy)
        {
                FrontColor = FLinearColor(0.9f, 0.1f, 0.1f, 1.0f);
        }
        DrawRect(FrontColor, BarLeft, BarTop, BarWidth * HealthFraction, BarHeight);
}
void AUnshackledHUD::DrawManaBar(AUnshackledCharacterBase* Character)
{
        if (!Character->Stats->bHasMana)
        {
                return;
        }
        if (Character->Health->IsDead())
        {
                return;
        }
        float MaxMana = Character->Stats->GetFinal(ECharacterStat::MaxMana);
        if (MaxMana <= 0.0f)
        {
                return;
        }
        float ManaFraction = Character->Stats->CurrentMana / MaxMana;
        FVector WorldPosition = Character->GetActorLocation() + FVector(BarWorldOffset, 0.0f, 0.0f);
        FVector ScreenPosition = Project(WorldPosition);
        float BarLeft = ScreenPosition.X - (BarWidth / 2.0f);
        float BarTop = ScreenPosition.Y + BarHeight + ManaBarGap;
        FLinearColor BackColor = FLinearColor(0.05f, 0.05f, 0.05f, 0.8f);
        DrawRect(BackColor, BarLeft, BarTop, BarWidth, ManaBarHeight);
        FLinearColor FrontColor = FLinearColor(0.2f, 0.5f, 1.0f, 1.0f);
        DrawRect(FrontColor, BarLeft, BarTop, BarWidth * ManaFraction, ManaBarHeight);
}
void AUnshackledHUD::DrawGroundedTag(APartyMemberCharacter* Member)
{
        if (!Member->IsGrounded())
        {
                return;
        }
        if (Member->Health->IsDead())
        {
                return;
        }
        FVector WorldPosition = Member->GetActorLocation() + FVector(BarWorldOffset, 0.0f, 0.0f);
        FVector ScreenPosition = Project(WorldPosition);
        FLinearColor GroundedColor = FLinearColor(0.4f, 1.0f, 0.5f, 1.0f);
        DrawText(TEXT("Grounded"), GroundedColor, ScreenPosition.X - 28.0f, ScreenPosition.Y - 18.0f);
}
void AUnshackledHUD::DrawSwitchMenu()
{
        AUnshackledPlayerController* MyController = Cast<AUnshackledPlayerController>(GetOwningPlayerController());
        if (MyController == nullptr)
        {
                return;
        }
        if (!MyController->IsSwitchMenuOpen())
        {
                return;
        }
        int32 PartyCount = MyController->GetPartyCount();
        if (PartyCount <= 0)
        {
                return;
        }
        float TotalWidth = (PartyCount * CardWidth) + ((PartyCount - 1) * CardGap);
        float StartLeft = (Canvas->SizeX - TotalWidth) / 2.0f;
        float CardTop = Canvas->SizeY - CardHeight - MenuBottomMargin;
        FLinearColor TitleColor = FLinearColor(1.0f, 1.0f, 1.0f, 1.0f);
        FString MenuTitle = MyController->GetMenuTitle();
        DrawText(MenuTitle, TitleColor, StartLeft, CardTop - 32.0f, nullptr, 1.4f);
        int32 SelectedIndex = MyController->GetSwitchMenuIndex();
        for (int32 i = 0; i < PartyCount; i++)
        {
                APartyMemberCharacter* Member = MyController->GetPartyMember(i);
                float CardLeft = StartLeft + (i * (CardWidth + CardGap));
                bool bSelected = (i == SelectedIndex);
                bool bChoosable = MyController->CanChooseMember(Member);
                DrawSwitchCard(Member, CardLeft, CardTop, bSelected, bChoosable);
        }
}
void AUnshackledHUD::DrawSwitchCard(APartyMemberCharacter* Member, float Left, float Top, bool bSelected, bool bChoosable)
{
        if (Member == nullptr)
        {
                return;
        }
        FLinearColor BorderColor = UiBorderColor;
        FLinearColor FillColor = UiPanelColor;
        if (bSelected)
        {
                BorderColor = UiHighlightColor;
                FillColor = UiSelectedFillColor;
        }
        DrawRect(BorderColor, Left - CardBorder, Top - CardBorder, CardWidth + (CardBorder * 2.0f), CardHeight + (CardBorder * 2.0f));
        DrawRect(FillColor, Left, Top, CardWidth, CardHeight);
        float PortraitSize = CardWidth - 16.0f;
        DrawPortraitBox(Member->Portrait, Left + 8.0f, Top + 8.0f, PortraitSize, UiBorderColor);
        DrawPanelText(Member->DisplayName, UiTextColor, Left + 8.0f, Top + PortraitSize + 12.0f, 1.0f);
        DrawCardStatusText(Member, Left, Top + PortraitSize + 30.0f);
        float BarLeft = Left + 8.0f;
        float BarWidthInCard = CardWidth - 16.0f;
        float ManaBarTop = Top + CardHeight - 30.0f;
        float HealthBarTop = Top + CardHeight - 17.0f;
        float MaxMana = Member->Stats->GetFinal(ECharacterStat::MaxMana);
        DrawResourceBar(BarLeft, ManaBarTop, BarWidthInCard, 9.0f, Member->Stats->CurrentMana, MaxMana, UiManaColor, false);
        DrawResourceBar(BarLeft, HealthBarTop, BarWidthInCard, 9.0f, Member->Health->CurrentHealth, Member->Health->MaxHealth, UiHealthColor, false);
        bool bDim = false;
        if (Member->Health->IsDead())
        {
                bDim = true;
        }
        if (!bChoosable)
        {
                bDim = true;
        }
        if (bDim)
        {
                FLinearColor DimColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.45f);
                DrawRect(DimColor, Left, Top, CardWidth, CardHeight);
        }
}
void AUnshackledHUD::DrawCardStatusText(APartyMemberCharacter* Member, float Left, float TextTop)
{
        FString StatusText = GetMemberStatusText(Member);
        DrawPanelText(StatusText, GetMemberStatusColor(Member), Left + 8.0f, TextTop, 0.9f);
}
void AUnshackledHUD::DrawExtraHUD()
{
}
void AUnshackledHUD::DrawMenuText(FString Text, FLinearColor Color, float CenterX, float Top, float Scale)
{
        if (Text.IsEmpty())
        {
                return;
        }
        float TextWidth = 0.0f;
        float TextHeight = 0.0f;
        GetTextSize(Text, TextWidth, TextHeight, nullptr, Scale);
        float TextLeft = CenterX - (TextWidth / 2.0f);
        FLinearColor ShadowColor = FLinearColor(0.0f, 0.0f, 0.0f, 1.0f);
        DrawText(Text, ShadowColor, TextLeft + 2.0f, Top + 2.0f, nullptr, Scale);
        DrawText(Text, Color, TextLeft, Top, nullptr, Scale);
}
void AUnshackledHUD::DrawGameMenu()
{
        APlayerController* OwningController = GetOwningPlayerController();
        if (OwningController == nullptr)
        {
                return;
        }
        UGameMenuComponent* GameMenu = OwningController->FindComponentByClass<UGameMenuComponent>();
        if (GameMenu == nullptr)
        {
                return;
        }
        if (!GameMenu->IsOpen())
        {
                return;
        }
        if (GameMenu->Kind == EGameMenuKind::Pause)
        {
                FLinearColor BackdropColor = FLinearColor(0.0f, 0.0f, 0.0f, MenuBackdropAlpha);
                DrawRect(BackdropColor, 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY);
        }
        float CenterX = Canvas->SizeX / 2.0f;
        float Top = Canvas->SizeY * MenuTopFraction;
        DrawMenuText(GameMenu->GetMenuTitle(), FLinearColor::White, CenterX, Top, MenuTitleScale);
        float RowsTop = Top + (MenuRowHeight * 2.0f);
        if (GameMenu->IsConfirming())
        {
                DrawConfirmRows(GameMenu, CenterX, RowsTop);
        }
        else
        {
                DrawMenuRows(GameMenu, CenterX, RowsTop);
        }
        float StatusTop = RowsTop + (MenuRowHeight * 5.0f);
        FLinearColor StatusColor = FLinearColor(0.5f, 1.0f, 0.5f, 1.0f);
        DrawMenuText(GameMenu->GetStatusText(), StatusColor, CenterX, StatusTop, MenuOptionScale);
        float HintTop = Canvas->SizeY - 50.0f;
        FLinearColor HintColor = FLinearColor(0.7f, 0.7f, 0.7f, 1.0f);
        DrawMenuText(TEXT("Arrows / D-pad: move     Space / A: choose     Esc / B: back"), HintColor, CenterX, HintTop, MenuHintScale);
}
void AUnshackledHUD::DrawMenuRows(UGameMenuComponent* GameMenu, float CenterX, float Top)
{
        int32 SelectedIndex = GameMenu->GetSelectedIndex();
        for (int32 i = 0; i < GameMenu->GetOptionCount(); i++)
        {
                float RowTop = Top + (MenuRowHeight * i);
                bool bSelected = false;
                if (i == SelectedIndex)
                {
                        bSelected = true;
                }
                DrawMenuRow(GameMenu->GetOptionLabel(i), CenterX, RowTop, bSelected, GameMenu->IsOptionEnabled(i));
        }
}
void AUnshackledHUD::DrawConfirmRows(UGameMenuComponent* GameMenu, float CenterX, float Top)
{
        FLinearColor QuestionColor = FLinearColor(1.0f, 0.85f, 0.4f, 1.0f);
        DrawMenuText(GameMenu->GetConfirmQuestion(), QuestionColor, CenterX, Top, MenuQuestionScale);
        bool bYesSelected = GameMenu->IsConfirmYesSelected();
        float YesTop = Top + (MenuRowHeight * 1.5f);
        float NoTop = Top + (MenuRowHeight * 2.5f);
        DrawMenuRow(TEXT("Yes"), CenterX, YesTop, bYesSelected, true);
        DrawMenuRow(TEXT("No"), CenterX, NoTop, !bYesSelected, true);
}
void AUnshackledHUD::DrawMenuRow(FString Label, float CenterX, float Top, bool bSelected, bool bEnabled)
{
        FLinearColor TextColor = FLinearColor::White;
        if (!bEnabled)
        {
                TextColor = FLinearColor(0.45f, 0.45f, 0.45f, 1.0f);
        }
        if (bSelected)
        {
                FLinearColor HighlightColor = FLinearColor(1.0f, 0.85f, 0.2f, 0.25f);
                float HighlightLeft = CenterX - (MenuPanelWidth / 2.0f);
                DrawRect(HighlightColor, HighlightLeft, Top - 4.0f, MenuPanelWidth, MenuRowHeight - 4.0f);
                TextColor = FLinearColor(1.0f, 0.85f, 0.2f, 1.0f);
        }
        DrawMenuText(Label, TextColor, CenterX, Top, MenuOptionScale);
}
