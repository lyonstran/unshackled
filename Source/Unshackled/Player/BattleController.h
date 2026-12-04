#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "Components/GameMenuComponent.h"
#include "Components/DialogueComponent.h"
#include "Components/CharacterInfoComponent.h"
#include "BattleController.generated.h"
class ATurnBattleManager;
UCLASS()
class UNSHACKLED_API ABattleController : public APlayerController
{
	GENERATED_BODY()
public:
	ABattleController();
	UPROPERTY(VisibleAnywhere, Category = "Menu")
	UGameMenuComponent* GameMenu;
	UPROPERTY(VisibleAnywhere, Category = "Menu")
	UDialogueComponent* Dialogue;
	UPROPERTY(VisibleAnywhere, Category = "Menu")
	UCharacterInfoComponent* CharacterInfo;
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputMappingContext* MappingContext;
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* NavigateAction;
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* ConfirmAction;
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* BackAction;
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* PauseAction;
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* InfoAction;
	UPROPERTY(EditAnywhere, Category = "Input")
	float PressThreshold = 0.5f;
	UPROPERTY(EditAnywhere, Category = "Input")
	float ReleaseThreshold = 0.3f;
protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
private:
	bool bNavigateLatched = false;
	ATurnBattleManager* FindManager() const;
	bool IsGameMenuOpen() const;
	bool IsDialoguePlaying() const;
	bool IsCharacterInfoOpen() const;
	bool CanManagerGoBack(ATurnBattleManager* Manager) const;
	void Navigate(const FInputActionValue& Value);
	void NavigateReleased(const FInputActionValue& Value);
	void Confirm(const FInputActionValue& Value);
	void Back(const FInputActionValue& Value);
	void TogglePause(const FInputActionValue& Value);
	void ToggleCharacterInfo(const FInputActionValue& Value);
};
