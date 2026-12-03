#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PaperTileMapActor.h"
#include "FloorTintActor.generated.h"
UCLASS()
class UNSHACKLED_API AFloorTintActor : public AActor
{
	GENERATED_BODY()
public:
	AFloorTintActor();
	UPROPERTY(EditAnywhere, Category = "Floor Tint")
	APaperTileMapActor* TileMap = nullptr;
	UPROPERTY(EditAnywhere, Category = "Floor Tint")
	TArray<FLinearColor> FloorColors;
protected:
	virtual void BeginPlay() override;
	int32 GetCurrentFloor();
	void ApplyFloorColor();
};
