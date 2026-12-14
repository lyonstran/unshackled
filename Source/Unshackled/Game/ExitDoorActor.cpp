#include "ExitDoorActor.h"
#include "Waves/WaveSpawner.h"
#include "Game/UnshackledGameInstance.h"
#include "UI/UnshackledHUD.h"
#include "Player/UnshackledPlayerController.h"
#include "Components/DialogueComponent.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "Components/InputComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "InputCoreTypes.h"
AExitDoorActor::AExitDoorActor()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereFinder.Succeeded())
	{
		SphereMesh = SphereFinder.Object;
	}
	ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeFinder.Succeeded())
	{
		CubeMesh = CubeFinder.Object;
	}
	DoorSlab = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorSlab"));
	DoorSlab->SetupAttachment(Root);
	DoorSlab->SetStaticMesh(CubeMesh);
	DoorSlab->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DoorSlab->SetCastShadow(false);
	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Root);
	Light->SetAttenuationRadius(LightRadius);
	Light->SetCastShadows(false);
}
void AExitDoorActor::BeginPlay()
{
	Super::BeginPlay();
	DoorSlab->SetRelativeScale3D(SlabScale);
	ApplyLockedLook();
	APlayerController* Controller = UGameplayStatics::GetPlayerController(this, 0);
	if (Controller != nullptr)
	{
		EnableInput(Controller);
		if (InputComponent != nullptr)
		{
			FInputKeyBinding& InteractBinding = InputComponent->BindKey(EKeys::E, IE_Pressed, this, &AExitDoorActor::TryUseDoor);
			InteractBinding.bConsumeInput = false;
		}
	}
}
void AExitDoorActor::ApplyLockedLook()
{
	bUnlocked = false;
	Light->SetIntensity(LockedLightIntensity);
	Light->SetLightColor(LockedColor);
	ApplyColorToMesh(DoorSlab, LockedColor);
}
void AExitDoorActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UpdateReadyAnswer();
	if (Spawner == nullptr)
	{
		FindSpawner();
	}
	if (!bUnlocked)
	{
		if (Spawner != nullptr)
		{
			if (Spawner->IsFloorCleared())
			{
				UnlockDoor();
			}
		}
	}
	if (bUnlocked)
	{
		PulseLight(DeltaTime);
		if (PortalGlow != nullptr)
		{
			PortalGlow->AddLocalRotation(FRotator(0.0f, GlowSpinSpeed * DeltaTime, 0.0f));
		}
	}
	if (IsPlayerNearby())
	{
		ShowPrompt();
	}
}
void AExitDoorActor::FindSpawner()
{
	TActorIterator<AWaveSpawner> It(GetWorld());
	if (It)
	{
		Spawner = *It;
	}
}
void AExitDoorActor::UnlockDoor()
{
	bUnlocked = true;
	Light->SetLightColor(UnlockedColor);
	Light->SetIntensity(UnlockedLightIntensity);
	ApplyColorToMesh(DoorSlab, UnlockedColor);
	AddPortalGlow();
	ShakeScreen();
}
void AExitDoorActor::ShakeScreen()
{
	AUnshackledPlayerController* Controller = Cast<AUnshackledPlayerController>(UGameplayStatics::GetPlayerController(this, 0));
	if (Controller == nullptr)
	{
		return;
	}
	Controller->StartScreenShake(UnlockShakeDuration, UnlockShakeStrength);
}
UDialogueComponent* AExitDoorActor::FindDialogue() const
{
	APlayerController* Controller = UGameplayStatics::GetPlayerController(this, 0);
	if (Controller == nullptr)
	{
		return nullptr;
	}
	return Controller->FindComponentByClass<UDialogueComponent>();
}
bool AExitDoorActor::AskIfReady()
{
	if (bWaitingForAnswer)
	{
		return true;
	}
	UDialogueComponent* Dialogue = FindDialogue();
	if (Dialogue == nullptr)
	{
		return false;
	}
	UUnshackledGameInstance* GameInstanceRef = Cast<UUnshackledGameInstance>(GetGameInstance());
	if (GameInstanceRef == nullptr)
	{
		return false;
	}
	ReadySceneId = GameInstanceRef->GetFloorSceneId(TEXT("Ready"));
	bool bStarted = Dialogue->PlayScene(ReadySceneId);
	if (!bStarted)
	{
		return false;
	}
	bWaitingForAnswer = true;
	return true;
}
void AExitDoorActor::UpdateReadyAnswer()
{
	if (!bWaitingForAnswer)
	{
		return;
	}
	UDialogueComponent* Dialogue = FindDialogue();
	if (Dialogue == nullptr)
	{
		bWaitingForAnswer = false;
		return;
	}
	if (Dialogue->IsSceneActive(ReadySceneId))
	{
		return;
	}
	bWaitingForAnswer = false;
	if (Dialogue->GetLastChoiceIndex() == 0)
	{
		TravelToNextFloor();
	}
}
void AExitDoorActor::AddPortalGlow()
{
	if (PortalGlow != nullptr)
	{
		return;
	}
	PortalGlow = NewObject<UStaticMeshComponent>(this, TEXT("PortalGlow"));
	PortalGlow->SetStaticMesh(SphereMesh);
	PortalGlow->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PortalGlow->SetCastShadow(false);
	PortalGlow->AttachToComponent(Root, FAttachmentTransformRules::KeepRelativeTransform);
	PortalGlow->SetRelativeScale3D(FVector(GlowScale, GlowScale, GlowScale));
	PortalGlow->RegisterComponent();
	ApplyColorToMesh(PortalGlow, UnlockedColor);
}
void AExitDoorActor::RemovePortalGlow()
{
	if (PortalGlow == nullptr)
	{
		return;
	}
	PortalGlow->DestroyComponent();
	PortalGlow = nullptr;
}
void AExitDoorActor::PulseLight(float DeltaTime)
{
	PulseTime = PulseTime + DeltaTime;
	float PulseWave = FMath::Sin(PulseTime * PulseSpeed);
	float Brightness = UnlockedLightIntensity * (1.0f + PulseAmount * PulseWave);
	Light->SetIntensity(Brightness);
}
bool AExitDoorActor::CanLeave() const
{
	return bUnlocked;
}
bool AExitDoorActor::IsPlayerNearby() const
{
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (PlayerPawn == nullptr)
	{
		return false;
	}
	float Distance = FVector::Dist2D(GetActorLocation(), PlayerPawn->GetActorLocation());
	return Distance <= InteractRadius;
}
void AExitDoorActor::ShowPrompt() const
{
	AUnshackledHUD* Hud = AUnshackledHUD::FindPlayerHUD(this);
	if (Hud == nullptr)
	{
		return;
	}
	FLinearColor OpenColor = FLinearColor(0.4f, 1.0f, 0.5f, 1.0f);
	FLinearColor SealedColor = FLinearColor(1.0f, 0.35f, 0.3f, 1.0f);
	if (bUnlocked)
	{
		if (DestinationLevelName.IsNone())
		{
			Hud->ShowPrompt(TEXT("Press E to go to the next floor"), OpenColor);
		}
		else
		{
			Hud->ShowPrompt(TEXT("Press E to face the boss"), OpenColor);
		}
	}
	else
	{
		Hud->ShowPrompt(TEXT("The door is sealed. Clear the floor first."), SealedColor);
	}
}
void AExitDoorActor::TryUseDoor()
{
	if (!CanLeave())
	{
		return;
	}
	if (!IsPlayerNearby())
	{
		return;
	}
	if (AskIfReady())
	{
		return;
	}
	TravelToNextFloor();
}
void AExitDoorActor::TravelToNextFloor()
{
	UUnshackledGameInstance* GameInstanceRef = Cast<UUnshackledGameInstance>(GetGameInstance());
	if (GameInstanceRef == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("Exit door: set Game Instance Class in Project Settings"));
		return;
	}
	if (DestinationLevelName.IsNone())
	{
		bool bAdvanced = GameInstanceRef->AdvanceFloor();
		if (!bAdvanced)
		{
			AUnshackledHUD* Hud = AUnshackledHUD::FindPlayerHUD(this);
			if (Hud != nullptr)
			{
				Hud->ShowBanner(TEXT("You escaped!"), FLinearColor(1.0f, 0.85f, 0.2f, 1.0f), 6.0f);
			}
			return;
		}
	}
	FName NextLevelName = DestinationLevelName;
	if (NextLevelName.IsNone())
	{
		FString CurrentLevelName = UGameplayStatics::GetCurrentLevelName(this, true);
		NextLevelName = FName(*CurrentLevelName);
	}
	GameInstanceRef->ReachCheckpoint(NextLevelName);
	RemovePortalGlow();
	UGameplayStatics::OpenLevel(this, NextLevelName);
}
void AExitDoorActor::ApplyColorToMesh(UStaticMeshComponent* Mesh, FLinearColor Color)
{
	UMaterialInstanceDynamic* DynamicMaterial = nullptr;
	if (ColorMaterial != nullptr)
	{
		DynamicMaterial = UMaterialInstanceDynamic::Create(ColorMaterial, this);
		Mesh->SetMaterial(0, DynamicMaterial);
	}
	else
	{
		DynamicMaterial = Mesh->CreateDynamicMaterialInstance(0);
	}
	if (DynamicMaterial != nullptr)
	{
		DynamicMaterial->SetVectorParameterValue(TEXT("Color"), Color);
	}
}
