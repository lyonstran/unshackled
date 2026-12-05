#include "Player/BattleController.h"
#include "Battle/TurnBattleManager.h"
#include "Characters/PartyMemberCharacter.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "EngineUtils.h"
ABattleController::ABattleController()
{
	bShowMouseCursor = true;
	GameMenu = CreateDefaultSubobject<UGameMenuComponent>(TEXT("GameMenu"));
	Dialogue = CreateDefaultSubobject<UDialogueComponent>(TEXT("Dialogue"));
	CharacterInfo = CreateDefaultSubobject<UCharacterInfoComponent>(TEXT("CharacterInfo"));
}
void ABattleController::BeginPlay()
{
	Super::BeginPlay();
	UEnhancedInputLocalPlayerSubsystem* InputSystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (InputSystem != nullptr && MappingContext != nullptr)
	{
		InputSystem->AddMappingContext(MappingContext, 0);
	}
}
void ABattleController::SetupInputComponent()
{
	Super::SetupInputComponent();
	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(InputComponent);
	if (Input == nullptr)
	{
		return;
	}
	if (NavigateAction != nullptr)
	{
		Input->BindAction(NavigateAction, ETriggerEvent::Triggered, this, &ABattleController::Navigate);
		Input->BindAction(NavigateAction, ETriggerEvent::Completed, this, &ABattleController::NavigateReleased);
	}
	if (ConfirmAction != nullptr)
	{
		Input->BindAction(ConfirmAction, ETriggerEvent::Started, this, &ABattleController::Confirm);
	}
	if (BackAction != nullptr)
	{
		Input->BindAction(BackAction, ETriggerEvent::Started, this, &ABattleController::Back);
	}
	if (PauseAction != nullptr)
	{
		Input->BindAction(PauseAction, ETriggerEvent::Started, this, &ABattleController::TogglePause);
	}
	if (InfoAction != nullptr)
	{
		Input->BindAction(InfoAction, ETriggerEvent::Started, this, &ABattleController::ToggleCharacterInfo);
	}
	if (LogAction != nullptr)
	{
		Input->BindAction(LogAction, ETriggerEvent::Started, this, &ABattleController::ToggleLog);
	}
}
ATurnBattleManager* ABattleController::FindManager() const
{
	TActorIterator<ATurnBattleManager> It(GetWorld());
	if (It)
	{
		return *It;
	}
	return nullptr;
}
bool ABattleController::IsGameMenuOpen() const
{
	if (GameMenu == nullptr)
	{
		return false;
	}
	return GameMenu->IsOpen();
}
bool ABattleController::IsDialoguePlaying() const
{
	if (Dialogue == nullptr)
	{
		return false;
	}
	return Dialogue->IsPlaying();
}
bool ABattleController::IsCharacterInfoOpen() const
{
	if (CharacterInfo == nullptr)
	{
		return false;
	}
	return CharacterInfo->IsOpen();
}
bool ABattleController::CanManagerGoBack(ATurnBattleManager* Manager) const
{
	if (Manager == nullptr)
	{
		return false;
	}
	if (Manager->GetState() != EBattleState::PlayerPhase)
	{
		return false;
	}
	if (Manager->GetMenuStage() == EBattleMenuStage::PickMember)
	{
		return false;
	}
	return true;
}
void ABattleController::Navigate(const FInputActionValue& Value)
{
	FVector2D Axis = Value.Get<FVector2D>();
	if (IsDialoguePlaying())
	{
		Dialogue->HandleNavigate(Axis);
		return;
	}
	if (IsGameMenuOpen())
	{
		GameMenu->HandleNavigate(Axis);
		return;
	}
	if (IsCharacterInfoOpen())
	{
		CharacterInfo->HandleNavigate(Axis);
		return;
	}
	float AbsX = FMath::Abs(Axis.X);
	float AbsY = FMath::Abs(Axis.Y);
	if (bNavigateLatched)
	{
		if (AbsX < ReleaseThreshold && AbsY < ReleaseThreshold)
		{
			bNavigateLatched = false;
		}
		return;
	}
	if (AbsX < PressThreshold && AbsY < PressThreshold)
	{
		return;
	}
	int32 Horizontal = 0;
	int32 Vertical = 0;
	if (AbsX >= AbsY)
	{
		if (Axis.X > 0.0f)
		{
			Horizontal = 1;
		}
		else
		{
			Horizontal = -1;
		}
	}
	else
	{
		if (Axis.Y > 0.0f)
		{
			Vertical = 1;
		}
		else
		{
			Vertical = -1;
		}
	}
	bNavigateLatched = true;
	if (bLogOpen)
	{
		StepLog(Horizontal, Vertical);
		return;
	}
	ATurnBattleManager* Manager = FindManager();
	if (Manager != nullptr)
	{
		Manager->MenuStep(Horizontal, Vertical);
	}
}
void ABattleController::NavigateReleased(const FInputActionValue& Value)
{
	bNavigateLatched = false;
	if (GameMenu != nullptr)
	{
		GameMenu->HandleNavigateReleased();
	}
	if (Dialogue != nullptr)
	{
		Dialogue->HandleNavigateReleased();
	}
	if (CharacterInfo != nullptr)
	{
		CharacterInfo->HandleNavigateReleased();
	}
}
void ABattleController::Confirm(const FInputActionValue& Value)
{
	if (IsDialoguePlaying())
	{
		Dialogue->Confirm();
		return;
	}
	if (IsGameMenuOpen())
	{
		GameMenu->Confirm();
		return;
	}
	if (IsCharacterInfoOpen())
	{
		return;
	}
	if (bLogOpen)
	{
		return;
	}
	ATurnBattleManager* Manager = FindManager();
	if (Manager != nullptr)
	{
		Manager->MenuConfirm();
	}
}
void ABattleController::Back(const FInputActionValue& Value)
{
	if (IsDialoguePlaying())
	{
		Dialogue->Skip();
		return;
	}
	if (IsGameMenuOpen())
	{
		GameMenu->Back();
		return;
	}
	if (IsCharacterInfoOpen())
	{
		CharacterInfo->Back();
		return;
	}
	if (bLogOpen)
	{
		bLogOpen = false;
		return;
	}
	ATurnBattleManager* Manager = FindManager();
	if (CanManagerGoBack(Manager))
	{
		Manager->MenuBack();
		return;
	}
	if (GameMenu != nullptr)
	{
		GameMenu->OpenMenu();
	}
}
void ABattleController::TogglePause(const FInputActionValue& Value)
{
	if (IsDialoguePlaying())
	{
		return;
	}
	if (IsCharacterInfoOpen())
	{
		CharacterInfo->Close();
		return;
	}
	if (bLogOpen)
	{
		bLogOpen = false;
		return;
	}
	if (GameMenu != nullptr)
	{
		GameMenu->TogglePauseMenu();
	}
}
bool ABattleController::IsLogOpen() const
{
	return bLogOpen;
}
int32 ABattleController::GetLogSelectedIndex(int32 LogCount) const
{
	if (LogCount <= 0)
	{
		return -1;
	}
	if (bLogFollowsNewest)
	{
		return LogCount - 1;
	}
	if (LogSelectedIndex >= LogCount)
	{
		return LogCount - 1;
	}
	if (LogSelectedIndex < 0)
	{
		return 0;
	}
	return LogSelectedIndex;
}
void ABattleController::ToggleLog(const FInputActionValue& Value)
{
	if (IsDialoguePlaying())
	{
		return;
	}
	if (IsGameMenuOpen())
	{
		return;
	}
	if (IsCharacterInfoOpen())
	{
		return;
	}
	if (bLogOpen)
	{
		bLogOpen = false;
		return;
	}
	bLogOpen = true;
	bLogFollowsNewest = true;
}
void ABattleController::StepLog(int32 Horizontal, int32 Vertical)
{
	ATurnBattleManager* Manager = FindManager();
	if (Manager == nullptr)
	{
		return;
	}
	int32 Count = Manager->GetLogCount();
	if (Count <= 0)
	{
		return;
	}
	int32 Current = GetLogSelectedIndex(Count);
	int32 Step = 0;
	if (Vertical > 0)
	{
		Step = -1;
	}
	if (Vertical < 0)
	{
		Step = 1;
	}
	if (Horizontal < 0)
	{
		Step = -LogPageStep;
	}
	if (Horizontal > 0)
	{
		Step = LogPageStep;
	}
	int32 NewIndex = Current + Step;
	if (NewIndex < 0)
	{
		NewIndex = 0;
	}
	if (NewIndex > Count - 1)
	{
		NewIndex = Count - 1;
	}
	LogSelectedIndex = NewIndex;
	bLogFollowsNewest = false;
	if (NewIndex == Count - 1)
	{
		bLogFollowsNewest = true;
	}
}
void ABattleController::ToggleCharacterInfo(const FInputActionValue& Value)
{
	if (CharacterInfo == nullptr)
	{
		return;
	}
	if (IsDialoguePlaying())
	{
		return;
	}
	if (IsGameMenuOpen())
	{
		return;
	}
	if (CharacterInfo->IsOpen())
	{
		CharacterInfo->Close();
		return;
	}
	bLogOpen = false;
	ATurnBattleManager* Manager = FindManager();
	if (Manager == nullptr)
	{
		return;
	}
	if (Manager->IsIntroPlaying())
	{
		return;
	}
	TArray<APartyMemberCharacter*> BattleMembers;
	int32 StartIndex = 0;
	for (int32 i = 0; i < Manager->GetPartyCount(); i++)
	{
		APartyMemberCharacter* Member = Manager->GetPartyMember(i);
		if (Member != nullptr)
		{
			if (i == Manager->GetMenuMemberIndex())
			{
				StartIndex = BattleMembers.Num();
			}
			BattleMembers.Add(Member);
		}
	}
	if (BattleMembers.Num() == 0)
	{
		return;
	}
	CharacterInfo->Open(BattleMembers, StartIndex, true, false);
}
