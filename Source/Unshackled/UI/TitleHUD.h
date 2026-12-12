#pragma once
#include "CoreMinimal.h"
#include "UI/UnshackledHUD.h"
#include "TitleHUD.generated.h"
UCLASS()
class UNSHACKLED_API ATitleHUD : public AUnshackledHUD
{
	GENERATED_BODY()
public:
	ATitleHUD();
	UPROPERTY(EditAnywhere, Category = "Title")
	FString GameTitle = TEXT("Unshackled");
	UPROPERTY(EditAnywhere, Category = "Title")
	float TitleScale = 8.0f;
	UPROPERTY(EditAnywhere, Category = "Title")
	float TitleTopFraction = 0.18f;
	UPROPERTY(EditAnywhere, Category = "Title")
	FLinearColor TitleColor = FLinearColor(1.0f, 0.85f, 0.2f, 1.0f);
	UPROPERTY(EditAnywhere, Category = "Title")
	FLinearColor BackgroundColor = FLinearColor(0.0f, 0.0f, 0.0f, 1.0f);
protected:
	virtual void DrawExtraHUD() override;
};
