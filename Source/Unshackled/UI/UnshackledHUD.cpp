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
                                bShowBars = true;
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
        DrawRetributionTracker();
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
        float TextLeft = (Canvas->SizeX - TextWidth) / 2.0f;
        float TextTop = Canvas->SizeY * PromptTopFraction;
        FLinearColor ShadowColor = FLinearColor(0.0f, 0.0f, 0.0f, 1.0f);
        DrawText(PromptText, ShadowColor, TextLeft + 2.0f, TextTop + 2.0f, nullptr, PromptScale);
        DrawText(PromptText, PromptColor, TextLeft, TextTop, nullptr, PromptScale);
}
void AUnshackledHUD::AddMessage(FString Text, FLinearColor Color, float Duration)
{
        float EndTime = GetWorld()->GetRealTimeSeconds() + Duration;
        MessageTexts.Add(Text);
        MessageColors.Add(Color);
        MessageEndTimes.Add(EndTime);
        while (MessageTexts.Num() > MaxMessages)
        {
                MessageTexts.RemoveAt(0);
                MessageColors.RemoveAt(0);
                MessageEndTimes.RemoveAt(0);
        }
}
void AUnshackledHUD::RemoveExpiredMessages()
{
        float Now = GetWorld()->GetRealTimeSeconds();
        TArray<FString> KeptTexts;
        TArray<FLinearColor> KeptColors;
        TArray<float> KeptEndTimes;
        for (int32 i = 0; i < MessageTexts.Num(); i++)
        {
                if (MessageEndTimes[i] > Now)
                {
                        KeptTexts.Add(MessageTexts[i]);
                        KeptColors.Add(MessageColors[i]);
                        KeptEndTimes.Add(MessageEndTimes[i]);
                }
        }
        MessageTexts = KeptTexts;
        MessageColors = KeptColors;
        MessageEndTimes = KeptEndTimes;
}
void AUnshackledHUD::DrawMessages()
{
        RemoveExpiredMessages();
        float Now = GetWorld()->GetRealTimeSeconds();
        for (int32 i = 0; i < MessageTexts.Num(); i++)
        {
                float TimeLeft = MessageEndTimes[i] - Now;
                float Alpha = 1.0f;
                if (TimeLeft < MessageFadeTime)
                {
                        Alpha = TimeLeft / MessageFadeTime;
                }
                FLinearColor ShadowColor = FLinearColor(0.0f, 0.0f, 0.0f, Alpha);
                FLinearColor MainColor = MessageColors[i];
                MainColor.A = Alpha;
                float LineTop = MessageTopMargin + (i * MessageLineHeight);
                DrawText(MessageTexts[i], ShadowColor, MessageLeftMargin + 1.0f, LineTop + 1.0f, nullptr, MessageScale);
                DrawText(MessageTexts[i], MainColor, MessageLeftMargin, LineTop, nullptr, MessageScale);
        }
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
        float TextLeft = (Canvas->SizeX - TextWidth) / 2.0f;
        float TextTop = Canvas->SizeY * BannerTopFraction;
        FLinearColor ShadowColor = FLinearColor(0.0f, 0.0f, 0.0f, Alpha);
        FLinearColor MainColor = BannerColor;
        MainColor.A = Alpha;
        DrawText(BannerText, ShadowColor, TextLeft + 2.0f, TextTop + 2.0f, nullptr, BannerScale);
        DrawText(BannerText, MainColor, TextLeft, TextTop, nullptr, BannerScale);
}
void AUnshackledHUD::DrawRetributionTracker()
{
        AUnshackledPlayerController* MyController = Cast<AUnshackledPlayerController>(GetOwningPlayerController());
        if (MyController == nullptr)
        {
                return;
        }
        URetributionComponent* Retribution = MyController->Retribution;
        if (Retribution == nullptr)
        {
                return;
        }
        float CooldownLeft = Retribution->GetCooldownRemaining();
        if (CooldownLeft > 0.0f)
        {
                int32 SecondsLeft = FMath::CeilToInt(CooldownLeft);
                FString CooldownText = FString::Printf(TEXT("Retribution recharging %d"), SecondsLeft);
                FLinearColor CooldownColor = FLinearColor(1.0f, 0.6f, 0.2f, 1.0f);
                float CooldownLeftEdge = Canvas->SizeX - RetributionRightMargin - 190.0f;
                float CooldownTop = Canvas->SizeY - RetributionBottomMargin - RetributionStepHeight + 6.0f;
                DrawText(CooldownText, CooldownColor, CooldownLeftEdge, CooldownTop);
                return;
        }
        int32 StepCount = Retribution->GetSequenceLength();
        if (StepCount <= 0)
        {
                return;
        }
        float TotalWidth = (StepCount * RetributionStepWidth) + ((StepCount - 1) * RetributionStepGap);
        float StartLeft = Canvas->SizeX - RetributionRightMargin - TotalWidth;
        float StepTop = Canvas->SizeY - RetributionBottomMargin - RetributionStepHeight;
        float LabelTop = StepTop - 20.0f;
        FLinearColor TextColor = FLinearColor(1.0f, 1.0f, 1.0f, 1.0f);
        DrawText(TEXT("Retribution: switch in this order"), TextColor, StartLeft, LabelTop);
        int32 Progress = Retribution->GetProgress();
        for (int32 i = 0; i < StepCount; i++)
        {
                APartyMemberCharacter* Member = Retribution->GetSequenceMember(i);
                if (Member != nullptr)
                {
                        float StepLeft = StartLeft + (i * (RetributionStepWidth + RetributionStepGap));
                        FLinearColor BoxColor = FLinearColor(0.15f, 0.15f, 0.2f, 0.85f);
                        if (i < Progress)
                        {
                                BoxColor = FLinearColor(0.1f, 0.55f, 0.2f, 0.9f);
                        }
                        if (i == Progress)
                        {
                                BoxColor = FLinearColor(0.6f, 0.5f, 0.1f, 0.95f);
                        }
                        DrawRect(BoxColor, StepLeft, StepTop, RetributionStepWidth, RetributionStepHeight);
                        FString StepText = FString::Printf(TEXT("%d. %s"), i + 1, *Member->DisplayName);
                        DrawText(StepText, TextColor, StepLeft + 8.0f, StepTop + 6.0f);
                }
        }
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
        FLinearColor BorderColor = FLinearColor(0.2f, 0.2f, 0.2f, 0.9f);
        if (bSelected)
        {
                BorderColor = FLinearColor(1.0f, 0.85f, 0.2f, 1.0f);
        }
        DrawRect(BorderColor, Left - CardBorder, Top - CardBorder, CardWidth + (CardBorder * 2.0f), CardHeight + (CardBorder * 2.0f));
        FLinearColor BackColor = FLinearColor(0.08f, 0.08f, 0.12f, 0.95f);
        DrawRect(BackColor, Left, Top, CardWidth, CardHeight);
        float PortraitSize = CardWidth - 16.0f;
        float PortraitLeft = Left + 8.0f;
        float PortraitTop = Top + 8.0f;
        if (Member->Portrait != nullptr)
        {
                DrawTexture(Member->Portrait, PortraitLeft, PortraitTop, PortraitSize, PortraitSize, 0.0f, 0.0f, 1.0f, 1.0f);
        }
        else
        {
                FLinearColor PlaceholderColor = FLinearColor(0.3f, 0.35f, 0.5f, 1.0f);
                DrawRect(PlaceholderColor, PortraitLeft, PortraitTop, PortraitSize, PortraitSize);
        }
        FLinearColor TextColor = FLinearColor(1.0f, 1.0f, 1.0f, 1.0f);
        DrawText(Member->DisplayName, TextColor, Left + 8.0f, Top + PortraitSize + 12.0f);
        DrawCardStatusText(Member, Left, Top + PortraitSize + 30.0f);
        float MaxHealth = Member->Health->MaxHealth;
        float HealthFraction = 0.0f;
        if (MaxHealth > 0.0f)
        {
                HealthFraction = Member->Health->CurrentHealth / MaxHealth;
        }
        float BarLeft = Left + 8.0f;
        float BarWidthInCard = CardWidth - 16.0f;
        float ManaBarTop = Top + CardHeight - 28.0f;
        float HealthBarTop = Top + CardHeight - 16.0f;
        float MaxMana = Member->Stats->GetFinal(ECharacterStat::MaxMana);
        float ManaFraction = 0.0f;
        if (MaxMana > 0.0f)
        {
                ManaFraction = Member->Stats->CurrentMana / MaxMana;
        }
        FLinearColor BarBack = FLinearColor(0.05f, 0.05f, 0.05f, 0.9f);
        FLinearColor ManaFront = FLinearColor(0.2f, 0.5f, 1.0f, 1.0f);
        DrawRect(BarBack, BarLeft, ManaBarTop, BarWidthInCard, 8.0f);
        DrawRect(ManaFront, BarLeft, ManaBarTop, BarWidthInCard * ManaFraction, 8.0f);
        FLinearColor HealthFront = FLinearColor(0.1f, 0.9f, 0.2f, 1.0f);
        DrawRect(BarBack, BarLeft, HealthBarTop, BarWidthInCard, 8.0f);
        DrawRect(HealthFront, BarLeft, HealthBarTop, BarWidthInCard * HealthFraction, 8.0f);
        if (Member->Health->IsDead() || !bChoosable)
        {
                FLinearColor DimColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.6f);
                DrawRect(DimColor, Left, Top, CardWidth, CardHeight);
        }
}
void AUnshackledHUD::DrawCardStatusText(APartyMemberCharacter* Member, float Left, float TextTop)
{
        float TextLeft = Left + 8.0f;
        if (Member->Health->IsDead())
        {
                FLinearColor DownColor = FLinearColor(0.9f, 0.1f, 0.1f, 1.0f);
                DrawText(TEXT("Down"), DownColor, TextLeft, TextTop);
                return;
        }
        if (Member->IsPlayerControlled())
        {
                FLinearColor LeaderColor = FLinearColor(1.0f, 0.85f, 0.2f, 1.0f);
                DrawText(TEXT("Leading"), LeaderColor, TextLeft, TextTop);
                return;
        }
        if (Member->IsGrounded())
        {
                FLinearColor GroundedColor = FLinearColor(0.4f, 1.0f, 0.5f, 1.0f);
                DrawText(TEXT("Grounded"), GroundedColor, TextLeft, TextTop);
                return;
        }
        float CooldownLeft = Member->GetGroundCooldownRemaining();
        if (CooldownLeft > 0.0f)
        {
                int32 SecondsLeft = FMath::CeilToInt(CooldownLeft);
                FString CooldownText = FString::Printf(TEXT("Cooldown %d"), SecondsLeft);
                FLinearColor CooldownColor = FLinearColor(1.0f, 0.6f, 0.2f, 1.0f);
                DrawText(CooldownText, CooldownColor, TextLeft, TextTop);
        }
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
        DrawMenuText(GameMenu->GetConfirmQuestion(), QuestionColor, CenterX, Top, MenuOptionScale);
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
void AUnshackledHUD::DrawItemMenu()
{
        APlayerController* OwningController = GetOwningPlayerController();
        if (OwningController == nullptr)
        {
                return;
        }
        UItemMenuComponent* ItemMenu = OwningController->FindComponentByClass<UItemMenuComponent>();
        if (ItemMenu == nullptr)
        {
                return;
        }
        if (!ItemMenu->IsOpen())
        {
                return;
        }
        FLinearColor BackdropColor = FLinearColor(0.0f, 0.0f, 0.0f, MenuBackdropAlpha);
        DrawRect(BackdropColor, 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY);
        float CenterX = Canvas->SizeX / 2.0f;
        float Top = Canvas->SizeY * ItemMenuTopFraction;
        DrawMenuText(ItemMenu->GetTitle(), FLinearColor::White, CenterX, Top, MenuTitleScale);
        float RowsTop = Top + (MenuRowHeight * 1.6f);
        float AfterRows = DrawItemMenuRows(ItemMenu, CenterX, RowsTop);
        FLinearColor DescriptionColor = FLinearColor(1.0f, 0.95f, 0.7f, 1.0f);
        DrawMenuText(ItemMenu->GetSelectedDescription(), DescriptionColor, CenterX, AfterRows + 8.0f, 1.1f);
        float NextTop = AfterRows + 40.0f;
        if (ItemMenu->GetStage() == EItemMenuStage::PickMember)
        {
                DrawItemMemberRow(ItemMenu, CenterX, NextTop);
                NextTop = NextTop + 60.0f;
        }
        if (ItemMenu->GetMode() == EItemMenuMode::Artifacts)
        {
                DrawPartyStats(ItemMenu, CenterX, NextTop);
        }
        FLinearColor StatusColor = FLinearColor(0.5f, 1.0f, 0.5f, 1.0f);
        DrawMenuText(ItemMenu->GetStatusText(), StatusColor, CenterX, Canvas->SizeY - 80.0f, 1.1f);
        FString Hint = TEXT("Up / Down: choose     Space / A: use     Esc / B: back     Q: close");
        if (ItemMenu->GetMode() == EItemMenuMode::Artifacts)
        {
                Hint = TEXT("Up / Down: choose     Left / Right: character pages     Space / A: equip or unequip     Esc / B or R: close");
        }
        if (ItemMenu->GetStage() == EItemMenuStage::PickMember)
        {
                Hint = TEXT("Left / Right: choose ally     Space / A: use     Esc / B: back");
        }
        FLinearColor HintColor = FLinearColor(0.7f, 0.7f, 0.7f, 1.0f);
        DrawMenuText(Hint, HintColor, CenterX, Canvas->SizeY - 50.0f, MenuHintScale);
}
float AUnshackledHUD::DrawItemMenuRows(UItemMenuComponent* ItemMenu, float CenterX, float Top)
{
        int32 Count = ItemMenu->GetEntryCount();
        if (Count == 0)
        {
                FString EmptyText = TEXT("No items");
                if (ItemMenu->GetMode() == EItemMenuMode::Artifacts)
                {
                        EmptyText = TEXT("No artifacts yet: open chests to find them");
                }
                DrawMenuText(EmptyText, FLinearColor(0.6f, 0.6f, 0.6f, 1.0f), CenterX, Top, 1.2f);
                return Top + ItemMenuRowHeight;
        }
        int32 Selected = ItemMenu->GetSelectedIndex();
        int32 FirstVisible = Selected - (ItemMenuVisibleRows / 2);
        if (FirstVisible > Count - ItemMenuVisibleRows)
        {
                FirstVisible = Count - ItemMenuVisibleRows;
        }
        if (FirstVisible < 0)
        {
                FirstVisible = 0;
        }
        int32 LastVisible = FirstVisible + ItemMenuVisibleRows - 1;
        if (LastVisible > Count - 1)
        {
                LastVisible = Count - 1;
        }
        float RowTop = Top;
        for (int32 i = FirstVisible; i <= LastVisible; i++)
        {
                bool bSelected = false;
                if (i == Selected)
                {
                        bSelected = true;
                }
                FLinearColor TextColor = FLinearColor::White;
                if (bSelected)
                {
                        FLinearColor HighlightColor = FLinearColor(1.0f, 0.85f, 0.2f, 0.25f);
                        float HighlightLeft = CenterX - (ItemMenuPanelWidth / 2.0f);
                        DrawRect(HighlightColor, HighlightLeft, RowTop - 2.0f, ItemMenuPanelWidth, ItemMenuRowHeight - 2.0f);
                        TextColor = FLinearColor(1.0f, 0.85f, 0.2f, 1.0f);
                }
                DrawMenuText(ItemMenu->GetEntryLabel(i), TextColor, CenterX, RowTop, 1.15f);
                RowTop = RowTop + ItemMenuRowHeight;
        }
        if (LastVisible < Count - 1)
        {
                DrawMenuText(TEXT("..."), FLinearColor(0.6f, 0.6f, 0.6f, 1.0f), CenterX, RowTop, 1.0f);
                RowTop = RowTop + ItemMenuRowHeight;
        }
        return RowTop;
}
void AUnshackledHUD::DrawItemMemberRow(UItemMenuComponent* ItemMenu, float CenterX, float Top)
{
        int32 Count = ItemMenu->GetMemberCount();
        if (Count == 0)
        {
                return;
        }
        float BoxWidth = 150.0f;
        float BoxHeight = 44.0f;
        float Gap = 12.0f;
        float TotalWidth = (Count * BoxWidth) + ((Count - 1) * Gap);
        float Left = CenterX - (TotalWidth / 2.0f);
        for (int32 i = 0; i < Count; i++)
        {
                APartyMemberCharacter* Member = ItemMenu->GetMember(i);
                if (Member != nullptr)
                {
                        float BoxLeft = Left + (i * (BoxWidth + Gap));
                        FLinearColor BorderColor = FLinearColor(0.25f, 0.25f, 0.25f, 1.0f);
                        if (i == ItemMenu->GetMemberIndex())
                        {
                                BorderColor = FLinearColor(1.0f, 0.85f, 0.2f, 1.0f);
                        }
                        DrawRect(BorderColor, BoxLeft - 3.0f, Top - 3.0f, BoxWidth + 6.0f, BoxHeight + 6.0f);
                        DrawRect(FLinearColor(0.08f, 0.08f, 0.12f, 0.95f), BoxLeft, Top, BoxWidth, BoxHeight);
                        FLinearColor NameColor = FLinearColor::White;
                        if (!ItemMenu->CanPickMember(i))
                        {
                                NameColor = FLinearColor(0.45f, 0.45f, 0.45f, 1.0f);
                        }
                        DrawText(Member->DisplayName, NameColor, BoxLeft + 6.0f, Top + 4.0f, nullptr, 1.0f);
                        FString HealthText = TEXT("Down");
                        if (!Member->Health->IsDead())
                        {
                                HealthText = FString::Printf(TEXT("HP %d / %d   MP %d"), FMath::CeilToInt(Member->Health->CurrentHealth), FMath::CeilToInt(Member->Health->MaxHealth), FMath::FloorToInt(Member->Stats->CurrentMana));
                        }
                        DrawText(HealthText, NameColor, BoxLeft + 6.0f, Top + 24.0f, nullptr, 0.8f);
                }
        }
}
void AUnshackledHUD::DrawPartyStats(UItemMenuComponent* ItemMenu, float CenterX, float Top)
{
        DrawMenuText(TEXT("Party"), FLinearColor::White, CenterX, Top, 1.2f);
        float LineTop = Top + 26.0f;
        for (int32 i = 0; i < ItemMenu->GetMemberCount(); i++)
        {
                APartyMemberCharacter* Member = ItemMenu->GetMember(i);
                if (Member != nullptr)
                {
                        int32 HealthNow = FMath::CeilToInt(Member->Health->CurrentHealth);
                        int32 HealthMax = FMath::CeilToInt(Member->Health->MaxHealth);
                        int32 ManaNow = FMath::FloorToInt(Member->Stats->CurrentMana);
                        int32 ManaMax = FMath::CeilToInt(Member->Stats->GetFinal(ECharacterStat::MaxMana));
                        int32 DamageNow = FMath::RoundToInt(Member->Stats->GetFinal(ECharacterStat::Damage));
                        int32 DefenseNow = FMath::RoundToInt(Member->Stats->GetFinal(ECharacterStat::Defense));
                        int32 SpeedNow = FMath::RoundToInt(Member->Stats->GetFinal(ECharacterStat::Speed));
                        FString Line = FString::Printf(TEXT("%s   HP %d/%d   MP %d/%d   Damage %d   Defense %d   Speed %d"), *Member->DisplayName, HealthNow, HealthMax, ManaNow, ManaMax, DamageNow, DefenseNow, SpeedNow);
                        DrawMenuText(Line, FLinearColor(0.85f, 0.85f, 0.85f, 1.0f), CenterX, LineTop, 1.0f);
                        LineTop = LineTop + 22.0f;
                }
        }
}
void AUnshackledHUD::DrawCharacterInfo()
{
        APlayerController* OwningController = GetOwningPlayerController();
        if (OwningController == nullptr)
        {
                return;
        }
        UCharacterInfoComponent* Info = OwningController->FindComponentByClass<UCharacterInfoComponent>();
        if (Info == nullptr)
        {
                return;
        }
        if (!Info->IsOpen())
        {
                return;
        }
        FLinearColor BackdropColor = FLinearColor(0.0f, 0.0f, 0.0f, InfoBackdropAlpha);
        DrawRect(BackdropColor, 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY);
        float CenterX = Canvas->SizeX / 2.0f;
        float Top = Canvas->SizeY * InfoTopFraction;
        DrawInfoTabs(Info, CenterX, Top);
        float PanelWidth = InfoPanelMaxWidth;
        if (PanelWidth > Canvas->SizeX - 60.0f)
        {
                PanelWidth = Canvas->SizeX - 60.0f;
        }
        float PanelLeft = CenterX - (PanelWidth / 2.0f);
        float BodyTop = Top + 56.0f;
        float ListTop = DrawInfoMemberHeader(Info, PanelLeft, BodyTop);
        if (Info->GetEntryCount() == 0)
        {
                FLinearColor EmptyColor = FLinearColor(0.6f, 0.6f, 0.6f, 1.0f);
                DrawMenuText(TEXT("No info for this character yet (import DT_CharacterInfo)"), EmptyColor, CenterX, ListTop + 20.0f, 1.2f);
        }
        else
        {
                DrawInfoList(Info, PanelLeft, ListTop);
                float DetailsLeft = PanelLeft + InfoListWidth + 30.0f;
                float DetailsWidth = PanelWidth - InfoListWidth - 30.0f;
                DrawInfoDetails(Info, DetailsLeft, BodyTop, DetailsWidth);
        }
        FString Hint = TEXT("Left / Right: character     Up / Down: ability     Esc / B or R: close");
        if (Info->IsFromArtifacts())
        {
                Hint = TEXT("Left / Right: character or artifacts     Up / Down: ability     Esc / B: back to artifacts     R: close");
        }
        FLinearColor HintColor = FLinearColor(0.7f, 0.7f, 0.7f, 1.0f);
        DrawMenuText(Hint, HintColor, CenterX, Canvas->SizeY - 50.0f, MenuHintScale);
}
void AUnshackledHUD::DrawInfoTabs(UCharacterInfoComponent* Info, float CenterX, float Top)
{
        int32 MemberCount = Info->GetMemberCount();
        int32 TabCount = MemberCount;
        int32 FirstMemberTab = 0;
        if (Info->IsFromArtifacts())
        {
                TabCount = MemberCount + 1;
                FirstMemberTab = 1;
        }
        if (TabCount == 0)
        {
                return;
        }
        float TabWidth = 150.0f;
        float TabHeight = 32.0f;
        float Gap = 10.0f;
        float TotalWidth = (TabCount * TabWidth) + ((TabCount - 1) * Gap);
        float Left = CenterX - (TotalWidth / 2.0f);
        for (int32 Tab = 0; Tab < TabCount; Tab++)
        {
                float TabLeft = Left + (Tab * (TabWidth + Gap));
                FString Label = TEXT("Artifacts");
                bool bSelected = false;
                int32 MemberSlot = Tab - FirstMemberTab;
                if (MemberSlot >= 0)
                {
                        APartyMemberCharacter* Member = Info->GetMember(MemberSlot);
                        if (Member != nullptr)
                        {
                                Label = Member->DisplayName;
                        }
                        if (MemberSlot == Info->GetMemberIndex())
                        {
                                bSelected = true;
                        }
                }
                FLinearColor BorderColor = FLinearColor(0.3f, 0.3f, 0.3f, 1.0f);
                FLinearColor TextColor = FLinearColor(0.7f, 0.7f, 0.7f, 1.0f);
                if (bSelected)
                {
                        BorderColor = FLinearColor(1.0f, 0.85f, 0.2f, 1.0f);
                        TextColor = FLinearColor(1.0f, 0.85f, 0.2f, 1.0f);
                }
                DrawRect(BorderColor, TabLeft - 2.0f, Top - 2.0f, TabWidth + 4.0f, TabHeight + 4.0f);
                DrawRect(FLinearColor(0.08f, 0.08f, 0.12f, 1.0f), TabLeft, Top, TabWidth, TabHeight);
                DrawMenuText(Label, TextColor, TabLeft + (TabWidth / 2.0f), Top + 5.0f, 1.1f);
        }
}
float AUnshackledHUD::DrawInfoMemberHeader(UCharacterInfoComponent* Info, float Left, float Top)
{
        APartyMemberCharacter* Member = Info->GetMember(Info->GetMemberIndex());
        if (Member == nullptr)
        {
                return Top;
        }
        float TextLeft = Left;
        if (Member->Portrait != nullptr)
        {
                DrawTexture(Member->Portrait, Left, Top, InfoPortraitSize, InfoPortraitSize, 0.0f, 0.0f, 1.0f, 1.0f);
                TextLeft = Left + InfoPortraitSize + 12.0f;
        }
        DrawInfoText(Member->DisplayName, FLinearColor::White, TextLeft, Top, 1.4f);
        int32 HealthNow = FMath::CeilToInt(Member->Health->CurrentHealth);
        int32 HealthMax = FMath::CeilToInt(Member->Health->MaxHealth);
        int32 ManaNow = FMath::FloorToInt(Member->Stats->CurrentMana);
        int32 ManaMax = FMath::CeilToInt(Member->Stats->GetFinal(ECharacterStat::MaxMana));
        int32 DamageNow = FMath::RoundToInt(Member->Stats->GetFinal(ECharacterStat::Damage));
        int32 DefenseNow = FMath::RoundToInt(Member->Stats->GetFinal(ECharacterStat::Defense));
        FLinearColor StatColor = FLinearColor(0.85f, 0.85f, 0.85f, 1.0f);
        float LineTop = Top + GetLineHeight(1.4f);
        DrawInfoText(FString::Printf(TEXT("HP %d / %d"), HealthNow, HealthMax), StatColor, TextLeft, LineTop, 0.95f);
        LineTop = LineTop + GetLineHeight(0.95f);
        DrawInfoText(FString::Printf(TEXT("MP %d / %d"), ManaNow, ManaMax), StatColor, TextLeft, LineTop, 0.95f);
        LineTop = LineTop + GetLineHeight(0.95f);
        DrawInfoText(FString::Printf(TEXT("Damage %d   Defense %d"), DamageNow, DefenseNow), StatColor, TextLeft, LineTop, 0.95f);
        LineTop = LineTop + GetLineHeight(0.95f);
        float HeaderBottom = LineTop;
        if (Member->Portrait != nullptr)
        {
                if (Top + InfoPortraitSize > HeaderBottom)
                {
                        HeaderBottom = Top + InfoPortraitSize;
                }
        }
        return HeaderBottom + 16.0f;
}
void AUnshackledHUD::DrawInfoList(UCharacterInfoComponent* Info, float Left, float Top)
{
        int32 Count = Info->GetEntryCount();
        int32 Selected = Info->GetEntryIndex();
        int32 FirstVisible = Selected - (InfoVisibleRows / 2);
        if (FirstVisible > Count - InfoVisibleRows)
        {
                FirstVisible = Count - InfoVisibleRows;
        }
        if (FirstVisible < 0)
        {
                FirstVisible = 0;
        }
        int32 LastVisible = FirstVisible + InfoVisibleRows - 1;
        if (LastVisible > Count - 1)
        {
                LastVisible = Count - 1;
        }
        FLinearColor MoreColor = FLinearColor(0.6f, 0.6f, 0.6f, 1.0f);
        float RowTop = Top;
        if (FirstVisible > 0)
        {
                DrawInfoText(TEXT("..."), MoreColor, Left + 14.0f, RowTop, 1.0f);
                RowTop = RowTop + InfoRowHeight;
        }
        for (int32 i = FirstVisible; i <= LastVisible; i++)
        {
                bool bTurnBased = Info->IsEntryTurnBased(i);
                bool bNewSection = false;
                if (i == FirstVisible)
                {
                        bNewSection = true;
                }
                else
                {
                        if (Info->IsEntryTurnBased(i - 1) != bTurnBased)
                        {
                                bNewSection = true;
                        }
                }
                if (bNewSection)
                {
                        DrawInfoText(GetInfoSectionName(bTurnBased), GetInfoSectionColor(bTurnBased), Left, RowTop, 1.0f);
                        RowTop = RowTop + InfoRowHeight;
                }
                FLinearColor TextColor = FLinearColor::White;
                if (i == Selected)
                {
                        FLinearColor HighlightColor = FLinearColor(1.0f, 0.85f, 0.2f, 0.25f);
                        DrawRect(HighlightColor, Left, RowTop - 2.0f, InfoListWidth, InfoRowHeight - 2.0f);
                        TextColor = FLinearColor(1.0f, 0.85f, 0.2f, 1.0f);
                }
                DrawInfoText(Info->GetEntryTitle(i), TextColor, Left + 14.0f, RowTop, 1.05f);
                RowTop = RowTop + InfoRowHeight;
        }
        if (LastVisible < Count - 1)
        {
                DrawInfoText(TEXT("..."), MoreColor, Left + 14.0f, RowTop, 1.0f);
        }
}
void AUnshackledHUD::DrawInfoDetails(UCharacterInfoComponent* Info, float Left, float Top, float Width)
{
        int32 Selected = Info->GetEntryIndex();
        bool bTurnBased = Info->IsEntryTurnBased(Selected);
        float LineTop = Top;
        DrawInfoText(GetInfoSectionName(bTurnBased), GetInfoSectionColor(bTurnBased), Left, LineTop, 1.0f);
        LineTop = LineTop + GetLineHeight(1.0f);
        FLinearColor TitleColor = FLinearColor(1.0f, 0.85f, 0.2f, 1.0f);
        DrawInfoText(Info->GetEntryTitle(Selected), TitleColor, Left, LineTop, 1.5f);
        LineTop = LineTop + GetLineHeight(1.5f);
        FString CostText = Info->GetSelectedCostText();
        if (!CostText.IsEmpty())
        {
                FLinearColor CostColor = FLinearColor(0.6f, 0.9f, 1.0f, 1.0f);
                DrawInfoText(CostText, CostColor, Left, LineTop, 1.0f);
                LineTop = LineTop + GetLineHeight(1.0f);
        }
        LineTop = LineTop + 8.0f;
        TArray<FString> Lines = WrapParagraphs(Info->GetSelectedText(), Width, InfoTextScale);
        float LineHeight = GetLineHeight(InfoTextScale);
        for (int32 i = 0; i < Lines.Num(); i++)
        {
                DrawInfoText(Lines[i], FLinearColor::White, Left, LineTop, InfoTextScale);
                LineTop = LineTop + LineHeight;
        }
}
void AUnshackledHUD::DrawInfoText(FString Text, FLinearColor Color, float Left, float Top, float Scale)
{
        if (Text.IsEmpty())
        {
                return;
        }
        DrawText(Text, FLinearColor::Black, Left + 2.0f, Top + 2.0f, nullptr, Scale);
        DrawText(Text, Color, Left, Top, nullptr, Scale);
}
FString AUnshackledHUD::GetInfoSectionName(bool bTurnBased)
{
        if (bTurnBased)
        {
                return TEXT("TURN-BASED (boss battles)");
        }
        return TEXT("OVERWORLD");
}
FLinearColor AUnshackledHUD::GetInfoSectionColor(bool bTurnBased)
{
        if (bTurnBased)
        {
                return FLinearColor(1.0f, 0.65f, 0.35f, 1.0f);
        }
        return FLinearColor(0.55f, 0.8f, 1.0f, 1.0f);
}
