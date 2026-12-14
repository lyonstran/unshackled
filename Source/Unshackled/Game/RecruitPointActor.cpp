#include "RecruitPointActor.h"
#include "Characters/PartyMemberCharacter.h"
#include "Player/UnshackledPlayerController.h"
#include "Game/UnshackledGameInstance.h"
#include "UI/UnshackledHUD.h"
#include "Components/DialogueComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "Components/InputComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "InputCoreTypes.h"
ARecruitPointActor::ARecruitPointActor()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereFinder.Succeeded())
	{
		SphereMesh = SphereFinder.Object;
	}
	Marker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Marker"));
	Marker->SetupAttachment(Root);
	Marker->SetStaticMesh(SphereMesh);
	Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Marker->SetCastShadow(false);
	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Root);
	Light->SetCastShadows(false);
}
void ARecruitPointActor::BeginPlay()
{
	Super::BeginPlay();
	UUnshackledGameInstance* GameInstanceRef = Cast<UUnshackledGameInstance>(GetGameInstance());
	if (GameInstanceRef != nullptr)
	{
		if (GameInstanceRef->CurrentFloor < RecruitFloor)
		{
			Destroy();
			return;
		}
		if (GameInstanceRef->IsRecruited(RecruitId))
		{
			SpawnMember(GetLeaderSpawnLocation());
			Destroy();
			return;
		}
	}
	Marker->SetRelativeScale3D(MarkerScale);
	Light->SetAttenuationRadius(LightRadius);
	Light->SetIntensity(LightIntensity);
	ApplyLook();
	bool bWaitForWaves = false;
	if (GameInstanceRef != nullptr)
	{
		if (GameInstanceRef->CurrentFloor == RecruitFloor)
		{
			bWaitForWaves = true;
		}
	}
	if (bWaitForWaves)
	{
		SetLookVisible(false);
		if (JoinBeforeWave <= 0)
		{
			bJoinsAfterStart = true;
		}
	}
	else
	{
		bReady = true;
	}
	APlayerController* Controller = UGameplayStatics::GetPlayerController(this, 0);
	if (Controller != nullptr)
	{
		EnableInput(Controller);
		if (InputComponent != nullptr)
		{
			FInputKeyBinding& InteractBinding = InputComponent->BindKey(EKeys::E, IE_Pressed, this, &ARecruitPointActor::TryRecruit);
			InteractBinding.bConsumeInput = false;
		}
	}
}
void ARecruitPointActor::ApplyLook()
{
	FLinearColor LookColor = FLinearColor(1.0f, 1.0f, 1.0f);
	if (MemberClass != nullptr)
	{
		const APartyMemberCharacter* DefaultMember = GetDefault<APartyMemberCharacter>(MemberClass);
		LookColor = DefaultMember->AuraColor;
	}
	Light->SetLightColor(LookColor);
	ApplyColorToMesh(Marker, LookColor);
}
void ARecruitPointActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (bJoinsAfterStart)
	{
		UpdateJoinAfterStart();
		return;
	}
	if (bWaitingForScene)
	{
		UpdateRecruitScene();
		return;
	}
	if (bReady)
	{
		if (IsPlayerNearby())
		{
			ShowPrompt();
		}
	}
}
bool ARecruitPointActor::IsStartScenePlaying() const
{
	UDialogueComponent* Dialogue = FindDialogue();
	if (Dialogue == nullptr)
	{
		return false;
	}
	FString SceneText = FString::Printf(TEXT("F%d_Start"), RecruitFloor);
	return Dialogue->IsSceneActive(FName(*SceneText));
}
void ARecruitPointActor::UpdateJoinAfterStart()
{
	if (IsStartScenePlaying())
	{
		return;
	}
	bJoinsAfterStart = false;
	SetActorLocation(GetLeaderSpawnLocation());
	FinishRecruit();
}
bool ARecruitPointActor::IsWaitingForWave(int32 FloorNumber, int32 WaveNumber) const
{
	if (bReady)
	{
		return false;
	}
	if (RecruitFloor != FloorNumber)
	{
		return false;
	}
	if (JoinBeforeWave != WaveNumber)
	{
		return false;
	}
	return true;
}
void ARecruitPointActor::MakeReady()
{
	bReady = true;
	SetLookVisible(true);
	FString Message = FString::Printf(TEXT("%s is waiting nearby"), *GetMemberName());
	ShowRecruitBanner(Message);
}
void ARecruitPointActor::SetLookVisible(bool bVisible)
{
	Marker->SetVisibility(bVisible);
	Light->SetVisibility(bVisible);
}
FString ARecruitPointActor::GetMemberName() const
{
	if (MemberClass != nullptr)
	{
		const APartyMemberCharacter* DefaultMember = GetDefault<APartyMemberCharacter>(MemberClass);
		return DefaultMember->DisplayName;
	}
	return RecruitId.ToString();
}
bool ARecruitPointActor::IsPlayerNearby() const
{
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (PlayerPawn == nullptr)
	{
		return false;
	}
	float Distance = FVector::Dist2D(GetActorLocation(), PlayerPawn->GetActorLocation());
	return Distance <= InteractRadius;
}
void ARecruitPointActor::ShowPrompt() const
{
	AUnshackledHUD* Hud = AUnshackledHUD::FindPlayerHUD(this);
	if (Hud == nullptr)
	{
		return;
	}
	FString Message = FString::Printf(TEXT("Press E to recruit %s"), *GetMemberName());
	Hud->ShowPrompt(Message, FLinearColor(1.0f, 0.85f, 0.2f, 1.0f));
}
void ARecruitPointActor::TryRecruit()
{
	if (!bReady)
	{
		return;
	}
	if (bWaitingForScene)
	{
		return;
	}
	if (!IsPlayerNearby())
	{
		return;
	}
	UUnshackledGameInstance* GameInstanceRef = Cast<UUnshackledGameInstance>(GetGameInstance());
	if (GameInstanceRef == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("Recruit point: set Game Instance Class in Project Settings"));
		return;
	}
	if (MemberClass == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("Recruit point: Member Class is not set"));
		return;
	}
	if (PlayRecruitScene())
	{
		return;
	}
	FinishRecruit();
}
UDialogueComponent* ARecruitPointActor::FindDialogue() const
{
	APlayerController* Controller = UGameplayStatics::GetPlayerController(this, 0);
	if (Controller == nullptr)
	{
		return nullptr;
	}
	return Controller->FindComponentByClass<UDialogueComponent>();
}
bool ARecruitPointActor::PlayRecruitScene()
{
	UDialogueComponent* Dialogue = FindDialogue();
	if (Dialogue == nullptr)
	{
		return false;
	}
	FString SceneText = FString::Printf(TEXT("F%d_Recruit"), RecruitFloor);
	RecruitSceneId = FName(*SceneText);
	bool bStarted = Dialogue->PlayScene(RecruitSceneId);
	if (!bStarted)
	{
		return false;
	}
	bWaitingForScene = true;
	return true;
}
void ARecruitPointActor::UpdateRecruitScene()
{
	UDialogueComponent* Dialogue = FindDialogue();
	if (Dialogue != nullptr)
	{
		if (Dialogue->IsSceneActive(RecruitSceneId))
		{
			return;
		}
	}
	bWaitingForScene = false;
	FinishRecruit();
}
void ARecruitPointActor::FinishRecruit()
{
	UUnshackledGameInstance* GameInstanceRef = Cast<UUnshackledGameInstance>(GetGameInstance());
	if (GameInstanceRef == nullptr)
	{
		return;
	}
	GameInstanceRef->Recruit(RecruitId);
	SpawnMember(GetActorLocation());
	FString Message = FString::Printf(TEXT("%s joined the party!"), *GetMemberName());
	ShowRecruitBanner(Message);
	Destroy();
}
FVector ARecruitPointActor::GetLeaderSpawnLocation() const
{
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (PlayerPawn == nullptr)
	{
		return GetActorLocation();
	}
	return PlayerPawn->GetActorLocation() + JoinOffset;
}
void ARecruitPointActor::SpawnMember(FVector Location)
{
	if (MemberClass == nullptr)
	{
		return;
	}
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (PlayerPawn != nullptr)
	{
		Location.Z = PlayerPawn->GetActorLocation().Z;
	}
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	APartyMemberCharacter* NewMember = World->SpawnActor<APartyMemberCharacter>(MemberClass, Location, FRotator::ZeroRotator, SpawnParams);
	if (NewMember == nullptr)
	{
		return;
	}
	AUnshackledPlayerController* PlayerController = Cast<AUnshackledPlayerController>(UGameplayStatics::GetPlayerController(this, 0));
	if (PlayerController != nullptr)
	{
		PlayerController->AddPartyMember(NewMember);
	}
}
void ARecruitPointActor::ShowRecruitBanner(FString Message)
{
	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	if (PlayerController == nullptr)
	{
		return;
	}
	AUnshackledHUD* Hud = Cast<AUnshackledHUD>(PlayerController->GetHUD());
	if (Hud == nullptr)
	{
		return;
	}
	Hud->ShowBanner(Message, FLinearColor(1.0f, 0.85f, 0.2f, 1.0f), BannerDuration);
}
void ARecruitPointActor::ApplyColorToMesh(UStaticMeshComponent* Mesh, FLinearColor Color)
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
