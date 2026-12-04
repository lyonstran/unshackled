#include "UI/UnshackledHUD.h"
#include "Characters/UnshackledCharacterBase.h"
#include "Characters/PartyMemberCharacter.h"
#include "Player/UnshackledPlayerController.h"
#include "Components/HealthComponent.h"
#include "Components/StatsComponent.h"
#include "Components/RetributionComponent.h"
#include "Game/UnshackledGameInstance.h"
#include "Waves/WaveSpawner.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
void AUnshackledHUD::DrawBox(FLinearColor BorderColor, FLinearColor FillColor, float Left, float Top, float Width, float Height)
{
        float Thickness = UiBorderThickness;
        DrawRect(BorderColor, Left - Thickness, Top - Thickness, Width + (Thickness * 2.0f), Height + (Thickness * 2.0f));
        DrawRect(FillColor, Left, Top, Width, Height);
}
void AUnshackledHUD::DrawPanel(float Left, float Top, float Width, float Height)
{
        DrawBox(UiBorderColor, UiPanelColor, Left, Top, Width, Height);
}
void AUnshackledHUD::DrawPanelText(FString Text, FLinearColor Color, float Left, float Top, float Scale)
{
        if (Text.IsEmpty())
        {
                return;
        }
        DrawText(Text, Color, Left, Top, nullptr, Scale);
}
void AUnshackledHUD::DrawPanelTextCentered(FString Text, FLinearColor Color, float CenterX, float Top, float Scale)
{
        if (Text.IsEmpty())
        {
                return;
        }
        float TextWidth = 0.0f;
        float TextHeight = 0.0f;
        GetTextSize(Text, TextWidth, TextHeight, nullptr, Scale);
        DrawText(Text, Color, CenterX - (TextWidth / 2.0f), Top, nullptr, Scale);
}
void AUnshackledHUD::DrawShadowedText(FString Text, FLinearColor Color, float Left, float Top, float Scale)
{
        if (Text.IsEmpty())
        {
                return;
        }
        DrawText(Text, FLinearColor::Black, Left + 2.0f, Top + 2.0f, nullptr, Scale);
        DrawText(Text, Color, Left, Top, nullptr, Scale);
}
void AUnshackledHUD::DrawResourceBar(float Left, float Top, float Width, float Height, float Current, float Max, FLinearColor FillColor, bool bShowNumbers)
{
        DrawRect(UiBorderColor, Left - 2.0f, Top - 2.0f, Width + 4.0f, Height + 4.0f);
        DrawRect(UiBarBackColor, Left, Top, Width, Height);
        float Fraction = 0.0f;
        if (Max > 0.0f)
        {
                Fraction = Current / Max;
        }
        if (Fraction < 0.0f)
        {
                Fraction = 0.0f;
        }
        if (Fraction > 1.0f)
        {
                Fraction = 1.0f;
        }
        DrawRect(FillColor, Left, Top, Width * Fraction, Height);
        if (!bShowNumbers)
        {
                return;
        }
        int32 CurrentWhole = FMath::CeilToInt(Current);
        if (CurrentWhole < 0)
        {
                CurrentWhole = 0;
        }
        int32 MaxWhole = FMath::CeilToInt(Max);
        FString Numbers = FString::Printf(TEXT("%d / %d"), CurrentWhole, MaxWhole);
        float TextScale = Height / 20.0f;
        if (TextScale < 0.7f)
        {
                TextScale = 0.7f;
        }
        float TextWidth = 0.0f;
        float TextHeight = 0.0f;
        GetTextSize(Numbers, TextWidth, TextHeight, nullptr, TextScale);
        float TextTop = Top + ((Height - TextHeight) / 2.0f);
        DrawText(Numbers, UiTextColor, Left + ((Width - TextWidth) / 2.0f), TextTop, nullptr, TextScale);
}
void AUnshackledHUD::DrawPortraitBox(UTexture2D* Portrait, float Left, float Top, float Size, FLinearColor BorderColor)
{
        DrawBox(BorderColor, FLinearColor(0.7f, 0.7f, 0.7f, 1.0f), Left, Top, Size, Size);
        if (Portrait != nullptr)
        {
                DrawTexture(Portrait, Left, Top, Size, Size, 0.0f, 0.0f, 1.0f, 1.0f);
        }
}
float AUnshackledHUD::DrawTextPanel(FString Title, TArray<FString> Bullets, float Left, float Top, float Width, float MinHeight)
{
        float TextLeft = Left + 14.0f;
        float TextWidth = Width - 28.0f;
        TArray<FString> Lines;
        for (int32 i = 0; i < Bullets.Num(); i++)
        {
                TArray<FString> Wrapped = WrapParagraphs(Bullets[i], TextWidth - 18.0f, 1.0f);
                for (int32 j = 0; j < Wrapped.Num(); j++)
                {
                        if (j == 0)
                        {
                                Lines.Add(TEXT("- ") + Wrapped[j]);
                        }
                        else
                        {
                                Lines.Add(TEXT("   ") + Wrapped[j]);
                        }
                }
        }
        float LineHeight = GetLineHeight(1.0f);
        float TitleHeight = GetLineHeight(1.15f);
        float Height = 14.0f + TitleHeight + 6.0f + (LineHeight * Lines.Num()) + 12.0f;
        if (Height < MinHeight)
        {
                Height = MinHeight;
        }
        DrawPanel(Left, Top, Width, Height);
        DrawPanelText(Title, UiTextColor, TextLeft, Top + 12.0f, 1.15f);
        float LineTop = Top + 14.0f + TitleHeight + 6.0f;
        if (Lines.Num() == 0)
        {
                DrawPanelText(TEXT("(none)"), UiMutedTextColor, TextLeft, LineTop, 1.0f);
        }
        for (int32 i = 0; i < Lines.Num(); i++)
        {
                DrawPanelText(Lines[i], UiTextColor, TextLeft, LineTop, 1.0f);
                LineTop = LineTop + LineHeight;
        }
        return Top + Height;
}
void AUnshackledHUD::DrawScreenHint(FString Hint, FString Status)
{
        float CenterX = Canvas->SizeX / 2.0f;
        FLinearColor StatusColor = FLinearColor(0.5f, 1.0f, 0.5f, 1.0f);
        DrawMenuText(Status, StatusColor, CenterX, Canvas->SizeY - 80.0f, 1.1f);
        FLinearColor HintColor = FLinearColor(0.8f, 0.8f, 0.8f, 1.0f);
        DrawMenuText(Hint, HintColor, CenterX, Canvas->SizeY - 50.0f, MenuHintScale);
}
FString AUnshackledHUD::GetMemberStatusText(APartyMemberCharacter* Member)
{
        if (Member->Health->IsDead())
        {
                return TEXT("Down");
        }
        if (Member->IsPlayerControlled())
        {
                return TEXT("Leading");
        }
        if (Member->IsGrounded())
        {
                return TEXT("Grounded");
        }
        float CooldownLeft = Member->GetGroundCooldownRemaining();
        if (CooldownLeft > 0.0f)
        {
                int32 SecondsLeft = FMath::CeilToInt(CooldownLeft);
                return FString::Printf(TEXT("Ground %ds"), SecondsLeft);
        }
        return FString();
}
FLinearColor AUnshackledHUD::GetMemberStatusColor(APartyMemberCharacter* Member)
{
        if (Member->Health->IsDead())
        {
                return UiDownColor;
        }
        if (Member->IsPlayerControlled())
        {
                return FLinearColor(0.6f, 0.4f, 0.0f, 1.0f);
        }
        if (Member->IsGrounded())
        {
                return FLinearColor(0.1f, 0.5f, 0.15f, 1.0f);
        }
        return UiMutedTextColor;
}
bool AUnshackledHUD::ShouldDrawWorldBars(AUnshackledCharacterBase* Character)
{
        if (bShowPartyWorldBars)
        {
                return true;
        }
        AUnshackledPlayerController* MyController = Cast<AUnshackledPlayerController>(GetOwningPlayerController());
        if (MyController == nullptr)
        {
                return true;
        }
        APartyMemberCharacter* Member = Cast<APartyMemberCharacter>(Character);
        if (Member == nullptr)
        {
                return true;
        }
        if (Member->IsGrounded())
        {
                return true;
        }
        return false;
}
void AUnshackledHUD::DrawOverworldPanels()
{
        AUnshackledPlayerController* MyController = Cast<AUnshackledPlayerController>(GetOwningPlayerController());
        if (MyController == nullptr)
        {
                return;
        }
        if (MyController->IsDialoguePlaying())
        {
                return;
        }
        DrawWavePanel();
        DrawPartyPanel(MyController);
        APartyMemberCharacter* Leader = Cast<APartyMemberCharacter>(MyController->GetPawn());
        if (Leader != nullptr)
        {
                DrawLeaderPanel(Leader);
        }
        DrawRetributionBar(MyController);
}
void AUnshackledHUD::DrawWavePanel()
{
        TActorIterator<AWaveSpawner> It(GetWorld());
        if (!It)
        {
                return;
        }
        AWaveSpawner* Spawner = *It;
        int32 TotalWaves = Spawner->GetTotalWaves();
        FString WaveText = FString::Printf(TEXT("Wave: %d / %d"), Spawner->GetCurrentWave(), TotalWaves);
        if (Spawner->IsFloorCleared())
        {
                WaveText = TEXT("Floor cleared");
        }
        FString FloorText;
        UUnshackledGameInstance* GameInstanceRef = Cast<UUnshackledGameInstance>(UGameplayStatics::GetGameInstance(this));
        if (GameInstanceRef != nullptr)
        {
                FloorText = FString::Printf(TEXT("Floor %d"), GameInstanceRef->CurrentFloor);
        }
        float WaveWidth = 0.0f;
        float WaveHeight = 0.0f;
        GetTextSize(WaveText, WaveWidth, WaveHeight, nullptr, 1.3f);
        float PanelWidth = WaveWidth + 28.0f;
        if (PanelWidth < 150.0f)
        {
                PanelWidth = 150.0f;
        }
        float PanelHeight = 10.0f + WaveHeight + GetLineHeight(0.85f) + 6.0f;
        DrawPanel(WavePanelLeft, WavePanelTop, PanelWidth, PanelHeight);
        DrawPanelText(WaveText, UiTextColor, WavePanelLeft + 14.0f, WavePanelTop + 6.0f, 1.3f);
        DrawPanelText(FloorText, UiMutedTextColor, WavePanelLeft + 14.0f, WavePanelTop + 8.0f + WaveHeight, 0.85f);
}
void AUnshackledHUD::DrawPartyPanel(AUnshackledPlayerController* MyController)
{
        int32 PartyCount = MyController->GetPartyCount();
        if (PartyCount <= 0)
        {
                return;
        }
        float Left = WavePanelLeft;
        float Top = PartyPanelTop;
        float Height = 8.0f + (PartyCount * PartyRowHeight);
        DrawPanel(Left, Top, PartyPanelWidth, Height);
        APawn* LeaderPawn = MyController->GetPawn();
        for (int32 i = 0; i < PartyCount; i++)
        {
                APartyMemberCharacter* Member = MyController->GetPartyMember(i);
                if (Member != nullptr)
                {
                        bool bLeader = false;
                        if (Member == LeaderPawn)
                        {
                                bLeader = true;
                        }
                        float RowTop = Top + 4.0f + (i * PartyRowHeight);
                        DrawPartyPanelRow(Member, Left, RowTop, PartyPanelWidth, bLeader);
                }
        }
}
void AUnshackledHUD::DrawPartyPanelRow(APartyMemberCharacter* Member, float Left, float Top, float Width, bool bLeader)
{
        if (bLeader)
        {
                DrawRect(UiSelectedFillColor, Left, Top, Width, PartyRowHeight);
        }
        FLinearColor NameColor = UiTextColor;
        if (Member->Health->IsDead())
        {
                NameColor = UiMutedTextColor;
        }
        float InnerLeft = Left + 12.0f;
        float InnerWidth = Width - 24.0f;
        DrawPanelText(Member->DisplayName, NameColor, InnerLeft, Top + 4.0f, 1.0f);
        FString StatusText = GetMemberStatusText(Member);
        if (!StatusText.IsEmpty())
        {
                float StatusWidth = 0.0f;
                float StatusHeight = 0.0f;
                GetTextSize(StatusText, StatusWidth, StatusHeight, nullptr, 0.8f);
                DrawPanelText(StatusText, GetMemberStatusColor(Member), InnerLeft + InnerWidth - StatusWidth, Top + 6.0f, 0.8f);
        }
        float MaxMana = Member->Stats->GetFinal(ECharacterStat::MaxMana);
        DrawResourceBar(InnerLeft, Top + 26.0f, InnerWidth, 10.0f, Member->Health->CurrentHealth, Member->Health->MaxHealth, UiHealthColor, false);
        DrawResourceBar(InnerLeft, Top + 41.0f, InnerWidth, 7.0f, Member->Stats->CurrentMana, MaxMana, UiManaColor, false);
}
void AUnshackledHUD::DrawLeaderPanel(APartyMemberCharacter* Leader)
{
        float Left = (Canvas->SizeX - BottomPanelWidth) / 2.0f;
        float Top = Canvas->SizeY - BottomPanelHeight - BottomPanelMargin;
        DrawPanel(Left, Top, BottomPanelWidth, BottomPanelHeight);
        float PortraitTop = Top + ((BottomPanelHeight - BottomPortraitSize) / 2.0f);
        DrawPortraitBox(Leader->Portrait, Left + 14.0f, PortraitTop, BottomPortraitSize, UiBorderColor);
        float ContentLeft = Left + 14.0f + BottomPortraitSize + 18.0f;
        float KeyColumnLeft = Left + BottomPanelWidth - 12.0f - KeyHintWidth;
        float ContentWidth = KeyColumnLeft - 16.0f - ContentLeft;
        DrawPanelText(Leader->DisplayName, UiTextColor, ContentLeft, Top + 8.0f, 1.0f);
        float MaxMana = Leader->Stats->GetFinal(ECharacterStat::MaxMana);
        DrawResourceBar(ContentLeft, Top + 32.0f, ContentWidth, 20.0f, Leader->Health->CurrentHealth, Leader->Health->MaxHealth, UiHealthColor, true);
        DrawResourceBar(ContentLeft, Top + 60.0f, ContentWidth, 16.0f, Leader->Stats->CurrentMana, MaxMana, UiManaColor, true);
        float BoxHeight = 36.0f;
        float BoxTop = Top + 86.0f;
        float DashWidth = 74.0f;
        float SkillWidth = 48.0f;
        float Gap = 12.0f;
        float RowWidth = DashWidth + SkillWidth + SkillWidth + (Gap * 2.0f);
        float RowLeft = ContentLeft + ((ContentWidth - RowWidth) / 2.0f);
        float CurrentMana = Leader->Stats->CurrentMana;
        bool bSpecialMana = false;
        if (CurrentMana >= Leader->SpecialManaCost)
        {
                bSpecialMana = true;
        }
        bool bUltimateMana = false;
        if (CurrentMana >= Leader->UltimateManaCost)
        {
                bUltimateMana = true;
        }
        DrawAbilityBox(TEXT("L-Shift"), RowLeft, BoxTop, DashWidth, BoxHeight, Leader->GetDashCooldownFraction(), true);
        float SpecialLeft = RowLeft + DashWidth + Gap;
        DrawAbilityBox(TEXT("C"), SpecialLeft, BoxTop, SkillWidth, BoxHeight, Leader->GetSpecialCooldownFraction(), bSpecialMana);
        float UltimateLeft = SpecialLeft + SkillWidth + Gap;
        DrawAbilityBox(TEXT("V"), UltimateLeft, BoxTop, SkillWidth, BoxHeight, Leader->GetUltimateCooldownFraction(), bUltimateMana);
        float KeyTop = Top + 10.0f;
        float KeyStep = 23.0f;
        DrawKeyHint(TEXT("Q"), TEXT("Items"), KeyColumnLeft, KeyTop);
        DrawKeyHint(TEXT("R"), TEXT("Artifacts"), KeyColumnLeft, KeyTop + KeyStep);
        DrawKeyHint(TEXT("Tab"), TEXT("Switch"), KeyColumnLeft, KeyTop + (KeyStep * 2.0f));
        DrawKeyHint(TEXT("G"), TEXT("Ground"), KeyColumnLeft, KeyTop + (KeyStep * 3.0f));
        DrawKeyHint(TEXT("F"), TEXT("Recall"), KeyColumnLeft, KeyTop + (KeyStep * 4.0f));
}
void AUnshackledHUD::DrawAbilityBox(FString KeyLabel, float Left, float Top, float Width, float Height, float CooldownFraction, bool bEnoughMana)
{
        FLinearColor ReadyColor = FLinearColor(0.97f, 0.97f, 0.97f, 1.0f);
        FLinearColor CoolingColor = FLinearColor(0.35f, 0.35f, 0.35f, 1.0f);
        FLinearColor RefillColor = FLinearColor(0.72f, 0.72f, 0.72f, 1.0f);
        if (CooldownFraction <= 0.0f)
        {
                DrawBox(UiBorderColor, ReadyColor, Left, Top, Width, Height);
        }
        else
        {
                DrawBox(UiBorderColor, CoolingColor, Left, Top, Width, Height);
                float FilledHeight = Height * (1.0f - CooldownFraction);
                DrawRect(RefillColor, Left, Top + Height - FilledHeight, Width, FilledHeight);
        }
        FLinearColor LabelColor = UiTextColor;
        if (!bEnoughMana)
        {
                LabelColor = UiDownColor;
        }
        float LabelHeight = GetLineHeight(1.0f) / 1.25f;
        DrawPanelTextCentered(KeyLabel, LabelColor, Left + (Width / 2.0f), Top + ((Height - LabelHeight) / 2.0f), 1.0f);
}
void AUnshackledHUD::DrawKeyHint(FString KeyLabel, FString Caption, float Left, float Top)
{
        float KeyWidth = 30.0f;
        float KeyHeight = 18.0f;
        DrawBox(UiBorderColor, FLinearColor(0.97f, 0.97f, 0.97f, 1.0f), Left, Top, KeyWidth, KeyHeight);
        DrawPanelTextCentered(KeyLabel, UiTextColor, Left + (KeyWidth / 2.0f), Top + 1.0f, 0.75f);
        DrawPanelText(Caption, UiTextColor, Left + KeyWidth + 8.0f, Top + 1.0f, 0.8f);
}
void AUnshackledHUD::DrawRetributionBar(AUnshackledPlayerController* MyController)
{
        URetributionComponent* Retribution = MyController->Retribution;
        if (Retribution == nullptr)
        {
                return;
        }
        if (Retribution->GetCooldownRemaining() > 0.0f)
        {
                return;
        }
        TArray<APartyMemberCharacter*> Members;
        for (int32 i = 0; i < Retribution->GetSequenceLength(); i++)
        {
                Members.Add(Retribution->GetSequenceMember(i));
        }
        DrawOrderChain(Members, Retribution->GetProgress(), false, false, TEXT("Retribution order"));
}
void AUnshackledHUD::DrawOrderChain(TArray<APartyMemberCharacter*> Members, int32 Progress, bool bFailed, bool bDone, FString Label)
{
        int32 StepCount = Members.Num();
        if (StepCount <= 0)
        {
                return;
        }
        float Size = RetributionPortraitSize;
        float TotalWidth = (StepCount * Size) + ((StepCount - 1) * RetributionLinkLength);
        float StartLeft = Canvas->SizeX - RetributionRightMargin - TotalWidth;
        float Top = Canvas->SizeY - RetributionBottomMargin - Size;
        FLinearColor DoneColor = FLinearColor(0.2f, 0.75f, 0.3f, 1.0f);
        FLinearColor LabelColor = FLinearColor::White;
        if (bFailed)
        {
                LabelColor = FLinearColor(1.0f, 0.6f, 0.2f, 1.0f);
        }
        if (bDone)
        {
                LabelColor = FLinearColor(0.4f, 1.0f, 0.5f, 1.0f);
        }
        DrawShadowedText(Label, LabelColor, StartLeft, Top - 26.0f, 0.9f);
        for (int32 i = 0; i < StepCount; i++)
        {
                float StepLeft = StartLeft + (i * (Size + RetributionLinkLength));
                if (i > 0)
                {
                        FLinearColor LinkColor = UiBorderColor;
                        if (i <= Progress)
                        {
                                LinkColor = DoneColor;
                        }
                        if (bDone)
                        {
                                LinkColor = DoneColor;
                        }
                        if (bFailed)
                        {
                                LinkColor = UiDownColor;
                        }
                        float LinkY = Top + (Size / 2.0f);
                        DrawRect(FLinearColor::White, StepLeft - RetributionLinkLength, LinkY - 3.0f, RetributionLinkLength, 6.0f);
                        DrawRect(LinkColor, StepLeft - RetributionLinkLength, LinkY - 2.0f, RetributionLinkLength, 4.0f);
                }
                APartyMemberCharacter* Member = Members[i];
                if (Member != nullptr)
                {
                        FLinearColor BorderColor = UiBorderColor;
                        if (i < Progress)
                        {
                                BorderColor = DoneColor;
                        }
                        if (i == Progress)
                        {
                                BorderColor = UiHighlightColor;
                        }
                        if (bDone)
                        {
                                BorderColor = DoneColor;
                        }
                        if (bFailed)
                        {
                                BorderColor = UiDownColor;
                        }
                        DrawPortraitBox(Member->Portrait, StepLeft, Top, Size, BorderColor);
                        if (Member->Portrait == nullptr)
                        {
                                FString Initial = Member->DisplayName.Left(1);
                                DrawPanelTextCentered(Initial, UiTextColor, StepLeft + (Size / 2.0f), Top + 12.0f, 1.3f);
                        }
                }
        }
}
