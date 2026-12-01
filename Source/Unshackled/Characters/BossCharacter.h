#pragma once
#include "CoreMinimal.h"
#include "BattleEnemyCharacter.h"
#include "Materials/MaterialInterface.h"
#include "BossCharacter.generated.h"
UCLASS()
class UNSHACKLED_API ABossCharacter : public ABattleEnemyCharacter
{
	GENERATED_BODY()
public:
	ABossCharacter();
	virtual void Tick(float DeltaTime) override;
	virtual void SpawnStorySummons(ATurnBattleManager* Manager);
	void StartVanish();
	UPROPERTY(EditAnywhere, Category = "Boss")
	FName BossId;
	UPROPERTY(EditAnywhere, Category = "Boss")
	FName ExcludedMemberId;
	UPROPERTY(EditAnywhere, Category = "Boss")
	float VanishDuration = 2.5f;
	UPROPERTY(EditAnywhere, Category = "Boss")
	UMaterialInterface* VanishMaterial = nullptr;
protected:
	void UpdateVanish(float DeltaTime);
	bool bVanishing = false;
	float VanishTimeLeft = 0.0f;
};