#include "UI/UnshackledHUD.h"
#include "Characters/PartyMemberCharacter.h"
#include "Components/HealthComponent.h"
#include "Components/StatsComponent.h"
#include "Components/ItemMenuComponent.h"
#include "Components/CharacterInfoComponent.h"
#include "Game/UnshackledGameInstance.h"
#include "Items/ItemRows.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Kismet/GameplayStatics.h"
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
        if (ItemMenu->GetMode() == EItemMenuMode::Artifacts)
        {
                DrawArtifactView(ItemMenu);
        }
        else
        {
                DrawItemView(ItemMenu);
        }
}
void AUnshackledHUD::DrawItemView(UItemMenuComponent* ItemMenu)
{
        float TotalWidth = ItemMenuPanelWidth + ItemMenuGap + ItemSidePanelWidth;
        float Left = (Canvas->SizeX - TotalWidth) / 2.0f;
        float SideLeft = Left + ItemMenuPanelWidth + ItemMenuGap;
        float LabelTop = Canvas->SizeY * ItemMenuTopFraction;
        float PanelTop = LabelTop + 36.0f;
        float Bottom = Canvas->SizeY - 110.0f;
        DrawShadowedText(TEXT("List of items"), FLinearColor::White, Left, LabelTop, 1.5f);
        DrawPanel(Left, PanelTop, ItemMenuPanelWidth, Bottom - PanelTop);
        DrawEntryRows(ItemMenu, Left, PanelTop, ItemMenuPanelWidth, Bottom - PanelTop);
        DrawShadowedText(TEXT("Highlighted item effects:"), FLinearColor::White, SideLeft, LabelTop, 1.5f);
        TArray<FString> Effects;
        FString Description = ItemMenu->GetSelectedDescription();
        if (!Description.IsEmpty())
        {
                Effects.Add(Description);
        }
        float EffectsBottom = DrawTextPanel(TEXT("Effects"), Effects, SideLeft, PanelTop, ItemSidePanelWidth, 110.0f);
        FString PartyLabel = TEXT("Party");
        if (ItemMenu->GetStage() == EItemMenuStage::PickMember)
        {
                PartyLabel = TEXT("Use on who?");
        }
        float PartyLabelTop = EffectsBottom + 24.0f;
        DrawShadowedText(PartyLabel, FLinearColor::White, SideLeft, PartyLabelTop, 1.5f);
        DrawItemPartyPanel(ItemMenu, SideLeft, PartyLabelTop + 36.0f, ItemSidePanelWidth);
        FString Hint = TEXT("Up / Down: choose     Space / A: use     Esc / B or Q: close");
        if (ItemMenu->GetStage() == EItemMenuStage::PickMember)
        {
                Hint = TEXT("Up / Down: choose ally     Space / A: use     Esc / B: back");
        }
        DrawScreenHint(Hint, ItemMenu->GetStatusText());
}
void AUnshackledHUD::DrawArtifactView(UItemMenuComponent* ItemMenu)
{
        float LeftWidth = ItemSidePanelWidth;
        float TotalWidth = LeftWidth + ItemMenuGap + ItemMenuPanelWidth;
        float Left = (Canvas->SizeX - TotalWidth) / 2.0f;
        float ListLeft = Left + LeftWidth + ItemMenuGap;
        float LabelTop = Canvas->SizeY * ItemMenuTopFraction;
        float PanelTop = LabelTop + 36.0f;
        float Bottom = Canvas->SizeY - 110.0f;
        FString EquippedTitle = TEXT("Current ones selected:");
        UUnshackledGameInstance* GameInstanceRef = Cast<UUnshackledGameInstance>(UGameplayStatics::GetGameInstance(this));
        if (GameInstanceRef != nullptr)
        {
                EquippedTitle = FString::Printf(TEXT("Current ones selected (%d / %d):"), GameInstanceRef->GetEquippedCount(), GameInstanceRef->MaxEquippedArtifacts);
        }
        DrawShadowedText(TEXT("Artifacts"), FLinearColor::White, Left, LabelTop, 1.5f);
        float EquippedBottom = DrawTextPanel(EquippedTitle, GetEquippedArtifactNames(), Left, PanelTop, LeftWidth, 130.0f);
        DrawTextPanel(TEXT("Current effects:"), GetEquippedArtifactEffects(), Left, EquippedBottom + 30.0f, LeftWidth, 110.0f);
        DrawShadowedText(TEXT("List of artifacts"), FLinearColor::White, ListLeft, LabelTop, 1.5f);
        float DescriptionHeight = 96.0f;
        float ListHeight = Bottom - PanelTop;
        DrawPanel(ListLeft, PanelTop, ItemMenuPanelWidth, ListHeight);
        DrawEntryRows(ItemMenu, ListLeft, PanelTop, ItemMenuPanelWidth, ListHeight - DescriptionHeight);
        float DescriptionTop = PanelTop + ListHeight - DescriptionHeight;
        DrawRect(UiBorderColor, ListLeft, DescriptionTop, ItemMenuPanelWidth, 2.0f);
        TArray<FString> Lines = WrapText(ItemMenu->GetSelectedDescription(), ItemMenuPanelWidth - 28.0f, 0.95f);
        float LineTop = DescriptionTop + 10.0f;
        float LineHeight = GetLineHeight(0.95f);
        for (int32 i = 0; i < Lines.Num(); i++)
        {
                if (LineTop + LineHeight < PanelTop + ListHeight)
                {
                        DrawPanelText(Lines[i], UiTextColor, ListLeft + 14.0f, LineTop, 0.95f);
                }
                LineTop = LineTop + LineHeight;
        }
        FString Hint = TEXT("Up / Down: choose     Space / A: equip or unequip     Left / Right: character pages     Esc / B or R: close");
        DrawScreenHint(Hint, ItemMenu->GetStatusText());
}
void AUnshackledHUD::DrawEntryRows(UItemMenuComponent* ItemMenu, float Left, float Top, float Width, float Height)
{
        float RowLeft = Left + 10.0f;
        float RowWidth = Width - 20.0f;
        float FirstRowTop = Top + 10.0f;
        int32 Count = ItemMenu->GetEntryCount();
        if (Count == 0)
        {
                FString EmptyText = TEXT("No items");
                if (ItemMenu->GetMode() == EItemMenuMode::Artifacts)
                {
                        EmptyText = TEXT("No artifacts yet: open chests to find them");
                }
                DrawPanelText(EmptyText, UiMutedTextColor, RowLeft + 6.0f, FirstRowTop, 1.0f);
                return;
        }
        int32 VisibleRows = FMath::FloorToInt((Height - 20.0f) / ItemMenuRowHeight);
        if (VisibleRows < 1)
        {
                VisibleRows = 1;
        }
        int32 Selected = ItemMenu->GetSelectedIndex();
        int32 FirstVisible = Selected - (VisibleRows / 2);
        if (FirstVisible > Count - VisibleRows)
        {
                FirstVisible = Count - VisibleRows;
        }
        if (FirstVisible < 0)
        {
                FirstVisible = 0;
        }
        int32 LastVisible = FirstVisible + VisibleRows - 1;
        if (LastVisible > Count - 1)
        {
                LastVisible = Count - 1;
        }
        bool bPickingMember = false;
        if (ItemMenu->GetStage() == EItemMenuStage::PickMember)
        {
                bPickingMember = true;
        }
        float RowTop = FirstRowTop;
        for (int32 i = FirstVisible; i <= LastVisible; i++)
        {
                if (i == Selected)
                {
                        FLinearColor SelectedBorder = UiHighlightColor;
                        if (bPickingMember)
                        {
                                SelectedBorder = UiMutedTextColor;
                        }
                        DrawRect(SelectedBorder, RowLeft - 2.0f, RowTop - 2.0f, RowWidth + 4.0f, ItemMenuRowHeight);
                        DrawRect(UiSelectedFillColor, RowLeft, RowTop, RowWidth, ItemMenuRowHeight - 4.0f);
                }
                DrawPanelText(ItemMenu->GetEntryLabel(i), UiTextColor, RowLeft + 8.0f, RowTop + 3.0f, 1.0f);
                RowTop = RowTop + ItemMenuRowHeight;
        }
        if (FirstVisible > 0)
        {
                DrawPanelText(TEXT("more above"), UiMutedTextColor, Left + Width - 90.0f, Top + 2.0f, 0.7f);
        }
        if (LastVisible < Count - 1)
        {
                DrawPanelText(TEXT("more below"), UiMutedTextColor, Left + Width - 90.0f, Top + Height - 16.0f, 0.7f);
        }
}
void AUnshackledHUD::DrawItemPartyPanel(UItemMenuComponent* ItemMenu, float Left, float Top, float Width)
{
        int32 Count = ItemMenu->GetMemberCount();
        if (Count == 0)
        {
                return;
        }
        float RowHeight = 64.0f;
        float PortraitSize = 48.0f;
        DrawPanel(Left, Top, Width, 8.0f + (Count * RowHeight));
        bool bPickingMember = false;
        if (ItemMenu->GetStage() == EItemMenuStage::PickMember)
        {
                bPickingMember = true;
        }
        for (int32 i = 0; i < Count; i++)
        {
                APartyMemberCharacter* Member = ItemMenu->GetMember(i);
                if (Member != nullptr)
                {
                        float RowTop = Top + 4.0f + (i * RowHeight);
                        if (bPickingMember)
                        {
                                if (i == ItemMenu->GetMemberIndex())
                                {
                                        DrawRect(UiHighlightColor, Left + 4.0f, RowTop, Width - 8.0f, RowHeight);
                                        DrawRect(UiSelectedFillColor, Left + 7.0f, RowTop + 3.0f, Width - 14.0f, RowHeight - 6.0f);
                                }
                        }
                        DrawPortraitBox(Member->Portrait, Left + 14.0f, RowTop + 8.0f, PortraitSize, UiBorderColor);
                        float TextLeft = Left + 14.0f + PortraitSize + 16.0f;
                        float RowBarWidth = Width - (TextLeft - Left) - 16.0f;
                        FLinearColor NameColor = UiTextColor;
                        if (!ItemMenu->CanPickMember(i))
                        {
                                NameColor = UiMutedTextColor;
                        }
                        DrawPanelText(Member->DisplayName, NameColor, TextLeft, RowTop + 4.0f, 0.95f);
                        FString StatusText = GetMemberStatusText(Member);
                        float StatusWidth = 0.0f;
                        float StatusHeight = 0.0f;
                        GetTextSize(StatusText, StatusWidth, StatusHeight, nullptr, 0.8f);
                        DrawPanelText(StatusText, GetMemberStatusColor(Member), TextLeft + RowBarWidth - StatusWidth, RowTop + 6.0f, 0.8f);
                        float MaxMana = Member->Stats->GetFinal(ECharacterStat::MaxMana);
                        DrawResourceBar(TextLeft, RowTop + 25.0f, RowBarWidth, 14.0f, Member->Health->CurrentHealth, Member->Health->MaxHealth, UiHealthColor, true);
                        DrawResourceBar(TextLeft, RowTop + 44.0f, RowBarWidth, 12.0f, Member->Stats->CurrentMana, MaxMana, UiManaColor, true);
                }
        }
}
TArray<FString> AUnshackledHUD::GetEquippedArtifactNames()
{
        TArray<FString> Names;
        UUnshackledGameInstance* GameInstanceRef = Cast<UUnshackledGameInstance>(UGameplayStatics::GetGameInstance(this));
        if (GameInstanceRef == nullptr)
        {
                return Names;
        }
        TArray<FName> EquippedIds = GameInstanceRef->GetEquippedArtifactIds();
        for (int32 i = 0; i < EquippedIds.Num(); i++)
        {
                Names.Add(GameInstanceRef->GetArtifactName(EquippedIds[i]));
        }
        return Names;
}
TArray<FString> AUnshackledHUD::GetEquippedArtifactEffects()
{
        TArray<FString> Effects;
        UUnshackledGameInstance* GameInstanceRef = Cast<UUnshackledGameInstance>(UGameplayStatics::GetGameInstance(this));
        if (GameInstanceRef == nullptr)
        {
                return Effects;
        }
        TArray<FName> EquippedIds = GameInstanceRef->GetEquippedArtifactIds();
        for (int32 i = 0; i < EquippedIds.Num(); i++)
        {
                const FArtifactRow* Row = GameInstanceRef->GetArtifactRow(EquippedIds[i]);
                if (Row != nullptr)
                {
                        Effects.Add(Row->Description.ToString());
                }
        }
        return Effects;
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
        float BodyTop = Top + 60.0f;
        float BodyBottom = Canvas->SizeY - 80.0f;
        float DetailsLeft = PanelLeft + InfoListWidth + 30.0f;
        float DetailsWidth = PanelWidth - InfoListWidth - 30.0f;
        DrawPanel(PanelLeft, BodyTop, InfoListWidth, BodyBottom - BodyTop);
        DrawPanel(DetailsLeft, BodyTop, DetailsWidth, BodyBottom - BodyTop);
        float ListTop = DrawInfoMemberHeader(Info, PanelLeft + 12.0f, BodyTop + 12.0f, InfoListWidth - 24.0f);
        if (Info->GetEntryCount() == 0)
        {
                DrawPanelText(TEXT("No info yet (import DT_CharacterInfo)"), UiMutedTextColor, PanelLeft + 12.0f, ListTop, 0.9f);
        }
        else
        {
                DrawInfoList(Info, PanelLeft + 8.0f, ListTop, InfoListWidth - 16.0f, BodyBottom - 8.0f);
                DrawInfoDetails(Info, DetailsLeft + 18.0f, BodyTop + 14.0f, DetailsWidth - 36.0f);
        }
        FString Hint = TEXT("Left / Right: character     Up / Down: ability     Esc / B or R: close");
        if (Info->IsFromArtifacts())
        {
                Hint = TEXT("Left / Right: character or artifacts     Up / Down: ability     Esc / B: back to artifacts     R: close");
        }
        FLinearColor HintColor = FLinearColor(0.8f, 0.8f, 0.8f, 1.0f);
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
        float Gap = 14.0f;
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
                FLinearColor BorderColor = UiBorderColor;
                FLinearColor FillColor = UiPanelColor;
                FLinearColor TextColor = UiMutedTextColor;
                if (bSelected)
                {
                        BorderColor = UiHighlightColor;
                        FillColor = UiSelectedFillColor;
                        TextColor = UiTextColor;
                }
                DrawBox(BorderColor, FillColor, TabLeft, Top, TabWidth, TabHeight);
                DrawPanelTextCentered(Label, TextColor, TabLeft + (TabWidth / 2.0f), Top + 6.0f, 1.05f);
        }
}
float AUnshackledHUD::DrawInfoMemberHeader(UCharacterInfoComponent* Info, float Left, float Top, float Width)
{
        APartyMemberCharacter* Member = Info->GetMember(Info->GetMemberIndex());
        if (Member == nullptr)
        {
                return Top;
        }
        DrawPortraitBox(Member->Portrait, Left, Top, InfoPortraitSize, UiBorderColor);
        float TextLeft = Left + InfoPortraitSize + 12.0f;
        DrawPanelText(Member->DisplayName, UiTextColor, TextLeft, Top, 1.3f);
        int32 DamageNow = FMath::RoundToInt(Member->Stats->GetFinal(ECharacterStat::Damage));
        int32 DefenseNow = FMath::RoundToInt(Member->Stats->GetFinal(ECharacterStat::Defense));
        float LineTop = Top + GetLineHeight(1.3f);
        DrawPanelText(FString::Printf(TEXT("Damage %d"), DamageNow), UiTextColor, TextLeft, LineTop, 0.9f);
        LineTop = LineTop + GetLineHeight(0.9f);
        DrawPanelText(FString::Printf(TEXT("Defense %d"), DefenseNow), UiTextColor, TextLeft, LineTop, 0.9f);
        float BarTop = Top + InfoPortraitSize + 12.0f;
        float MaxMana = Member->Stats->GetFinal(ECharacterStat::MaxMana);
        DrawResourceBar(Left, BarTop, Width, 14.0f, Member->Health->CurrentHealth, Member->Health->MaxHealth, UiHealthColor, true);
        DrawResourceBar(Left, BarTop + 20.0f, Width, 12.0f, Member->Stats->CurrentMana, MaxMana, UiManaColor, true);
        float HeaderBottom = BarTop + 20.0f + 12.0f + 14.0f;
        DrawRect(UiBorderColor, Left, HeaderBottom - 6.0f, Width, 2.0f);
        return HeaderBottom;
}
void AUnshackledHUD::DrawInfoList(UCharacterInfoComponent* Info, float Left, float Top, float Width, float Bottom)
{
        int32 Count = Info->GetEntryCount();
        int32 VisibleRows = FMath::FloorToInt((Bottom - Top) / InfoRowHeight) - 2;
        if (VisibleRows > InfoVisibleRows)
        {
                VisibleRows = InfoVisibleRows;
        }
        if (VisibleRows < 1)
        {
                VisibleRows = 1;
        }
        int32 Selected = Info->GetEntryIndex();
        int32 FirstVisible = Selected - (VisibleRows / 2);
        if (FirstVisible > Count - VisibleRows)
        {
                FirstVisible = Count - VisibleRows;
        }
        if (FirstVisible < 0)
        {
                FirstVisible = 0;
        }
        int32 LastVisible = FirstVisible + VisibleRows - 1;
        if (LastVisible > Count - 1)
        {
                LastVisible = Count - 1;
        }
        float RowTop = Top;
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
                        DrawPanelText(GetInfoSectionName(bTurnBased), GetInfoSectionColor(bTurnBased), Left + 4.0f, RowTop + 2.0f, 0.85f);
                        RowTop = RowTop + InfoRowHeight;
                }
                if (i == Selected)
                {
                        DrawRect(UiHighlightColor, Left, RowTop - 2.0f, Width, InfoRowHeight);
                        DrawRect(UiSelectedFillColor, Left + 2.0f, RowTop, Width - 4.0f, InfoRowHeight - 4.0f);
                }
                DrawPanelText(Info->GetEntryTitle(i), UiTextColor, Left + 14.0f, RowTop + 1.0f, 1.0f);
                RowTop = RowTop + InfoRowHeight;
        }
        if (FirstVisible > 0)
        {
                DrawPanelText(TEXT("more above"), UiMutedTextColor, Left + Width - 80.0f, Top + 2.0f, 0.7f);
        }
        if (LastVisible < Count - 1)
        {
                DrawPanelText(TEXT("more below"), UiMutedTextColor, Left + Width - 80.0f, RowTop, 0.7f);
        }
}
void AUnshackledHUD::DrawInfoDetails(UCharacterInfoComponent* Info, float Left, float Top, float Width)
{
        int32 Selected = Info->GetEntryIndex();
        bool bTurnBased = Info->IsEntryTurnBased(Selected);
        float LineTop = Top;
        DrawPanelText(GetInfoSectionName(bTurnBased), GetInfoSectionColor(bTurnBased), Left, LineTop, 0.9f);
        LineTop = LineTop + GetLineHeight(0.9f);
        DrawPanelText(Info->GetEntryTitle(Selected), UiTextColor, Left, LineTop, 1.5f);
        LineTop = LineTop + GetLineHeight(1.5f);
        FString CostText = Info->GetSelectedCostText();
        if (!CostText.IsEmpty())
        {
                FLinearColor CostColor = FLinearColor(0.1f, 0.3f, 0.65f, 1.0f);
                DrawPanelText(CostText, CostColor, Left, LineTop, 0.95f);
                LineTop = LineTop + GetLineHeight(0.95f);
        }
        DrawRect(UiBorderColor, Left, LineTop + 4.0f, Width, 2.0f);
        LineTop = LineTop + 14.0f;
        TArray<FString> Lines = WrapParagraphs(Info->GetSelectedText(), Width, InfoTextScale);
        float LineHeight = GetLineHeight(InfoTextScale);
        for (int32 i = 0; i < Lines.Num(); i++)
        {
                DrawPanelText(Lines[i], UiTextColor, Left, LineTop, InfoTextScale);
                LineTop = LineTop + LineHeight;
        }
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
                return FLinearColor(0.7f, 0.3f, 0.0f, 1.0f);
        }
        return FLinearColor(0.1f, 0.3f, 0.7f, 1.0f);
}
