#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "Characters/PartyMemberCharacter.h"
#include "Components/RetributionComponent.h"
#include "Components/GameMenuComponent.h"
#include "Components/ItemMenuComponent.h"
#include "Components/CharacterInfoComponent.h"
#include "Components/ArtifactPulseComponent.h"
#include "Components/DialogueComponent.h"
#include "Camera/CameraComponent.h"
#include "UnshackledPlayerController.generated.h"
enum class EPartyMenuMode : uint8
{
        Switch,
        Ground,
        Recall
};
UCLASS()
class UNSHACKLED_API AUnshackledPlayerController : public APlayerController
{
        GENERATED_BODY()
public:
        AUnshackledPlayerController();
        UPROPERTY(VisibleAnywhere, Category = "Retribution")
        URetributionComponent* Retribution;
        UPROPERTY(VisibleAnywhere, Category = "Menu")
        UGameMenuComponent* GameMenu;
        UPROPERTY(VisibleAnywhere, Category = "Menu")
        UItemMenuComponent* ItemMenu;
        UPROPERTY(VisibleAnywhere, Category = "Menu")
        UCharacterInfoComponent* CharacterInfo;
        UPROPERTY(VisibleAnywhere, Category = "Items")
        UArtifactPulseComponent* ArtifactPulse;
        UPROPERTY(VisibleAnywhere, Category = "Menu")
        UDialogueComponent* Dialogue;
        UPROPERTY(EditAnywhere, Category = "Input")
        UInputMappingContext *MappingContext;
        UPROPERTY(EditAnywhere, Category = "Input")
        UInputAction *MoveAction;
        UPROPERTY(EditAnywhere, Category = "Input")
        UInputAction *AttackAction;
        UPROPERTY(EditAnywhere, Category = "Input")
        UInputAction *DashAction;
        UPROPERTY(EditAnywhere, Category = "Input")
        UInputAction *SpecialAction;
        UPROPERTY(EditAnywhere, Category = "Input")
        UInputAction *UltimateAction;
        UPROPERTY(EditAnywhere, Category = "Input")
        UInputAction *AimAction;
        UPROPERTY(EditAnywhere, Category = "Input")
        UInputAction *SwitchMenuAction;
        UPROPERTY(EditAnywhere, Category = "Input")
        UInputAction *GroundMenuAction;
        UPROPERTY(EditAnywhere, Category = "Input")
        UInputAction *RecallMenuAction;
        UPROPERTY(EditAnywhere, Category = "Input")
        UInputAction *SwitchNextAction;
        UPROPERTY(EditAnywhere, Category = "Input")
        UInputAction *SwitchPreviousAction;
        UPROPERTY(EditAnywhere, Category = "Input")
        UInputAction* PauseAction;
        UPROPERTY(EditAnywhere, Category = "Input")
        UInputAction* MenuNavigateAction;
        UPROPERTY(EditAnywhere, Category = "Input")
        UInputAction* MenuConfirmAction;
        UPROPERTY(EditAnywhere, Category = "Input")
        UInputAction* MenuBackAction;
        UPROPERTY(EditAnywhere, Category = "Input")
        UInputAction* UseItemAction;
        UPROPERTY(EditAnywhere, Category = "Input")
        UInputAction* InventoryAction;
        UPROPERTY(EditAnywhere, Category = "Input")
        float StickAimThreshold = 0.25f;
        bool IsSwitchMenuOpen() const;
        int32 GetPartyCount() const;
        int32 GetSwitchMenuIndex() const;
        APartyMemberCharacter* GetPartyMember(int32 Index) const;
        FString GetMenuTitle() const;
        bool CanChooseMember(APartyMemberCharacter* Member) const;
        bool SwitchToFirstLivingAlly();
        void BuildPartyList();
        void AddPartyMember(APartyMemberCharacter* NewMember);
        void SwitchTo(APartyMemberCharacter* NewLeader);
        FVector GetAimDirection(class AUnshackledCharacterBase* MyCharacter);
        bool IsDialoguePlaying() const;
        void StartScreenShake(float Duration, float Strength);
protected:
        virtual void BeginPlay() override;
        virtual void SetupInputComponent() override;
        virtual void PlayerTick(float DeltaTime) override;
        void Move(const FInputActionValue& Value);
        void Aim(const FInputActionValue& Value);
        void Attack();
        void Dash();
        void Special();
        void Ultimate();
        void OpenSwitchMenu();
        void CloseSwitchMenu();
        void OpenGroundMenu();
        void CloseGroundMenu();
        void OpenRecallMenu();
        void CloseRecallMenu();
        void OpenMenu(EPartyMenuMode Mode);
        void CloseMenu(EPartyMenuMode Mode);
        void SwitchNext();
        void SwitchPrevious();
        void MoveSwitchSelection(int32 Step);
        void BindMenuInput(class UEnhancedInputComponent* Input);
        bool IsGameMenuOpen() const;
        bool IsItemMenuOpen() const;
        bool IsCharacterInfoOpen() const;
        void ToggleItemMenu();
        void ToggleArtifactMenu();
        void TogglePause();
        void MenuNavigate(const FInputActionValue& Value);
        void MenuNavigateReleased(const FInputActionValue& Value);
        void MenuConfirm();
        void MenuBack();
        void PlayFloorStartScene();
        void UpdateScreenShake(float DeltaTime);
        void StopScreenShake();
        bool bAimWithStick = false;
        float ShakeTimeLeft = 0.0f;
        float ShakeDuration = 0.0f;
        float ShakeStrength = 0.0f;
        FVector ShakeBaseLocation = FVector::ZeroVector;
        UPROPERTY()
        UCameraComponent* ShakeCamera = nullptr;
        FVector LastStickAimDirection = FVector(0.0f, 1.0f, 0.0f);
        bool bSwitchMenuOpen = false;
        EPartyMenuMode SwitchMenuMode = EPartyMenuMode::Switch;
        int32 SwitchMenuIndex = 0;
        UPROPERTY()
        TArray<APartyMemberCharacter*> PartyMembers;
};
