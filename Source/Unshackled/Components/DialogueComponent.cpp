#include "Components/DialogueComponent.h"
#include "Components/GameMenuComponent.h"
#include "Components/ItemMenuComponent.h"
#include "Game/UnshackledGameInstance.h"
#include "Battle/TurnBattleManager.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
UDialogueComponent::UDialogueComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bTickEvenWhenPaused = true;
}
void UDialogueComponent::BeginPlay()
{
	Super::BeginPlay();
	SetTickableWhenPaused(true);
}
UUnshackledGameInstance* UDialogueComponent::GetUnshackledGameInstance() const
{
	UUnshackledGameInstance* GameInstanceRef = Cast<UUnshackledGameInstance>(UGameplayStatics::GetGameInstance(this));
	return GameInstanceRef;
}
float UDialogueComponent::GetNow() const
{
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return 0.0f;
	}
	return World->GetRealTimeSeconds();
}
TArray<FDialogueLineRow> UDialogueComponent::LoadSceneLines(FName SceneId)
{
	TArray<FDialogueLineRow> SceneLines;
	if (SceneId.IsNone())
	{
		return SceneLines;
	}
	UUnshackledGameInstance* GameInstanceRef = GetUnshackledGameInstance();
	if (GameInstanceRef == nullptr)
	{
		return SceneLines;
	}
	UDataTable* Table = GameInstanceRef->GetDialogueTable();
	if (Table == nullptr)
	{
		return SceneLines;
	}
	TArray<FName> RowNames = Table->GetRowNames();
	for (int32 i = 0; i < RowNames.Num(); i++)
	{
		FDialogueLineRow* Row = Table->FindRow<FDialogueLineRow>(RowNames[i], TEXT("Dialogue"), false);
		if (Row != nullptr)
		{
			if (Row->SceneId == SceneId)
			{
				SceneLines.Add(*Row);
			}
		}
	}
	return SceneLines;
}
bool UDialogueComponent::HasScene(FName SceneId)
{
	TArray<FDialogueLineRow> SceneLines = LoadSceneLines(SceneId);
	return SceneLines.Num() > 0;
}
bool UDialogueComponent::SceneHasCue(FName SceneId, FName Cue)
{
	TArray<FDialogueLineRow> SceneLines = LoadSceneLines(SceneId);
	for (int32 i = 0; i < SceneLines.Num(); i++)
	{
		if (SceneLines[i].Cue == Cue)
		{
			return true;
		}
	}
	return false;
}
bool UDialogueComponent::PlayScene(FName SceneId)
{
	if (!HasScene(SceneId))
	{
		return false;
	}
	QueueScene(SceneId, NAME_None);
	return true;
}
bool UDialogueComponent::PlaySceneThenOpenLevel(FName SceneId, FName LevelName)
{
	if (!HasScene(SceneId))
	{
		return false;
	}
	QueueScene(SceneId, LevelName);
	return true;
}
void UDialogueComponent::QueueScene(FName SceneId, FName LevelName)
{
	QueuedScenes.Add(SceneId);
	QueuedLevels.Add(LevelName);
}
bool UDialogueComponent::IsPlaying() const
{
	return bPlaying;
}
bool UDialogueComponent::IsSceneActive(FName SceneId) const
{
	if (bPlaying)
	{
		if (ActiveSceneId == SceneId)
		{
			return true;
		}
	}
	return QueuedScenes.Contains(SceneId);
}
int32 UDialogueComponent::GetLastChoiceIndex() const
{
	return LastChoiceIndex;
}
void UDialogueComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (bPlaying)
	{
		UpdateCrawl();
		return;
	}
	if (QueuedScenes.Num() == 0)
	{
		return;
	}
	if (IsMenuBlocking())
	{
		return;
	}
	StartNextQueuedScene();
}
bool UDialogueComponent::IsMenuBlocking() const
{
	AActor* Owner = GetOwner();
	if (Owner == nullptr)
	{
		return false;
	}
	UGameMenuComponent* GameMenu = Owner->FindComponentByClass<UGameMenuComponent>();
	if (GameMenu != nullptr)
	{
		if (GameMenu->Kind == EGameMenuKind::Pause)
		{
			if (GameMenu->IsOpen())
			{
				return true;
			}
		}
	}
	UItemMenuComponent* ItemMenu = Owner->FindComponentByClass<UItemMenuComponent>();
	if (ItemMenu != nullptr)
	{
		if (ItemMenu->IsOpen())
		{
			return true;
		}
	}
	return false;
}
void UDialogueComponent::StartNextQueuedScene()
{
	FName SceneId = QueuedScenes[0];
	FName LevelName = QueuedLevels[0];
	QueuedScenes.RemoveAt(0);
	QueuedLevels.RemoveAt(0);
	Lines = LoadSceneLines(SceneId);
	if (Lines.Num() == 0)
	{
		return;
	}
	ActiveSceneId = SceneId;
	LevelAfterScene = LevelName;
	LastChoiceIndex = -1;
	bNavigateLatched = false;
	bSkippable = false;
	UUnshackledGameInstance* GameInstanceRef = GetUnshackledGameInstance();
	if (GameInstanceRef != nullptr)
	{
		if (GameInstanceRef->HasSeenScene(SceneId))
		{
			bSkippable = true;
		}
	}
	if (Lines[0].Kind == EDialogueLineKind::Crawl)
	{
		bSkippable = true;
	}
	bPlaying = true;
	ShowLine(0);
	if (bPauseGame)
	{
		UGameplayStatics::SetGamePaused(this, true);
	}
	AddMenuInput();
}
void UDialogueComponent::ShowLine(int32 Index)
{
	LineIndex = Index;
	bShowingReply = false;
	SelectedChoice = 0;
	CrawlTravel = 0.0f;
	LineStartTime = GetNow();
	FName Cue = Lines[LineIndex].Cue;
	if (!Cue.IsNone())
	{
		StartBlackout();
		RunCue(Cue);
	}
}
void UDialogueComponent::StartBlackout()
{
	bBlackoutActive = true;
	BlackoutStartTime = GetNow();
	LineStartTime = BlackoutStartTime + BlackoutHoldSeconds + BlackoutFadeSeconds;
}
void UDialogueComponent::RunCue(FName Cue)
{
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}
	TActorIterator<ATurnBattleManager> It(World);
	if (It)
	{
		ATurnBattleManager* Manager = *It;
		Manager->RunStoryCue(Cue);
	}
}
float UDialogueComponent::GetBlackoutAlpha() const
{
	if (!bBlackoutActive)
	{
		return 0.0f;
	}
	float Elapsed = GetNow() - BlackoutStartTime;
	if (Elapsed <= BlackoutHoldSeconds)
	{
		return 1.0f;
	}
	if (BlackoutFadeSeconds <= 0.0f)
	{
		return 0.0f;
	}
	float FadeElapsed = Elapsed - BlackoutHoldSeconds;
	float Alpha = 1.0f - (FadeElapsed / BlackoutFadeSeconds);
	return FMath::Clamp(Alpha, 0.0f, 1.0f);
}
float UDialogueComponent::GetTitleAlpha() const
{
	if (TitleFadeSeconds <= 0.0f)
	{
		return 1.0f;
	}
	float Elapsed = GetNow() - LineStartTime;
	return FMath::Clamp(Elapsed / TitleFadeSeconds, 0.0f, 1.0f);
}
void UDialogueComponent::AdvanceLine()
{
	int32 NextIndex = LineIndex + 1;
	while (NextIndex < Lines.Num())
	{
		if (IsLineAllowed(NextIndex))
		{
			ShowLine(NextIndex);
			return;
		}
		NextIndex = NextIndex + 1;
	}
	EndScene();
}
bool UDialogueComponent::IsLineAllowed(int32 Index) const
{
	FName WantedChoice = Lines[Index].AfterChoice;
	if (WantedChoice.IsNone())
	{
		return true;
	}
	return WantedChoice == GetLastChoiceName();
}
FName UDialogueComponent::GetLastChoiceName() const
{
	if (LastChoiceIndex == 0)
	{
		return FName("A");
	}
	if (LastChoiceIndex == 1)
	{
		return FName("B");
	}
	if (LastChoiceIndex == 2)
	{
		return FName("C");
	}
	return NAME_None;
}
void UDialogueComponent::EndScene()
{
	UUnshackledGameInstance* GameInstanceRef = GetUnshackledGameInstance();
	if (GameInstanceRef != nullptr)
	{
		GameInstanceRef->MarkSceneSeen(ActiveSceneId);
	}
	bPlaying = false;
	bShowingReply = false;
	bBlackoutActive = false;
	ActiveSceneId = NAME_None;
	Lines.Empty();
	RemoveMenuInput();
	if (bPauseGame)
	{
		UGameplayStatics::SetGamePaused(this, false);
	}
	if (!LevelAfterScene.IsNone())
	{
		FName LevelToOpen = LevelAfterScene;
		LevelAfterScene = NAME_None;
		UGameplayStatics::OpenLevel(this, LevelToOpen);
	}
}
void UDialogueComponent::Confirm()
{
	if (!bPlaying)
	{
		return;
	}
	if (GetBlackoutAlpha() > 0.0f)
	{
		return;
	}
	if (GetKind() == EDialogueLineKind::Title)
	{
		if (GetTitleAlpha() < 1.0f)
		{
			return;
		}
	}
	if (!IsTextFullyShown())
	{
		LineStartTime = GetNow() - 100000.0f;
		return;
	}
	if (bShowingReply)
	{
		AdvanceLine();
		return;
	}
	if (CurrentLineHasChoices())
	{
		PickChoice();
		return;
	}
	AdvanceLine();
}
void UDialogueComponent::PickChoice()
{
	LastChoiceIndex = SelectedChoice;
	FString Reply = GetReplyText(SelectedChoice);
	if (Reply.IsEmpty())
	{
		AdvanceLine();
		return;
	}
	ReplySpeaker = Lines[LineIndex].ReplySpeaker;
	ReplyText = Reply;
	bShowingReply = true;
	LineStartTime = GetNow();
}
void UDialogueComponent::Skip()
{
	if (!bPlaying)
	{
		return;
	}
	if (!bSkippable)
	{
		return;
	}
	EndScene();
}
bool UDialogueComponent::CanSkip() const
{
	return bSkippable;
}
void UDialogueComponent::HandleNavigate(FVector2D Axis)
{
	if (!bPlaying)
	{
		return;
	}
	float AbsY = FMath::Abs(Axis.Y);
	if (bNavigateLatched)
	{
		if (AbsY < ReleaseThreshold)
		{
			bNavigateLatched = false;
		}
		return;
	}
	if (AbsY < PressThreshold)
	{
		return;
	}
	bNavigateLatched = true;
	if (!AreChoicesShown())
	{
		return;
	}
	int32 Count = GetChoiceCount();
	if (Axis.Y > 0.0f)
	{
		SelectedChoice = SelectedChoice - 1;
	}
	else
	{
		SelectedChoice = SelectedChoice + 1;
	}
	if (SelectedChoice < 0)
	{
		SelectedChoice = Count - 1;
	}
	if (SelectedChoice >= Count)
	{
		SelectedChoice = 0;
	}
}
void UDialogueComponent::HandleNavigateReleased()
{
	bNavigateLatched = false;
}
void UDialogueComponent::UpdateCrawl()
{
	if (GetKind() != EDialogueLineKind::Crawl)
	{
		return;
	}
	if (CrawlTravel <= 0.0f)
	{
		return;
	}
	if (GetCrawlOffset() >= CrawlTravel)
	{
		AdvanceLine();
	}
}
float UDialogueComponent::GetCrawlOffset() const
{
	float Elapsed = GetNow() - LineStartTime;
	return Elapsed * CrawlPixelsPerSecond;
}
void UDialogueComponent::SetCrawlTravel(float Pixels)
{
	CrawlTravel = Pixels;
}
EDialogueLineKind UDialogueComponent::GetKind() const
{
	if (!bPlaying)
	{
		return EDialogueLineKind::Line;
	}
	if (bShowingReply)
	{
		return EDialogueLineKind::Line;
	}
	return Lines[LineIndex].Kind;
}
FString UDialogueComponent::GetSpeaker() const
{
	if (!bPlaying)
	{
		return TEXT("");
	}
	if (bShowingReply)
	{
		return ReplySpeaker;
	}
	return Lines[LineIndex].Speaker;
}
FString UDialogueComponent::GetCurrentFullText() const
{
	if (!bPlaying)
	{
		return TEXT("");
	}
	if (bShowingReply)
	{
		return ReplyText;
	}
	return Lines[LineIndex].Text;
}
FString UDialogueComponent::GetVisibleText() const
{
	FString FullText = GetCurrentFullText();
	if (GetKind() == EDialogueLineKind::Crawl)
	{
		return FullText;
	}
	if (GetKind() == EDialogueLineKind::Title)
	{
		return FullText;
	}
	float Elapsed = GetNow() - LineStartTime;
	int32 VisibleCount = FMath::FloorToInt(Elapsed * CharactersPerSecond);
	if (VisibleCount >= FullText.Len())
	{
		return FullText;
	}
	if (VisibleCount < 0)
	{
		VisibleCount = 0;
	}
	return FullText.Left(VisibleCount);
}
bool UDialogueComponent::IsTextFullyShown() const
{
	if (!bPlaying)
	{
		return true;
	}
	if (GetKind() == EDialogueLineKind::Crawl)
	{
		return true;
	}
	if (GetKind() == EDialogueLineKind::Title)
	{
		return true;
	}
	FString FullText = GetCurrentFullText();
	FString VisibleText = GetVisibleText();
	return VisibleText.Len() >= FullText.Len();
}
bool UDialogueComponent::CurrentLineHasChoices() const
{
	if (!bPlaying)
	{
		return false;
	}
	if (bShowingReply)
	{
		return false;
	}
	return GetChoiceCount() > 0;
}
bool UDialogueComponent::AreChoicesShown() const
{
	if (!CurrentLineHasChoices())
	{
		return false;
	}
	return IsTextFullyShown();
}
FString UDialogueComponent::GetChoiceText(int32 Index) const
{
	if (!bPlaying)
	{
		return TEXT("");
	}
	if (Index == 0)
	{
		return Lines[LineIndex].ChoiceA;
	}
	if (Index == 1)
	{
		return Lines[LineIndex].ChoiceB;
	}
	if (Index == 2)
	{
		return Lines[LineIndex].ChoiceC;
	}
	return TEXT("");
}
FString UDialogueComponent::GetReplyText(int32 Index) const
{
	if (!bPlaying)
	{
		return TEXT("");
	}
	if (Index == 0)
	{
		return Lines[LineIndex].ReplyA;
	}
	if (Index == 1)
	{
		return Lines[LineIndex].ReplyB;
	}
	if (Index == 2)
	{
		return Lines[LineIndex].ReplyC;
	}
	return TEXT("");
}
int32 UDialogueComponent::GetChoiceCount() const
{
	int32 Count = 0;
	for (int32 i = 0; i < 3; i++)
	{
		FString Choice = GetChoiceText(i);
		if (Choice.IsEmpty())
		{
			return Count;
		}
		Count = Count + 1;
	}
	return Count;
}
FString UDialogueComponent::GetChoiceLabel(int32 Index) const
{
	return GetChoiceText(Index);
}
int32 UDialogueComponent::GetSelectedChoice() const
{
	return SelectedChoice;
}
UTexture2D* UDialogueComponent::GetPortrait() const
{
	if (!bPlaying)
	{
		return nullptr;
	}
	if (bShowingReply)
	{
		return nullptr;
	}
	if (Lines[LineIndex].Portrait.IsNull())
	{
		return nullptr;
	}
	return Lines[LineIndex].Portrait.LoadSynchronous();
}
UInputMappingContext* UDialogueComponent::GetMenuMappingContext() const
{
	AActor* Owner = GetOwner();
	if (Owner == nullptr)
	{
		return nullptr;
	}
	UGameMenuComponent* GameMenu = Owner->FindComponentByClass<UGameMenuComponent>();
	if (GameMenu == nullptr)
	{
		return nullptr;
	}
	return GameMenu->MenuMappingContext;
}
int32 UDialogueComponent::GetMenuMappingPriority() const
{
	AActor* Owner = GetOwner();
	if (Owner == nullptr)
	{
		return 10;
	}
	UGameMenuComponent* GameMenu = Owner->FindComponentByClass<UGameMenuComponent>();
	if (GameMenu == nullptr)
	{
		return 10;
	}
	return GameMenu->MenuMappingPriority;
}
void UDialogueComponent::AddMenuInput()
{
	UInputMappingContext* MenuContext = GetMenuMappingContext();
	if (MenuContext == nullptr)
	{
		return;
	}
	APlayerController* Controller = Cast<APlayerController>(GetOwner());
	if (Controller == nullptr)
	{
		return;
	}
	UEnhancedInputLocalPlayerSubsystem* InputSystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Controller->GetLocalPlayer());
	if (InputSystem == nullptr)
	{
		return;
	}
	InputSystem->AddMappingContext(MenuContext, GetMenuMappingPriority());
	bInputAdded = true;
}
void UDialogueComponent::RemoveMenuInput()
{
	if (!bInputAdded)
	{
		return;
	}
	bInputAdded = false;
	UInputMappingContext* MenuContext = GetMenuMappingContext();
	if (MenuContext == nullptr)
	{
		return;
	}
	APlayerController* Controller = Cast<APlayerController>(GetOwner());
	if (Controller == nullptr)
	{
		return;
	}
	UEnhancedInputLocalPlayerSubsystem* InputSystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Controller->GetLocalPlayer());
	if (InputSystem == nullptr)
	{
		return;
	}
	InputSystem->RemoveMappingContext(MenuContext);
}
