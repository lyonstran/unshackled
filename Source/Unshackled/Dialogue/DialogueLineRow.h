#pragma once
#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "DialogueLineRow.generated.h"
UENUM(BlueprintType)
enum class EDialogueLineKind : uint8
{
	Line,
	Narration,
	Tutorial,
	Crawl,
	Title
};
USTRUCT(BlueprintType)
struct FDialogueLineRow : public FTableRowBase
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName SceneId;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EDialogueLineKind Kind = EDialogueLineKind::Line;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Speaker;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Text;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString ChoiceA;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString ChoiceB;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString ChoiceC;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString ReplySpeaker;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString ReplyA;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString ReplyB;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString ReplyC;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSoftObjectPtr<UTexture2D> Portrait;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName AfterChoice;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Cue;
};
