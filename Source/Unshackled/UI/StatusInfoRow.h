#pragma once
#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "StatusInfoRow.generated.h"
USTRUCT(BlueprintType)
struct FStatusInfoRow : public FTableRowBase
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Short;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Description;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bHarmful = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bHidden = false;
};
