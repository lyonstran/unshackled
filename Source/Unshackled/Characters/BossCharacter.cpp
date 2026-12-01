#include "Characters/BossCharacter.h"
#include "PaperFlipbookComponent.h"
#include "UObject/ConstructorHelpers.h"
ABossCharacter::ABossCharacter()
{
	bIsEnemy = true;
	DisplayName = TEXT("Boss");
	ConstructorHelpers::FObjectFinder<UMaterialInterface> VanishFinder(TEXT("/Paper2D/TranslucentUnlitSpriteMaterial.TranslucentUnlitSpriteMaterial"));
	if (VanishFinder.Succeeded())
	{
		VanishMaterial = VanishFinder.Object;
	}
}
void ABossCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UpdateVanish(DeltaTime);
}
void ABossCharacter::SpawnStorySummons(ATurnBattleManager* Manager)
{
}
void ABossCharacter::StartVanish()
{
	if (bVanishing)
	{
		return;
	}
	bVanishing = true;
	VanishTimeLeft = VanishDuration;
	if (VanishMaterial != nullptr)
	{
		GetSprite()->SetMaterial(0, VanishMaterial);
	}
}
void ABossCharacter::UpdateVanish(float DeltaTime)
{
	if (!bVanishing)
	{
		return;
	}
	VanishTimeLeft = VanishTimeLeft - DeltaTime;
	if (VanishTimeLeft <= 0.0f)
	{
		SetActorHiddenInGame(true);
		return;
	}
	FLinearColor NewColor = BaseSpriteColor;
	NewColor.A = VanishTimeLeft / VanishDuration;
	GetSprite()->SetSpriteColor(NewColor);
}