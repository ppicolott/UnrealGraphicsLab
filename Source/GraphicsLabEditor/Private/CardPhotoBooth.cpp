#include "CardPhotoBooth.h"
#include "Card/CardActor.h"
#include "Card/CardData.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/KismetRenderingLibrary.h"

namespace
{
	// The same card the showcase uses
	const TCHAR* CardClassPath = TEXT("/Game/GraphicsLab/Card/Blueprints/BP_Card.BP_Card_C");
	
	// 63:88 like the card, and both sides are multiples of 4 (BC7 compresses blocks of 4x4 pixels)
	const FIntPoint PhotoSize(504, 704);
	
	constexpr double CardAspect = 63.0 / 88.0; // width / height of a trading card
	constexpr double CameraDistance = 500.0;
	
	// The card faces the camera along +X
	const FVector ToCamera = FVector::ForwardVector;
	
	TAutoConsoleVariable<float> CVarBoothExposure(
		TEXT("card.Booth.Exposure"), 0.0f,
		TEXT("Exposure compensation of the baked thumbnails, in stops, on top of the level's (negative is darker)."));
}

ACardPhotoBooth::ACardPhotoBooth()
{
	PrimaryActorTick.bCanEverTick = false;
	
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	
	Capture = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("Capture"));
	Capture->SetupAttachment(RootComponent);
	
	// Photos only when asked, and only of the card
	Capture->bCaptureEveryFrame = false;
	Capture->bCaptureOnMovement = false;
	Capture->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	
	// Without a persistent state the renderer ignores the exposure, and the photos come out dark
	Capture->bAlwaysPersistRenderingState = true;
	
	// Tonemapped like the main view (the exposure comes from the level in CopyLevelPostProcess)
	Capture->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
	Capture->ProjectionType = ECameraProjectionMode::Orthographic;
	
	Capture->ShowFlags.SetMotionBlur(false);
	
	// Captures render without Lumen, so the Sky Light falls back to Distance Field AO for its shadowing.
	// The card's layers sit a hair apart and their distance fields would shade each other black
	Capture->ShowFlags.SetDistanceFieldAO(false);
}

void ACardPhotoBooth::Prepare()
{
	CopyLevelPostProcess();
	SpawnCard();
	
	// Plain RGBA8, not RGBA8_SRGB: FinalColorLDR already comes out display-ready, and an sRGB target would
	// apply the gamma a second time (the photos came out pale, with gray blacks)
	Target = UKismetRenderingLibrary::CreateRenderTarget2D(this, PhotoSize.X, PhotoSize.Y, RTF_RGBA8, FLinearColor::Black);
	Capture->TextureTarget = Target;
}

void ACardPhotoBooth::CopyLevelPostProcess()
{
	// Scene captures ignore Post Process Volumes, so copy the level's global one to get the showcase's
	// exposure and color
	for (TActorIterator<APostProcessVolume> It(GetWorld()); It; ++It)
	{
		if (It->bUnbound && It->bEnabled)
		{
			Capture->PostProcessSettings = It->Settings;
			break;
		}
	}
	
	Capture->PostProcessSettings.bOverride_AutoExposureBias = true;
	Capture->PostProcessSettings.AutoExposureBias += CVarBoothExposure.GetValueOnGameThread();
	
	// The showcase's vignette would darken the corners of every photo
	Capture->PostProcessSettings.bOverride_VignetteIntensity = true;
	Capture->PostProcessSettings.VignetteIntensity = 0.0f;
}

void ACardPhotoBooth::SpawnCard()
{
	UClass* CardClass = LoadClass<ACardActor>(nullptr, CardClassPath);
	if (!CardClass)
	{
		return;
	}
	
	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.ObjectFlags |= RF_Transient; // never saved with the level
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Card = GetWorld()->SpawnActor<ACardActor>(CardClass, FTransform::Identity, Params);
	if (!Card)
	{
		return;
	}
	
	Card->PlaceFacing(GetActorLocation(), ToCamera);
	
	TArray<UPrimitiveComponent*> Primitives;
	Card->GetComponents(Primitives);
	for (UPrimitiveComponent* Primitive : Primitives)
	{
		Primitive->SetVisibleInSceneCaptureOnly(true); // never seen in the editor's viewport
		Primitive->bForceMipStreaming = true; // full-resolution textures even though it's far away
	}
	Capture->ShowOnlyActorComponents(Card);
	
	// The photo's height is the card's height; the width follows the 63:88 render target
	const FBox Bounds = Card->GetComponentsBoundingBox(/*bNonColliding*/true);
	Capture->OrthoWidth = Bounds.GetSize().Z * CardAspect;
	Capture->SetWorldLocationAndRotation(Bounds.GetCenter() + ToCamera * CameraDistance, (-ToCamera).Rotation());
}

UTextureRenderTarget2D* ACardPhotoBooth::Photograph(UCardData* CardData)
{
	if (!CardData || !Card || !Target)
	{
		return nullptr;
	}
	
	Card->SetCardData(CardData); // material and text are ready right after this
	Capture->bCameraCutThisFrame = true; // nothing from the previous card's photo leaks into this one
	Capture->CaptureScene();
	return Target;
}

void ACardPhotoBooth::Destroyed()
{
	// The card goes away with the booth, without marking the level as changed
	if (Card)
	{
		Card->Destroy(/*bNetForce*/false, /*bShouldModifyLevel*/false);
	}
	Super::Destroyed();
}
