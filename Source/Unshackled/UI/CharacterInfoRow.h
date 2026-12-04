#pragma once
#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "CharacterInfoRow.generated.h"
USTRUCT(BlueprintType)
struct FCharacterInfoRow : public FTableRowBase
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName MemberId;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bTurnBased = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Title;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Text;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName OverworldSlot;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName BattleMoveId;
};
