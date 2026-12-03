#include "Game/FloorTintActor.h"
#include "PaperTileMapComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Game/UnshackledGameInstance.h"
AFloorTintActor::AFloorTintActor()
{
	PrimaryActorTick.bCanEverTick = false;
	FloorColors.Add(FLinearColor(0.75f, 0.6f, 0.9f, 1.0f));
	FloorColors.Add(FLinearColor(0.6f, 0.85f, 0.6f, 1.0f));
	FloorColors.Add(FLinearColor(0.9f, 0.55f, 0.55f, 1.0f));
	FloorColors.Add(FLinearColor(0.95f, 0.9f, 0.55f, 1.0f));
}
void AFloorTintActor::BeginPlay()
{
	Super::BeginPlay();
	ApplyFloorColor();
}
int32 AFloorTintActor::GetCurrentFloor()
{
	UUnshackledGameInstance* GameInstanceRef = Cast<UUnshackledGameInstance>(UGameplayStatics::GetGameInstance(this));
	if (GameInstanceRef == nullptr)
	{
		return 1;
	}
	return GameInstanceRef->CurrentFloor;
}
void AFloorTintActor::ApplyFloorColor()
{
	if (TileMap == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("Floor tint: Tile Map is not set"));
		return;
	}
	int32 ColorIndex = GetCurrentFloor() - 1;
	if (ColorIndex < 0)
	{
		return;
	}
	if (ColorIndex >= FloorColors.Num())
	{
		return;
	}
	UPaperTileMapComponent* TileMapComponent = TileMap->GetRenderComponent();
	if (TileMapComponent == nullptr)
	{
		return;
	}
	TileMapComponent->SetMobility(EComponentMobility::Movable);
	TileMapComponent->SetTileMapColor(FloorColors[ColorIndex]);
}
