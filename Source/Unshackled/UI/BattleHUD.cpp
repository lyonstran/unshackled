#include "UI/BattleHUD.h"
#include "Battle/TurnBattleManager.h"
#include "Battle/BattleMoveRow.h"
#include "Battle/BossMoveRow.h"
#include "Characters/UnshackledCharacterBase.h"
#include "Characters/PartyMemberCharacter.h"
#include "Characters/BattleEnemyCharacter.h"
#include "Characters/BossCharacter.h"
#include "Components/HealthComponent.h"
#include "Components/StatsComponent.h"
#include "Components/CharacterInfoComponent.h"
#include "Player/BattleController.h"
#include "Engine/DataTable.h"
#include "Game/UnshackledGameInstance.h"
#include "Items/ItemRows.h"
#include "PaperFlipbookComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
void ABattleHUD::DrawExtraHUD()
{
	ReadMouse();
	bHasTooltip = false;
	ATurnBattleManager* Manager = FindManager();
	if (Manager == nullptr)
	{
		return;
	}
	if (Manager->IsIntroPlaying())
	{
		return;
	}
	for (int32 i = 0; i < Manager->GetPartyCount(); i++)
	{
		DrawMemberOverlay(Manager, i);
	}
	for (int32 i = 0; i < Manager->GetEnemyCount(); i++)
	{
		DrawEnemyOverlay(Manager, i);
	}
	DrawPhaseLabel(Manager);
	if (bShowIncomingAttacks)
	{
		DrawTelegraphList(Manager);
	}
	DrawPartyCards(Manager);
	DrawBattleRetribution(Manager);
	DrawHintText(Manager);
	bool bLogShown = DrawBattleLog(Manager);
	if (!bLogShown)
	{
		DrawTooltip();
	}
}
ATurnBattleManager* ABattleHUD::FindManager() const
{
	TActorIterator<ATurnBattleManager> It(GetWorld());
	if (It)
	{
		return *It;
	}
	return nullptr;
}
bool ABattleHUD::ShouldDrawWorldBars(AUnshackledCharacterBase* Character)
{
	return false;
}
bool ABattleHUD::ShouldCenterMessages()
{
	return true;
}
float ABattleHUD::GetMessagesTop()
{
	return BossTopMargin + BattleMessageTopOffset;
}
void ABattleHUD::ReadMouse()
{
	bMouseValid = false;
	APlayerController* OwningController = GetOwningPlayerController();
	if (OwningController == nullptr)
	{
		return;
	}
	float NewX = 0.0f;
	float NewY = 0.0f;
	if (OwningController->GetMousePosition(NewX, NewY))
	{
		MouseX = NewX;
		MouseY = NewY;
		bMouseValid = true;
	}
}
void ABattleHUD::OfferTooltip(float Left, float Top, float Width, float Height, FString Title, FString Body)
{
	if (!bMouseValid)
	{
		return;
	}
	if (MouseX < Left)
	{
		return;
	}
	if (MouseX > Left + Width)
	{
		return;
	}
	if (MouseY < Top)
	{
		return;
	}
	if (MouseY > Top + Height)
	{
		return;
	}
	bHasTooltip = true;
	TooltipTitle = Title;
	TooltipBody = Body;
}
void ABattleHUD::DrawTooltip()
{
	if (!bHasTooltip)
	{
		return;
	}
	if (UGameplayStatics::IsGamePaused(this))
	{
		return;
	}
	float TextWidth = TooltipWidth - 24.0f;
	TArray<FString> Lines = WrapParagraphs(TooltipBody, TextWidth, 0.9f);
	float TitleHeight = GetLineHeight(1.05f);
	float LineHeight = GetLineHeight(0.9f);
	float Height = 10.0f + TitleHeight + 4.0f + (Lines.Num() * LineHeight) + 8.0f;
	float Left = MouseX + 18.0f;
	float Top = MouseY + 18.0f;
	if (Left + TooltipWidth > Canvas->SizeX - 8.0f)
	{
		Left = MouseX - TooltipWidth - 12.0f;
	}
	if (Top + Height > Canvas->SizeY - 8.0f)
	{
		Top = Canvas->SizeY - 8.0f - Height;
	}
	if (Top < 8.0f)
	{
		Top = 8.0f;
	}
	DrawBox(UiHighlightColor, UiPanelColor, Left, Top, TooltipWidth, Height);
	DrawPanelText(TooltipTitle, UiTextColor, Left + 12.0f, Top + 8.0f, 1.05f);
	float LineTop = Top + 10.0f + TitleHeight + 4.0f;
	for (int32 i = 0; i < Lines.Num(); i++)
	{
		DrawPanelText(Lines[i], UiTextColor, Left + 12.0f, LineTop, 0.9f);
		LineTop = LineTop + LineHeight;
	}
}
void ABattleHUD::DrawPhaseLabel(ATurnBattleManager* Manager)
{
	EBattleState State = Manager->GetState();
	if (State == EBattleState::Won)
	{
		return;
	}
	if (State == EBattleState::Lost)
	{
		return;
	}
	FString Label = FString::Printf(TEXT("Round %d  -  Your turn"), Manager->GetRound());
	if (State == EBattleState::BossPhase)
	{
		Label = FString::Printf(TEXT("Round %d  -  Enemy turn"), Manager->GetRound());
	}
	float TextWidth = 0.0f;
	float TextHeight = 0.0f;
	GetTextSize(Label, TextWidth, TextHeight, nullptr, 1.1f);
	float PanelWidth = TextWidth + 32.0f;
	float Left = (Canvas->SizeX - PanelWidth) / 2.0f;
	DrawPanel(Left, BossTopMargin, PanelWidth, TextHeight + 10.0f);
	DrawPanelTextCentered(Label, UiTextColor, Canvas->SizeX / 2.0f, BossTopMargin + 5.0f, 1.1f);
}
void ABattleHUD::DrawHintText(ATurnBattleManager* Manager)
{
	if (Manager->GetState() != EBattleState::PlayerPhase)
	{
		return;
	}
	EBattleMenuStage Stage = Manager->GetMenuStage();
	FString Hint = TEXT("Left / Right: choose member     Space: select     R: character info     L: battle log     Mouse: hover for details");
	if (Stage == EBattleMenuStage::PickCommand)
	{
		Hint = TEXT("Up / Down: choose     Space: confirm     Esc: back     R: character info     L: battle log");
	}
	if (Stage == EBattleMenuStage::PickAction)
	{
		Hint = TEXT("Up / Down: choose move     Space: confirm     Esc: back     Hover a move for full details");
	}
	if (Stage == EBattleMenuStage::PickItem)
	{
		Hint = TEXT("Up / Down: choose item     Space: confirm     Esc: back");
	}
	if (Stage == EBattleMenuStage::PickTarget)
	{
		Hint = TEXT("Left / Right: choose ally     Space: confirm     Esc: back");
		if (Manager->IsPickingItemTarget())
		{
			Hint = TEXT("Left / Right: choose who gets the item     Space: use     Esc: back");
		}
	}
	if (Stage == EBattleMenuStage::PickEnemy)
	{
		Hint = TEXT("Left / Right: choose enemy     Space: confirm     Esc: back");
		if (Manager->GetFirstEnemyPick() >= 0)
		{
			Hint = TEXT("Left / Right: choose the second target     Space: confirm     Esc: back");
		}
	}
	float TextWidth = 0.0f;
	float TextHeight = 0.0f;
	GetTextSize(Hint, TextWidth, TextHeight, nullptr, 0.85f);
	DrawShadowedText(Hint, FLinearColor(0.9f, 0.9f, 0.9f, 1.0f), (Canvas->SizeX - TextWidth) / 2.0f, BossTopMargin + 42.0f, 0.85f);
}
void ABattleHUD::DrawTelegraphList(ATurnBattleManager* Manager)
{
	int32 Count = Manager->GetPendingCount();
	if (Count == 0)
	{
		return;
	}
	float Left = Canvas->SizeX - TelegraphWidth - TelegraphRightMargin;
	float Top = TelegraphTopMargin;
	DrawShadowedText(TEXT("Incoming attacks (debug)"), FLinearColor::White, Left, Top - 24.0f, 0.9f);
	for (int32 i = 0; i < Count; i++)
	{
		int32 ActionsLeft = Manager->GetPendingActionsLeft(i);
		FLinearColor BorderColor = UiHighlightColor;
		if (ActionsLeft <= 1)
		{
			BorderColor = UiDownColor;
		}
		DrawBox(BorderColor, UiPanelColor, Left, Top, TelegraphWidth, TelegraphHeight);
		DrawPanelText(Manager->GetPendingName(i), UiTextColor, Left + 8.0f, Top + 4.0f, 0.95f);
		FString TimingText = FString::Printf(TEXT("Lands in %d actions"), ActionsLeft);
		if (ActionsLeft == 1)
		{
			TimingText = TEXT("Lands next action!");
		}
		DrawPanelText(TimingText, UiTextColor, Left + 8.0f, Top + 22.0f, 0.8f);
		Top = Top + TelegraphHeight + TelegraphGap + 6.0f;
	}
}
FVector2D ABattleHUD::GetHeadScreenPoint(AUnshackledCharacterBase* Character)
{
	FVector Location = Character->GetActorLocation();
	float TopX = Location.X + OverlayMinHeadOffset;
	UPaperFlipbookComponent* SpriteComponent = Character->GetSprite();
	if (SpriteComponent != nullptr)
	{
		if (SpriteComponent->GetFlipbook() != nullptr)
		{
			FBox SpriteBox = SpriteComponent->Bounds.GetBox();
			TopX = SpriteBox.Max.X + 8.0f;
		}
	}
	FVector ScreenPoint = Project(FVector(TopX, Location.Y, Location.Z));
	return FVector2D(ScreenPoint.X, ScreenPoint.Y);
}
bool ABattleHUD::IsAllyTargeted(ATurnBattleManager* Manager, int32 MemberIndex)
{
	if (Manager->GetState() != EBattleState::PlayerPhase)
	{
		return false;
	}
	if (Manager->GetMenuStage() != EBattleMenuStage::PickTarget)
	{
		return false;
	}
	return MemberIndex == Manager->GetMenuTargetIndex();
}
FLinearColor ABattleHUD::GetEnemyTargetColor(ATurnBattleManager* Manager, int32 EnemyIndex)
{
	FLinearColor NoColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.0f);
	if (Manager->GetState() != EBattleState::PlayerPhase)
	{
		return NoColor;
	}
	if (Manager->GetMenuStage() != EBattleMenuStage::PickEnemy)
	{
		return NoColor;
	}
	if (EnemyIndex == Manager->GetMenuEnemyIndex())
	{
		return FLinearColor(0.3f, 0.9f, 1.0f, 1.0f);
	}
	if (EnemyIndex == Manager->GetFirstEnemyPick())
	{
		return UiHighlightColor;
	}
	return NoColor;
}
void ABattleHUD::DrawMemberOverlay(ATurnBattleManager* Manager, int32 MemberIndex)
{
	APartyMemberCharacter* Member = Manager->GetPartyMember(MemberIndex);
	if (Member == nullptr)
	{
		return;
	}
	if (Member->IsHidden())
	{
		return;
	}
	FVector2D Head = GetHeadScreenPoint(Member);
	float Bottom = Head.Y - 4.0f;
	if (!Member->Health->IsDead())
	{
		GatherStatusBoxes(Manager, Member, MemberIndex, -1);
		Bottom = DrawStatusBoxRow(Head.X, Bottom) - 6.0f;
	}
	float BarLeft = Head.X - (MemberBarWidth / 2.0f);
	float ManaTop = Bottom - 7.0f;
	float HealthTop = ManaTop - 6.0f - 11.0f;
	if (IsAllyTargeted(Manager, MemberIndex))
	{
		FLinearColor TargetColor = FLinearColor(0.3f, 0.9f, 1.0f, 1.0f);
		DrawRect(TargetColor, BarLeft - 6.0f, HealthTop - 6.0f, MemberBarWidth + 12.0f, (ManaTop + 7.0f - HealthTop) + 12.0f);
	}
	float MaxMana = Member->Stats->GetFinal(ECharacterStat::MaxMana);
	DrawResourceBar(BarLeft, HealthTop, MemberBarWidth, 11.0f, Member->Health->CurrentHealth, Member->Health->MaxHealth, UiHealthColor, false);
	DrawResourceBar(BarLeft, ManaTop, MemberBarWidth, 7.0f, Member->Stats->CurrentMana, MaxMana, UiManaColor, false);
	FString BarText = FString::Printf(TEXT("HP %d / %d|MP %d / %d"), FMath::CeilToInt(Member->Health->CurrentHealth), FMath::CeilToInt(Member->Health->MaxHealth), FMath::FloorToInt(Member->Stats->CurrentMana), FMath::CeilToInt(MaxMana));
	OfferTooltip(BarLeft, HealthTop, MemberBarWidth, (ManaTop + 7.0f) - HealthTop, Member->DisplayName, BarText);
}
void ABattleHUD::DrawEnemyOverlay(ATurnBattleManager* Manager, int32 EnemyIndex)
{
	AUnshackledCharacterBase* Enemy = Manager->GetEnemy(EnemyIndex);
	if (Enemy == nullptr)
	{
		return;
	}
	if (Enemy->IsHidden())
	{
		return;
	}
	bool bIsBoss = false;
	if (Enemy == Manager->GetBoss())
	{
		bIsBoss = true;
	}
	if (!bIsBoss)
	{
		if (!Manager->IsEnemyAlive(EnemyIndex))
		{
			return;
		}
	}
	float OverlayBarWidth = SummonBarWidth;
	float OverlayBarHeight = 10.0f;
	float NameScale = 0.85f;
	if (bIsBoss)
	{
		OverlayBarWidth = BossBarWidth;
		OverlayBarHeight = BossBarHeight;
		NameScale = 1.3f;
	}
	FVector2D Head = GetHeadScreenPoint(Enemy);
	GatherStatusBoxes(Manager, Enemy, -1, EnemyIndex);
	float Bottom = DrawStatusBoxRow(Head.X, Head.Y - 4.0f) - 6.0f;
	float BarLeft = Head.X - (OverlayBarWidth / 2.0f);
	float BarTop = Bottom - OverlayBarHeight;
	FLinearColor TargetColor = GetEnemyTargetColor(Manager, EnemyIndex);
	if (TargetColor.A > 0.0f)
	{
		DrawRect(TargetColor, BarLeft - 6.0f, BarTop - 6.0f, OverlayBarWidth + 12.0f, OverlayBarHeight + 12.0f);
	}
	FLinearColor EnemyHealthColor = FLinearColor(0.82f, 0.2f, 0.2f, 1.0f);
	DrawResourceBar(BarLeft, BarTop, OverlayBarWidth, OverlayBarHeight, Enemy->Health->CurrentHealth, Enemy->Health->MaxHealth, EnemyHealthColor, bIsBoss);
	FString Name = Manager->GetEnemyName(EnemyIndex);
	float NameWidth = 0.0f;
	float NameHeight = 0.0f;
	GetTextSize(Name, NameWidth, NameHeight, nullptr, NameScale);
	float NameTop = BarTop - NameHeight - 4.0f;
	DrawShadowedText(Name, FLinearColor::White, Head.X - (NameWidth / 2.0f), NameTop, NameScale);
	int32 DamageNow = FMath::RoundToInt(Enemy->Stats->GetFinal(ECharacterStat::Damage));
	int32 DefenseNow = FMath::RoundToInt(Enemy->Stats->GetFinal(ECharacterStat::Defense));
	FString BarText = FString::Printf(TEXT("HP %d / %d|Damage %d   Defense %d"), FMath::CeilToInt(Enemy->Health->CurrentHealth), FMath::CeilToInt(Enemy->Health->MaxHealth), DamageNow, DefenseNow);
	OfferTooltip(BarLeft, NameTop, OverlayBarWidth, (BarTop + OverlayBarHeight) - NameTop, Name, BarText);
}
void ABattleHUD::AddStatusBox(FString Label, FString Title, FString Body, bool bHarmful)
{
	BoxLabels.Add(Label);
	BoxTitles.Add(Title);
	BoxBodies.Add(Body);
	BoxHarmful.Add(bHarmful);
}
void ABattleHUD::GatherStatusBoxes(ATurnBattleManager* Manager, AUnshackledCharacterBase* Character, int32 MemberIndex, int32 EnemyIndex)
{
	BoxLabels.Empty();
	BoxTitles.Empty();
	BoxBodies.Empty();
	BoxHarmful.Empty();
	GatherModifierBoxes(Manager, Character);
	if (Character->Health->Shield > 0.0f)
	{
		int32 ShieldAmount = FMath::CeilToInt(Character->Health->Shield);
		AddStatusBox(TEXT("Sh"), TEXT("Shield"), FString::Printf(TEXT("Absorbs the next %d damage before health is lost."), ShieldAmount), false);
	}
	if (MemberIndex >= 0)
	{
		if (Manager->IsMemberBlocking(MemberIndex))
		{
			AddStatusBox(TEXT("Bl"), TEXT("Blocking"), TEXT("Takes less damage until this member acts again."), false);
		}
		APartyMemberCharacter* Member = Cast<APartyMemberCharacter>(Character);
		if (Member != nullptr)
		{
			FString CardNote = Member->GetBattleCardNote();
			if (!CardNote.IsEmpty())
			{
				AddNoteBoxes(CardNote, false);
			}
		}
		FString EnemyNote = Manager->GetEnemyNotesForMember(MemberIndex);
		if (!EnemyNote.IsEmpty())
		{
			AddNoteBoxes(EnemyNote, true);
		}
	}
	if (EnemyIndex >= 0)
	{
		ABattleEnemyCharacter* EnemyCharacter = Cast<ABattleEnemyCharacter>(Character);
		if (EnemyCharacter != nullptr)
		{
			FString StatusNote = EnemyCharacter->GetStatusNote(Manager);
			if (!StatusNote.IsEmpty())
			{
				AddNoteBoxes(StatusNote, false);
			}
		}
	}
}
bool ABattleHUD::ShouldShowModifier(FStatModifier Modifier)
{
	if (Modifier.SourceId.IsNone())
	{
		return false;
	}
	if (Modifier.SourceId == FName(TEXT("ArtifactBonus")))
	{
		return false;
	}
	if (Modifier.Flag != EStatusFlag::None)
	{
		return true;
	}
	if (FMath::IsNearlyZero(Modifier.Amount))
	{
		return false;
	}
	return true;
}
void ABattleHUD::GatherModifierBoxes(ATurnBattleManager* Manager, AUnshackledCharacterBase* Character)
{
	UStatsComponent* Stats = Character->Stats;
	int32 Count = Stats->GetModifierCount();
	TArray<FName> SourceIds;
	for (int32 i = 0; i < Count; i++)
	{
		FStatModifier Modifier = Stats->GetModifierAt(i);
		if (ShouldShowModifier(Modifier))
		{
			if (!SourceIds.Contains(Modifier.SourceId))
			{
				SourceIds.Add(Modifier.SourceId);
			}
		}
	}
	for (int32 s = 0; s < SourceIds.Num(); s++)
	{
		FString Body;
		bool bHarmful = false;
		int32 MostStacks = 1;
		for (int32 i = 0; i < Count; i++)
		{
			FStatModifier Modifier = Stats->GetModifierAt(i);
			if (Modifier.SourceId == SourceIds[s])
			{
				if (ShouldShowModifier(Modifier))
				{
					FString Line = DescribeModifier(Modifier);
					if (Body.IsEmpty())
					{
						Body = Line;
					}
					else
					{
						Body = Body + TEXT("|") + Line;
					}
					if (Stats->IsModifierHarmful(i))
					{
						bHarmful = true;
					}
					if (Modifier.Stacks > MostStacks)
					{
						MostStacks = Modifier.Stacks;
					}
				}
			}
		}
		FString Title = GetSourceDisplayName(Manager, SourceIds[s]);
		FString Label = MakeShortLabel(Title);
		bool bHideBox = false;
		const FStatusInfoRow* InfoRow = FindStatusRow(SourceIds[s].ToString());
		if (InfoRow != nullptr)
		{
			bHideBox = InfoRow->bHidden;
			Title = InfoRow->DisplayName.ToString();
			if (!InfoRow->Short.IsEmpty())
			{
				Label = InfoRow->Short;
			}
			Body = InfoRow->Description.ToString() + TEXT("|") + Body;
		}
		if (MostStacks > 1)
		{
			Label = Label + FString::FromInt(MostStacks);
		}
		if (!bHideBox)
		{
			AddStatusBox(Label, Title, Body, bHarmful);
		}
	}
}
float ABattleHUD::DrawStatusBoxRow(float CenterX, float Bottom)
{
	int32 Count = BoxLabels.Num();
	if (Count == 0)
	{
		return Bottom;
	}
	float Gap = 6.0f;
	TArray<float> Widths;
	float TotalWidth = 0.0f;
	for (int32 i = 0; i < Count; i++)
	{
		float LabelWidth = 0.0f;
		float LabelHeight = 0.0f;
		GetTextSize(BoxLabels[i], LabelWidth, LabelHeight, nullptr, 0.75f);
		float BoxWidth = LabelWidth + 8.0f;
		if (BoxWidth < StatusBoxSize)
		{
			BoxWidth = StatusBoxSize;
		}
		Widths.Add(BoxWidth);
		TotalWidth = TotalWidth + BoxWidth;
		if (i > 0)
		{
			TotalWidth = TotalWidth + Gap;
		}
	}
	float Left = CenterX - (TotalWidth / 2.0f);
	float Top = Bottom - StatusBoxSize;
	FLinearColor GoodColor = FLinearColor(0.15f, 0.55f, 0.25f, 1.0f);
	for (int32 i = 0; i < Count; i++)
	{
		FLinearColor BorderColor = GoodColor;
		if (BoxHarmful[i])
		{
			BorderColor = UiDownColor;
		}
		DrawRect(BorderColor, Left - 2.0f, Top - 2.0f, Widths[i] + 4.0f, StatusBoxSize + 4.0f);
		DrawRect(UiPanelColor, Left, Top, Widths[i], StatusBoxSize);
		DrawPanelTextCentered(BoxLabels[i], UiTextColor, Left + (Widths[i] / 2.0f), Top + 4.0f, 0.75f);
		OfferTooltip(Left - 2.0f, Top - 2.0f, Widths[i] + 4.0f, StatusBoxSize + 4.0f, BoxTitles[i], BoxBodies[i]);
		Left = Left + Widths[i] + Gap;
	}
	return Top - 2.0f;
}
FString ABattleHUD::GetSourceDisplayName(ATurnBattleManager* Manager, FName SourceId)
{
	const FBossMoveRow* BossMove = Manager->GetBossMove(SourceId);
	if (BossMove != nullptr)
	{
		FString BossMoveName = BossMove->DisplayName.ToString();
		if (!BossMoveName.IsEmpty())
		{
			return BossMoveName;
		}
	}
	const FBattleMoveRow* Move = Manager->GetMove(SourceId);
	if (Move != nullptr)
	{
		FString MoveName = Move->DisplayName.ToString();
		if (!MoveName.IsEmpty())
		{
			return MoveName;
		}
	}
	FString Raw = SourceId.ToString();
	FString Result;
	for (int32 i = 0; i < Raw.Len(); i++)
	{
		TCHAR Letter = Raw[i];
		if (Letter == TEXT('_'))
		{
			Result.AppendChar(TEXT(' '));
		}
		else
		{
			if (i > 0)
			{
				if (FChar::IsUpper(Letter))
				{
					if (FChar::IsLower(Raw[i - 1]))
					{
						Result.AppendChar(TEXT(' '));
					}
				}
			}
			Result.AppendChar(Letter);
		}
	}
	return Result;
}
FString ABattleHUD::MakeShortLabel(FString Name)
{
	TArray<FString> Words;
	Name.ParseIntoArray(Words, TEXT(" "), true);
	if (Words.Num() >= 2)
	{
		FString Label = Words[0].Left(1) + Words[1].Left(1);
		return Label.ToUpper();
	}
	if (Words.Num() == 1)
	{
		return Words[0].Left(2);
	}
	return TEXT("?");
}
FString ABattleHUD::GetStatName(ECharacterStat Stat)
{
	if (Stat == ECharacterStat::MaxHealth)
	{
		return TEXT("Max health");
	}
	if (Stat == ECharacterStat::MaxMana)
	{
		return TEXT("Max mana");
	}
	if (Stat == ECharacterStat::Damage)
	{
		return TEXT("Attack");
	}
	if (Stat == ECharacterStat::Defense)
	{
		return TEXT("Defense");
	}
	if (Stat == ECharacterStat::Speed)
	{
		return TEXT("Speed");
	}
	if (Stat == ECharacterStat::IncomingDamage)
	{
		return TEXT("Damage taken");
	}
	if (Stat == ECharacterStat::Lifesteal)
	{
		return TEXT("Lifesteal");
	}
	if (Stat == ECharacterStat::Reflect)
	{
		return TEXT("Reflects damage");
	}
	return TEXT("Poison");
}
FString ABattleHUD::FormatSigned(float Value, bool bPercent)
{
	float Rounded = FMath::RoundToFloat(Value * 10.0f) / 10.0f;
	FString Number;
	if (FMath::IsNearlyEqual(Rounded, FMath::RoundToFloat(Rounded)))
	{
		Number = FString::FromInt(FMath::RoundToInt(Rounded));
	}
	else
	{
		Number = FString::Printf(TEXT("%.1f"), Rounded);
	}
	if (Rounded >= 0.0f)
	{
		Number = TEXT("+") + Number;
	}
	if (bPercent)
	{
		Number = Number + TEXT("%");
	}
	return Number;
}
FString ABattleHUD::DescribeModifier(FStatModifier Modifier)
{
	float Total = Modifier.Amount * Modifier.Stacks;
	FString Text;
	if (Modifier.Flag == EStatusFlag::Root)
	{
		Text = TEXT("Rooted: cannot move");
	}
	else if (Modifier.Flag == EStatusFlag::Stun)
	{
		Text = TEXT("Stunned: cannot act");
	}
	else if (Modifier.Flag == EStatusFlag::Freeze)
	{
		Text = TEXT("Frozen: cannot act");
	}
	else if (Modifier.Stat == ECharacterStat::Poison)
	{
		FString PoisonAmount = FormatSigned(Total * 100.0f, true);
		PoisonAmount = PoisonAmount.Replace(TEXT("+"), TEXT(""));
		Text = FString::Printf(TEXT("Poison: loses %s of max health each round"), *PoisonAmount);
	}
	else
	{
		bool bPercent = false;
		float ShownValue = Total;
		if (Modifier.Kind == EModifierKind::Percent)
		{
			bPercent = true;
			ShownValue = Total * 100.0f;
		}
		Text = GetStatName(Modifier.Stat) + TEXT(" ") + FormatSigned(ShownValue, bPercent);
	}
	if (Modifier.MaxStacks > 1)
	{
		Text = Text + FString::Printf(TEXT(" (%d / %d stacks)"), Modifier.Stacks, Modifier.MaxStacks);
	}
	if (Modifier.TurnsLeft > 0)
	{
		Text = Text + FString::Printf(TEXT(", %d rounds left"), Modifier.TurnsLeft);
	}
	if (Modifier.HitsRemaining > 0)
	{
		Text = Text + FString::Printf(TEXT(", next %d hits"), Modifier.HitsRemaining);
	}
	return Text;
}
bool ABattleHUD::IsMenuOpenFor(ATurnBattleManager* Manager, int32 MemberIndex)
{
	if (Manager->GetState() != EBattleState::PlayerPhase)
	{
		return false;
	}
	if (MemberIndex != Manager->GetMenuMemberIndex())
	{
		return false;
	}
	if (Manager->GetMenuStage() == EBattleMenuStage::PickMember)
	{
		return false;
	}
	return true;
}
void ABattleHUD::DrawPartyCards(ATurnBattleManager* Manager)
{
	int32 Count = Manager->GetPartyCount();
	if (Count == 0)
	{
		return;
	}
	float Top = Canvas->SizeY - BattleBottomMargin - BattleCardHeight;
	int32 MenuCard = -1;
	float MenuCardLeft = 0.0f;
	for (int32 i = 0; i < Count; i++)
	{
		float Left = BattleCardsLeft + (i * (BattleCardWidth + BattleCardGap));
		DrawPartyCard(Manager, i, Left, Top);
		if (IsMenuOpenFor(Manager, i))
		{
			MenuCard = i;
			MenuCardLeft = Left;
		}
	}
	if (MenuCard >= 0)
	{
		DrawCommandBubble(Manager, MenuCardLeft, Top);
	}
}
void ABattleHUD::DrawPartyCard(ATurnBattleManager* Manager, int32 MemberIndex, float Left, float Top)
{
	APartyMemberCharacter* Member = Manager->GetPartyMember(MemberIndex);
	if (Member == nullptr)
	{
		return;
	}
	bool bSelected = false;
	if (Manager->GetState() == EBattleState::PlayerPhase)
	{
		if (MemberIndex == Manager->GetMenuMemberIndex())
		{
			bSelected = true;
		}
	}
	FLinearColor BorderColor = UiBorderColor;
	FLinearColor FillColor = UiPanelColor;
	if (bSelected)
	{
		BorderColor = UiHighlightColor;
		FillColor = UiSelectedFillColor;
	}
	if (IsAllyTargeted(Manager, MemberIndex))
	{
		BorderColor = FLinearColor(0.3f, 0.9f, 1.0f, 1.0f);
	}
	DrawBox(BorderColor, FillColor, Left, Top, BattleCardWidth, BattleCardHeight);
	DrawPanelText(Member->DisplayName, UiTextColor, Left + 8.0f, Top + 4.0f, 0.9f);
	float PortraitSize = BattleCardWidth - 24.0f;
	float PortraitTop = Top + 24.0f;
	DrawPortraitBox(Member->Portrait, Left + 12.0f, PortraitTop, PortraitSize, UiBorderColor);
	float BarLeft = Left + 8.0f;
	float CardBarWidth = BattleCardWidth - 16.0f;
	float HealthTop = PortraitTop + PortraitSize + 8.0f;
	float ManaTop = HealthTop + 16.0f;
	float MaxMana = Member->Stats->GetFinal(ECharacterStat::MaxMana);
	DrawResourceBar(BarLeft, HealthTop, CardBarWidth, 12.0f, Member->Health->CurrentHealth, Member->Health->MaxHealth, UiHealthColor, true);
	DrawResourceBar(BarLeft, ManaTop, CardBarWidth, 10.0f, Member->Stats->CurrentMana, MaxMana, UiManaColor, true);
	FString StatusText;
	bool bDim = false;
	if (Member->Health->IsDead())
	{
		StatusText = TEXT("Down");
		bDim = true;
	}
	else
	{
		if (!Manager->CanMemberAct(MemberIndex))
		{
			StatusText = TEXT("Done");
			bDim = true;
		}
	}
	if (bDim)
	{
		FLinearColor DimColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.4f);
		DrawRect(DimColor, Left, Top, BattleCardWidth, BattleCardHeight);
		float StatusWidth = 0.0f;
		float StatusHeight = 0.0f;
		GetTextSize(StatusText, StatusWidth, StatusHeight, nullptr, 1.3f);
		float StatusLeft = Left + ((BattleCardWidth - StatusWidth) / 2.0f);
		float StatusTop = PortraitTop + ((PortraitSize - StatusHeight) / 2.0f);
		DrawShadowedText(StatusText, FLinearColor::White, StatusLeft, StatusTop, 1.3f);
	}
	int32 DamageNow = FMath::RoundToInt(Member->Stats->GetFinal(ECharacterStat::Damage));
	int32 DefenseNow = FMath::RoundToInt(Member->Stats->GetFinal(ECharacterStat::Defense));
	FString CardText = FString::Printf(TEXT("HP %d / %d|MP %d / %d|Damage %d   Defense %d"), FMath::CeilToInt(Member->Health->CurrentHealth), FMath::CeilToInt(Member->Health->MaxHealth), FMath::FloorToInt(Member->Stats->CurrentMana), FMath::CeilToInt(MaxMana), DamageNow, DefenseNow);
	OfferTooltip(Left, Top, BattleCardWidth, BattleCardHeight, Member->DisplayName, CardText);
}
void ABattleHUD::DrawCommandBubble(ATurnBattleManager* Manager, float CardLeft, float CardTop)
{
	int32 Count = Manager->GetMenuCommandCount();
	float Height = (Count * ActionRowHeight) + 12.0f;
	float Left = CardLeft;
	float Bottom = CardTop - 18.0f;
	float Top = Bottom - Height;
	DrawPanel(Left, Top, CommandPanelWidth, Height);
	float TailCenter = Left + 32.0f;
	DrawRect(UiBorderColor, TailCenter - 9.0f, Bottom + UiBorderThickness, 18.0f, 4.0f);
	DrawRect(UiBorderColor, TailCenter - 6.0f, Bottom + UiBorderThickness + 4.0f, 12.0f, 4.0f);
	DrawRect(UiBorderColor, TailCenter - 3.0f, Bottom + UiBorderThickness + 8.0f, 6.0f, 4.0f);
	int32 Highlight = Manager->GetMenuCommandIndex();
	for (int32 c = 0; c < Count; c++)
	{
		float RowTop = Top + 6.0f + (c * ActionRowHeight);
		bool bSelected = false;
		if (c == Highlight)
		{
			bSelected = true;
		}
		FString Label = Manager->GetCommandLabel(c);
		DrawSubmenuRow(Label, Left + 6.0f, RowTop, CommandPanelWidth - 12.0f, bSelected, Manager->IsCommandUsable(c));
		OfferTooltip(Left, RowTop, CommandPanelWidth, ActionRowHeight, Label, GetCommandTooltipText(Manager, c));
	}
	EBattleMenuStage Stage = Manager->GetMenuStage();
	float SubLeft = Left + CommandPanelWidth + 14.0f;
	bool bShowMoves = false;
	bool bShowItems = false;
	if (Stage == EBattleMenuStage::PickAction)
	{
		bShowMoves = true;
	}
	if (Stage == EBattleMenuStage::PickItem)
	{
		bShowItems = true;
	}
	if (Stage == EBattleMenuStage::PickEnemy)
	{
		if (Manager->GetReturnStage() == EBattleMenuStage::PickAction)
		{
			bShowMoves = true;
		}
	}
	if (Stage == EBattleMenuStage::PickTarget)
	{
		if (Manager->IsPickingItemTarget())
		{
			bShowItems = true;
		}
		else
		{
			if (Manager->GetReturnStage() == EBattleMenuStage::PickAction)
			{
				bShowMoves = true;
			}
		}
	}
	if (bShowMoves)
	{
		DrawMoveSubmenu(Manager, SubLeft, Bottom);
		return;
	}
	if (bShowItems)
	{
		DrawItemSubmenu(Manager, SubLeft, Bottom);
		return;
	}
	if (Stage == EBattleMenuStage::PickCommand)
	{
		FString Label = Manager->GetCommandLabel(Highlight);
		FString Body = TEXT("Choose one of this member's moves.");
		if (Highlight == 0)
		{
			Body = Manager->GetEntryDescription(Manager->GetCommandEntry(0));
		}
		if (Highlight >= 2)
		{
			Body = Manager->GetEntryDescription(Manager->GetCommandEntry(Highlight));
		}
		DrawDetailPanel(Label, Body, SubLeft, Bottom);
	}
}
void ABattleHUD::DrawSubmenuRow(FString Label, float Left, float Top, float Width, bool bSelected, bool bUsable)
{
	if (bSelected)
	{
		DrawRect(UiHighlightColor, Left, Top, Width, ActionRowHeight - 2.0f);
		DrawRect(UiSelectedFillColor, Left + 2.0f, Top + 2.0f, Width - 4.0f, ActionRowHeight - 6.0f);
	}
	FLinearColor TextColor = UiTextColor;
	if (!bUsable)
	{
		TextColor = UiMutedTextColor;
	}
	DrawPanelText(Label, TextColor, Left + 8.0f, Top + 4.0f, 0.95f);
}
void ABattleHUD::DrawMoveSubmenu(ATurnBattleManager* Manager, float Left, float Bottom)
{
	int32 Count = Manager->GetMenuActionCount();
	if (Count == 0)
	{
		return;
	}
	int32 Selected = Manager->GetMenuActionIndex();
	int32 VisibleRows = SubmenuVisibleRows;
	if (VisibleRows > Count)
	{
		VisibleRows = Count;
	}
	int32 FirstVisible = Selected - (VisibleRows / 2);
	if (FirstVisible > Count - VisibleRows)
	{
		FirstVisible = Count - VisibleRows;
	}
	if (FirstVisible < 0)
	{
		FirstVisible = 0;
	}
	float Height = (VisibleRows * ActionRowHeight) + 12.0f;
	float Top = Bottom - Height;
	DrawPanel(Left, Top, SubmenuWidth, Height);
	int32 MemberIndex = Manager->GetMenuMemberIndex();
	for (int32 Row = 0; Row < VisibleRows; Row++)
	{
		int32 i = FirstVisible + Row;
		float RowTop = Top + 6.0f + (Row * ActionRowHeight);
		FName EntryName = Manager->GetMenuEntry(i);
		bool bSelected = false;
		if (i == Selected)
		{
			bSelected = true;
		}
		FString Label = Manager->GetEntryLabel(EntryName);
		DrawSubmenuRow(Label, Left + 6.0f, RowTop, SubmenuWidth - 12.0f, bSelected, Manager->IsEntryUsable(MemberIndex, EntryName));
		OfferTooltip(Left, RowTop, SubmenuWidth, ActionRowHeight, Label, GetMoveTooltipText(Manager, EntryName));
	}
	if (FirstVisible > 0)
	{
		DrawPanelText(TEXT("more above"), UiMutedTextColor, Left + SubmenuWidth - 80.0f, Top - 18.0f, 0.7f);
	}
	FName SelectedEntry = Manager->GetMenuEntry(Selected);
	DrawDetailPanel(Manager->GetEntryLabel(SelectedEntry), Manager->GetEntryDescription(SelectedEntry), Left + SubmenuWidth + 14.0f, Bottom);
}
void ABattleHUD::DrawItemSubmenu(ATurnBattleManager* Manager, float Left, float Bottom)
{
	int32 Count = Manager->GetMenuItemCount();
	if (Count == 0)
	{
		return;
	}
	int32 Selected = Manager->GetMenuItemIndex();
	int32 VisibleRows = SubmenuVisibleRows;
	if (VisibleRows > Count)
	{
		VisibleRows = Count;
	}
	int32 FirstVisible = Selected - (VisibleRows / 2);
	if (FirstVisible > Count - VisibleRows)
	{
		FirstVisible = Count - VisibleRows;
	}
	if (FirstVisible < 0)
	{
		FirstVisible = 0;
	}
	float Height = (VisibleRows * ActionRowHeight) + 12.0f;
	float Top = Bottom - Height;
	DrawPanel(Left, Top, SubmenuWidth, Height);
	for (int32 Row = 0; Row < VisibleRows; Row++)
	{
		int32 i = FirstVisible + Row;
		float RowTop = Top + 6.0f + (Row * ActionRowHeight);
		bool bSelected = false;
		if (i == Selected)
		{
			bSelected = true;
		}
		FString Label = Manager->GetMenuItemLabel(i);
		DrawSubmenuRow(Label, Left + 6.0f, RowTop, SubmenuWidth - 12.0f, bSelected, true);
		OfferTooltip(Left, RowTop, SubmenuWidth, ActionRowHeight, Label, GetItemTooltipText(Manager->GetMenuItemId(i)));
	}
	if (FirstVisible > 0)
	{
		DrawPanelText(TEXT("more above"), UiMutedTextColor, Left + SubmenuWidth - 80.0f, Top - 18.0f, 0.7f);
	}
	DrawDetailPanel(Manager->GetMenuItemLabel(Selected), Manager->GetMenuItemDescription(), Left + SubmenuWidth + 14.0f, Bottom);
}
void ABattleHUD::DrawDetailPanel(FString Title, FString Body, float Left, float Bottom)
{
	if (Title.IsEmpty())
	{
		if (Body.IsEmpty())
		{
			return;
		}
	}
	float Width = DetailPanelWidth;
	if (Left + Width > Canvas->SizeX - 10.0f)
	{
		Left = Canvas->SizeX - 10.0f - Width;
	}
	TArray<FString> Lines = WrapText(Body, Width - 24.0f, 0.9f);
	float TitleHeight = GetLineHeight(1.0f);
	float LineHeight = GetLineHeight(0.9f);
	float Height = 10.0f + TitleHeight + 2.0f + (Lines.Num() * LineHeight) + 8.0f;
	float Top = Bottom - Height;
	DrawPanel(Left, Top, Width, Height);
	DrawPanelText(Title, UiTextColor, Left + 12.0f, Top + 8.0f, 1.0f);
	float LineTop = Top + 10.0f + TitleHeight + 2.0f;
	for (int32 i = 0; i < Lines.Num(); i++)
	{
		DrawPanelText(Lines[i], UiTextColor, Left + 12.0f, LineTop, 0.9f);
		LineTop = LineTop + LineHeight;
	}
}
FString ABattleHUD::GetMoveTooltipText(ATurnBattleManager* Manager, FName EntryName)
{
	const FBattleMoveRow* Move = Manager->GetMove(EntryName);
	if (Move == nullptr)
	{
		return Manager->GetEntryDescription(EntryName);
	}
	FString CostLine = TEXT("No mana cost");
	int32 Cost = FMath::RoundToInt(Manager->GetMoveManaCost(Move));
	if (Cost > 0)
	{
		CostLine = FString::Printf(TEXT("Mana %d"), Cost);
	}
	if (!Manager->IsMoveUnlocked(Move))
	{
		CostLine = CostLine + FString::Printf(TEXT("   Unlocks on floor %d"), Move->UnlockFloor);
	}
	FString FullText;
	APlayerController* OwningController = GetOwningPlayerController();
	if (OwningController != nullptr)
	{
		UCharacterInfoComponent* Info = OwningController->FindComponentByClass<UCharacterInfoComponent>();
		if (Info != nullptr)
		{
			FullText = Info->FindBattleMoveText(EntryName);
		}
	}
	if (FullText.IsEmpty())
	{
		FullText = Move->Description.ToString();
	}
	return CostLine + TEXT("|") + FullText;
}
FString ABattleHUD::GetCommandTooltipText(ATurnBattleManager* Manager, int32 CommandIndex)
{
	if (CommandIndex == 0)
	{
		return GetMoveTooltipText(Manager, Manager->GetCommandEntry(0));
	}
	if (CommandIndex == 1)
	{
		return TEXT("Opens the list of this member's moves. Hover a move for its full details.");
	}
	return Manager->GetEntryDescription(Manager->GetCommandEntry(CommandIndex));
}
FString ABattleHUD::GetItemTooltipText(FName ItemId)
{
	UUnshackledGameInstance* GameInstanceRef = Cast<UUnshackledGameInstance>(UGameplayStatics::GetGameInstance(this));
	if (GameInstanceRef == nullptr)
	{
		return FString();
	}
	const FActiveItemRow* Row = GameInstanceRef->GetItemRow(ItemId);
	if (Row == nullptr)
	{
		return FString();
	}
	FString Text = Row->Description.ToString();
	Text = Text + FString::Printf(TEXT("|You have %d."), GameInstanceRef->GetItemCount(ItemId));
	return Text;
}
void ABattleHUD::DrawBattleRetribution(ATurnBattleManager* Manager)
{
	EBattleState State = Manager->GetState();
	if (State == EBattleState::Won)
	{
		return;
	}
	if (State == EBattleState::Lost)
	{
		return;
	}
	int32 StepCount = Manager->GetRetributionLength();
	if (StepCount <= 0)
	{
		return;
	}
	TArray<APartyMemberCharacter*> Members;
	for (int32 i = 0; i < StepCount; i++)
	{
		Members.Add(Manager->GetRetributionMember(i));
	}
	bool bFailed = Manager->IsRetributionFailed();
	bool bDone = Manager->IsRetributionDone();
	FString Label = TEXT("Retribution order");
	if (Manager->IsUnityActive())
	{
		Label = TEXT("Retribution order (Unity)");
	}
	if (bFailed)
	{
		Label = TEXT("Retribution failed this round");
	}
	if (bDone)
	{
		Label = TEXT("Retribution complete!");
	}
	DrawOrderChain(Members, Manager->GetRetributionProgress(), bFailed, bDone, Label);
}
const FStatusInfoRow* ABattleHUD::FindStatusRow(FString Key)
{
	if (Key.IsEmpty())
	{
		return nullptr;
	}
	if (StatusTable == nullptr)
	{
		StatusTable = LoadObject<UDataTable>(nullptr, *StatusTablePath);
		if (StatusTable == nullptr)
		{
			return nullptr;
		}
	}
	return StatusTable->FindRow<FStatusInfoRow>(FName(*Key), TEXT("BattleHUD"), false);
}
void ABattleHUD::AddNoteBoxes(FString Note, bool bDefaultHarmful)
{
	if (Note.IsEmpty())
	{
		return;
	}
	TArray<FString> Tokens;
	Note.ParseIntoArray(Tokens, TEXT(" "), true);
	FString CurrentKey;
	FString CurrentValue;
	int32 i = 0;
	while (i < Tokens.Num())
	{
		FString Key = Tokens[i].Replace(TEXT(":"), TEXT(""));
		bool bIsKey = false;
		if (FindStatusRow(Key) != nullptr)
		{
			bIsKey = true;
		}
		else
		{
			if (i + 1 < Tokens.Num())
			{
				FString Combined = Key + Tokens[i + 1];
				if (FindStatusRow(Combined) != nullptr)
				{
					bIsKey = true;
					Key = Combined;
					i = i + 1;
				}
			}
		}
		if (bIsKey)
		{
			AddNoteBox(CurrentKey, CurrentValue, bDefaultHarmful);
			CurrentKey = Key;
			CurrentValue = FString();
		}
		else
		{
			if (CurrentKey.IsEmpty())
			{
				CurrentKey = Key;
			}
			else
			{
				if (CurrentValue.IsEmpty())
				{
					CurrentValue = Tokens[i];
				}
				else
				{
					CurrentValue = CurrentValue + TEXT(" ") + Tokens[i];
				}
			}
		}
		i = i + 1;
	}
	AddNoteBox(CurrentKey, CurrentValue, bDefaultHarmful);
}
void ABattleHUD::AddNoteBox(FString Key, FString Value, bool bDefaultHarmful)
{
	if (Key.IsEmpty())
	{
		return;
	}
	FString Title = Key;
	FString Body = TEXT("No explanation yet: add a row for this keyword to Data/StatusInfo.csv.");
	FString Label = Key.Left(2);
	bool bHarmful = bDefaultHarmful;
	const FStatusInfoRow* InfoRow = FindStatusRow(Key);
	if (InfoRow != nullptr)
	{
		Title = InfoRow->DisplayName.ToString();
		Body = InfoRow->Description.ToString();
		bHarmful = InfoRow->bHarmful;
		if (!InfoRow->Short.IsEmpty())
		{
			Label = InfoRow->Short;
		}
	}
	if (!Value.IsEmpty())
	{
		Title = Title + TEXT(": ") + Value;
		if (Value.Len() <= 3)
		{
			Label = Label + Value;
		}
	}
	AddStatusBox(Label, Title, Body, bHarmful);
}
FString ABattleHUD::GetLogDetails(ATurnBattleManager* Manager, int32 Index)
{
	FString Details = FString::Printf(TEXT("Round %d|%s"), Manager->GetLogRound(Index), *Manager->GetLogText(Index));
	FName MoveId = Manager->GetLogMoveId(Index);
	if (MoveId.IsNone())
	{
		return Details;
	}
	if (Manager->IsLogBossMove(Index))
	{
		const FBossMoveRow* BossMove = Manager->GetBossMove(MoveId);
		if (BossMove != nullptr)
		{
			Details = Details + TEXT("|Move: ") + BossMove->DisplayName.ToString() + TEXT("|") + BossMove->Description.ToString();
		}
		const FStatusInfoRow* InfoRow = FindStatusRow(MoveId.ToString());
		if (InfoRow != nullptr)
		{
			Details = Details + TEXT("|") + InfoRow->Description.ToString();
		}
		return Details;
	}
	const FBattleMoveRow* Move = Manager->GetMove(MoveId);
	if (Move != nullptr)
	{
		Details = Details + TEXT("|Move: ") + Move->DisplayName.ToString() + TEXT("|") + GetMoveTooltipText(Manager, MoveId);
	}
	return Details;
}
bool ABattleHUD::DrawBattleLog(ATurnBattleManager* Manager)
{
	ABattleController* BattleController = Cast<ABattleController>(GetOwningPlayerController());
	if (BattleController == nullptr)
	{
		return false;
	}
	if (!BattleController->IsLogOpen())
	{
		return false;
	}
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f), 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY);
	float PanelWidth = LogPanelMaxWidth;
	if (PanelWidth > Canvas->SizeX - 80.0f)
	{
		PanelWidth = Canvas->SizeX - 80.0f;
	}
	float Left = (Canvas->SizeX - PanelWidth) / 2.0f;
	float Top = 100.0f;
	float Height = Canvas->SizeY - 100.0f - 90.0f;
	float ListWidth = PanelWidth * 0.58f;
	float DetailsLeft = Left + ListWidth + 24.0f;
	float DetailsWidth = PanelWidth - ListWidth - 24.0f;
	DrawShadowedText(TEXT("Battle log"), FLinearColor::White, Left, Top - 40.0f, 1.5f);
	DrawPanel(Left, Top, ListWidth, Height);
	DrawPanel(DetailsLeft, Top, DetailsWidth, Height);
	DrawMenuText(TEXT("Up / Down: scroll     Left / Right: jump 10     Mouse: hover an entry     Esc or L: close"), FLinearColor(0.85f, 0.85f, 0.85f, 1.0f), Canvas->SizeX / 2.0f, Canvas->SizeY - 50.0f, MenuHintScale);
	int32 Count = Manager->GetLogCount();
	if (Count == 0)
	{
		DrawPanelText(TEXT("Nothing has happened yet."), UiMutedTextColor, Left + 16.0f, Top + 12.0f, 1.0f);
		return true;
	}
	int32 VisibleRows = FMath::FloorToInt((Height - 16.0f) / LogRowHeight);
	if (VisibleRows < 1)
	{
		VisibleRows = 1;
	}
	int32 Selected = BattleController->GetLogSelectedIndex(Count);
	int32 FirstVisible = Selected - VisibleRows + 4;
	if (FirstVisible > Count - VisibleRows)
	{
		FirstVisible = Count - VisibleRows;
	}
	if (FirstVisible < 0)
	{
		FirstVisible = 0;
	}
	int32 Hovered = -1;
	float TextWidthLimit = ListWidth - 80.0f;
	for (int32 Row = 0; Row < VisibleRows; Row++)
	{
		int32 i = FirstVisible + Row;
		if (i < Count)
		{
			float RowTop = Top + 8.0f + (Row * LogRowHeight);
			if (i == Selected)
			{
				DrawRect(UiHighlightColor, Left + 4.0f, RowTop, ListWidth - 8.0f, LogRowHeight - 2.0f);
				DrawRect(UiSelectedFillColor, Left + 6.0f, RowTop + 2.0f, ListWidth - 12.0f, LogRowHeight - 6.0f);
			}
			FLinearColor StripeColor = Manager->GetLogColor(i);
			StripeColor.A = 1.0f;
			DrawRect(UiBorderColor, Left + 10.0f, RowTop + 3.0f, 8.0f, LogRowHeight - 8.0f);
			DrawRect(StripeColor, Left + 11.0f, RowTop + 4.0f, 6.0f, LogRowHeight - 10.0f);
			DrawPanelText(FString::Printf(TEXT("R%d"), Manager->GetLogRound(i)), UiMutedTextColor, Left + 24.0f, RowTop + 4.0f, 0.8f);
			TArray<FString> Lines = WrapText(Manager->GetLogText(i), TextWidthLimit, 0.9f);
			FString LineText;
			if (Lines.Num() > 0)
			{
				LineText = Lines[0];
			}
			if (Lines.Num() > 1)
			{
				LineText = LineText + TEXT(" ...");
			}
			DrawPanelText(LineText, UiTextColor, Left + 60.0f, RowTop + 3.0f, 0.9f);
			if (bMouseValid)
			{
				if (MouseX >= Left)
				{
					if (MouseX <= Left + ListWidth)
					{
						if (MouseY >= RowTop)
						{
							if (MouseY < RowTop + LogRowHeight)
							{
								Hovered = i;
							}
						}
					}
				}
			}
		}
	}
	int32 DetailIndex = Selected;
	if (Hovered >= 0)
	{
		DetailIndex = Hovered;
	}
	DrawPanelText(TEXT("Details"), UiTextColor, DetailsLeft + 14.0f, Top + 10.0f, 1.15f);
	TArray<FString> DetailLines = WrapParagraphs(GetLogDetails(Manager, DetailIndex), DetailsWidth - 28.0f, 0.95f);
	float LineTop = Top + 14.0f + GetLineHeight(1.15f);
	float LineHeight = GetLineHeight(0.95f);
	for (int32 i = 0; i < DetailLines.Num(); i++)
	{
		if (LineTop + LineHeight < Top + Height)
		{
			DrawPanelText(DetailLines[i], UiTextColor, DetailsLeft + 14.0f, LineTop, 0.95f);
		}
		LineTop = LineTop + LineHeight;
	}
	return true;
}
