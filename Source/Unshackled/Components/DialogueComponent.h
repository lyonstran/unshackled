#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "InputMappingContext.h"
#include "Dialogue/DialogueLineRow.h"
#include "DialogueComponent.generated.h"
class UUnshackledGameInstance;
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class UNSHACKLED_API UDialogueComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UDialogueComponent();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	UPROPERTY(EditAnywhere, Category = "Dialogue")
	bool bPauseGame = true;
	UPROPERTY(EditAnywhere, Category = "Dialogue")
	float CharactersPerSecond = 45.0f;
	UPROPERTY(EditAnywhere, Category = "Dialogue")
	float CrawlPixelsPerSecond = 40.0f;
	UPROPERTY(EditAnywhere, Category = "Dialogue")
	float BlackoutHoldSeconds = 0.5f;
	UPROPERTY(EditAnywhere, Category = "Dialogue")
	float BlackoutFadeSeconds = 0.5f;
	UPROPERTY(EditAnywhere, Category = "Dialogue")
	float TitleFadeSeconds = 1.5f;
	UPROPERTY(EditAnywhere, Category = "Dialogue")
	float PressThreshold = 0.5f;
	UPROPERTY(EditAnywhere, Category = "Dialogue")
	float ReleaseThreshold = 0.3f;
	bool HasScene(FName SceneId);
	bool SceneHasCue(FName SceneId, FName Cue);
	bool PlayScene(FName SceneId);
	bool PlaySceneThenOpenLevel(FName SceneId, FName LevelName);
	bool IsPlaying() const;
	bool IsSceneActive(FName SceneId) const;
	int32 GetLastChoiceIndex() const;
	void Confirm();
	void Skip();
	void HandleNavigate(FVector2D Axis);
	void HandleNavigateReleased();
	EDialogueLineKind GetKind() const;
	FString GetSpeaker() const;
	FString GetVisibleText() const;
	FString GetCurrentFullText() const;
	bool IsTextFullyShown() const;
	bool AreChoicesShown() const;
	int32 GetChoiceCount() const;
	FString GetChoiceLabel(int32 Index) const;
	int32 GetSelectedChoice() const;
	bool CanSkip() const;
	UTexture2D* GetPortrait() const;
	float GetCrawlOffset() const;
	void SetCrawlTravel(float Pixels);
	float GetBlackoutAlpha() const;
	float GetTitleAlpha() const;
protected:
	virtual void BeginPlay() override;
private:
	TArray<FDialogueLineRow> Lines;
	TArray<FName> QueuedScenes;
	TArray<FName> QueuedLevels;
	FName ActiveSceneId;
	FName LevelAfterScene;
	bool bPlaying = false;
	bool bSkippable = false;
	bool bShowingReply = false;
	bool bNavigateLatched = false;
	bool bInputAdded = false;
	int32 LineIndex = 0;
	int32 SelectedChoice = 0;
	int32 LastChoiceIndex = -1;
	float LineStartTime = 0.0f;
	float BlackoutStartTime = 0.0f;
	bool bBlackoutActive = false;
	float CrawlTravel = 0.0f;
	FString ReplySpeaker;
	FString ReplyText;
	TArray<FDialogueLineRow> LoadSceneLines(FName SceneId);
	void QueueScene(FName SceneId, FName LevelName);
	void StartNextQueuedScene();
	void ShowLine(int32 Index);
	void AdvanceLine();
	bool IsLineAllowed(int32 Index) const;
	FName GetLastChoiceName() const;
	void RunCue(FName Cue);
	void StartBlackout();
	void PickChoice();
	void EndScene();
	void UpdateCrawl();
	bool IsMenuBlocking() const;
	bool CurrentLineHasChoices() const;
	FString GetChoiceText(int32 Index) const;
	FString GetReplyText(int32 Index) const;
	float GetNow() const;
	void AddMenuInput();
	void RemoveMenuInput();
	UInputMappingContext* GetMenuMappingContext() const;
	int32 GetMenuMappingPriority() const;
	UUnshackledGameInstance* GetUnshackledGameInstance() const;
};
