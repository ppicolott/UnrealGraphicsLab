#include "CardPhotoBooth.h"
#include "CardActor.h"
#include "CardCollectionSettings.h"
#include "CardData.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/AssetManager.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/KismetRenderingLibrary.h"

namespace
{
	constexpr double CardAspect = 63.0 / 88.0; // width / height of a trading card
	constexpr double CameraDistance = 500.0;
	
	// The two cards stand side by side, far enough apart that one never shows in the other's photo
	const FVector LiveCardOffset(0.0, 1000.0, 0.0);
	
	// Every card faces the booth's camera along +X
	const FVector ToCamera = FVector::ForwardVector;
	
	// Tuning knobs for matching the photos to the showcase, typed in the console during Play.
	// After changing one, card.Booth.Retake photographs the cached thumbnails again
	TAutoConsoleVariable<float> CVarBoothExposure(
		TEXT("card.Booth.Exposure"), 0.0f,
		TEXT("Exposure compensation of the album photos, in stops, on top of the level's (negative is darker)."));
	
	TAutoConsoleVariable<bool> CVarBoothSkyReflections(
		TEXT("card.Booth.SkyReflections"), true,
		TEXT("Whether the album photos reflect the Sky Light's cubemap (the showcase reflects the dark scene instead)."));
	
	FAutoConsoleCommandWithWorld CmdBoothRetake(
		TEXT("card.Booth.Retake"),
		TEXT("Photographs every cached album thumbnail again with the current card.Booth settings."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
		{
			for (TActorIterator<ACardPhotoBooth> It(World); It; ++It)
			{
				It->RetakeThumbnails();
			}
		}));
}

ACardPhotoBooth::ACardPhotoBooth()
{
	PrimaryActorTick.bCanEverTick = false;
	
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	
	Capture = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("Capture"));
	Capture->SetupAttachment(RootComponent);
	
	// Photos only when asked, and only of the card being photographed
	Capture->bCaptureEveryFrame = false;
	Capture->bCaptureOnMovement = false;
	
	// Without a persistent state the renderer ignores the exposure, and the photos come out dark
	Capture->bAlwaysPersistRenderingState = true;
	
	Capture->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	
	// Tonemapped like the main view (the exposure comes from the level in CopyLevelPostProcess)
	Capture->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
	Capture->ProjectionType = ECameraProjectionMode::Orthographic;
	
	Capture->ShowFlags.SetMotionBlur(false);

	// Captures render without Lumen, so the Sky Light falls back to Distance Field AO for its shadowing.
	// The card's layers sit a hair apart and their distance fields would shade each other black
	Capture->ShowFlags.SetDistanceFieldAO(false);
}

void ACardPhotoBooth::BeginPlay()
{
	Super::BeginPlay();
	Prepare();
}

void ACardPhotoBooth::Prepare()
{
	CopyLevelPostProcess();
	ThumbnailCard = SpawnCard(GetActorLocation(), ThumbnailFrame);
	LiveCard = SpawnCard(GetActorLocation() + LiveCardOffset, LiveFrame);
}

void ACardPhotoBooth::Destroyed()
{
	// The cards go away with the booth, without marking the level as changed
	for (ACardActor* Card : { ThumbnailCard.Get(), LiveCard.Get() })
	{
		if (Card)
		{
			Card->Destroy(/*bNetForce*/false, /*bShouldModifyLevel*/false);
		}
	}
	Super::Destroyed();
}

void ACardPhotoBooth::CopyLevelPostProcess()
{
	// Scene captures ignore Post Process Volumes and start from the engine defaults (auto exposure with no
	// history, which left every lit pixel nearly black). Copy the level's global volume so the photos get
	// the same exposure and color as the showcase
	for (TActorIterator<APostProcessVolume> It(GetWorld()); It; ++It)
	{
		if (It->bUnbound && It->bEnabled)
		{
			Capture->PostProcessSettings = It->Settings;
			LevelExposureBias = It->Settings.AutoExposureBias;
			break;
		}
	}
	
	// The showcase's vignette would darken the corners of every photo
	Capture->PostProcessSettings.bOverride_VignetteIntensity = true;
	Capture->PostProcessSettings.VignetteIntensity = 0.0f;
}

ACardActor* ACardPhotoBooth::SpawnCard(const FVector& Center, FCardFrame& OutFrame)
{
	const TSubclassOf<ACardActor> CardClass = GetDefault<UCardCollectionSettings>()->PhotoBoothCardClass.LoadSynchronous();
	if (!CardClass)
	{
		return nullptr;
	}
	
	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.ObjectFlags |= RF_Transient; // never saved with the level
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACardActor* Card = GetWorld()->SpawnActor<ACardActor>(CardClass, FTransform::Identity, Params);
	if (!Card)
	{
		return nullptr;
	}
	
	Card->PlaceFacing(Center, ToCamera);
	
	TArray<UPrimitiveComponent*> Primitives;
	Card->GetComponents(Primitives);
	for (UPrimitiveComponent* Primitive : Primitives)
	{
		Primitive->SetVisibleInSceneCaptureOnly(true); // never seen by the player's camera
		Primitive->bForceMipStreaming = true; // full-resolution textures even though it's far away
	}
	
	// The photo's height is the card's height; the width follows the 63:88 render target
	const FBox Bounds = Card->GetComponentsBoundingBox(/*bNonColliding*/true);
	OutFrame.Center = Bounds.GetCenter();
	OutFrame.OrthoWidth = Bounds.GetSize().Z * CardAspect;
	return Card;
}

UTextureRenderTarget2D* ACardPhotoBooth::CreateTarget()
{
	const FIntPoint Size = GetDefault<UCardCollectionSettings>()->ThumbnailSize;
	// Plain RGBA8, not RGBA8_SRGB: FinalColorLDR already comes out display-ready, and an sRGB target would
	// apply the gamma a second time (the photos came out pale, with gray blacks)
	return UKismetRenderingLibrary::CreateRenderTarget2D(this, Size.X, Size.Y, RTF_RGBA8, FLinearColor::Black);
}

void ACardPhotoBooth::Photograph(ACardActor* Card, const FCardFrame& Frame, UTextureRenderTarget2D* Target)
{
	if (!Card || !Target)
	{
		return;
	}
	
	// Read every photo, so console changes apply right away
	Capture->PostProcessSettings.bOverride_AutoExposureBias = true;
	Capture->PostProcessSettings.AutoExposureBias = LevelExposureBias + CVarBoothExposure.GetValueOnGameThread();
	Capture->ShowFlags.SetReflectionEnvironment(CVarBoothSkyReflections.GetValueOnGameThread());
	
	Capture->OrthoWidth = Frame.OrthoWidth;
	Capture->SetWorldLocationAndRotation(Frame.Center + ToCamera * CameraDistance, (-ToCamera).Rotation());
	
	Capture->ClearShowOnlyComponents();
	Capture->ShowOnlyActorComponents(Card);
	Capture->TextureTarget = Target;
	Capture->bCameraCutThisFrame = true; // nothing from the previous card's photo leaks into this one
	Capture->CaptureScene();
}

UTextureRenderTarget2D* ACardPhotoBooth::GetThumbnail(UCardData* Card)
{
	if (!Card || !ThumbnailCard)
	{
		return nullptr;
	}
	
	const FPrimaryAssetId CardId = Card->GetPrimaryAssetId();
	if (const TObjectPtr<UTextureRenderTarget2D>* Cached = Thumbnails.Find(CardId))
	{
		return *Cached;
	}
	
	UTextureRenderTarget2D* Target = CreateTarget();
	ThumbnailCard->SetCardData(Card); // material and text are ready right after this
	Photograph(ThumbnailCard, ThumbnailFrame, Target);
	
	Thumbnails.Add(CardId, Target);
	return Target;
}

void ACardPhotoBooth::RetakeThumbnails()
{
	for (const TPair<FPrimaryAssetId, TObjectPtr<UTextureRenderTarget2D>>& Thumbnail : Thumbnails)
	{
		if (UCardData* Card = UAssetManager::Get().GetPrimaryAssetObject<UCardData>(Thumbnail.Key))
		{
			ThumbnailCard->SetCardData(Card);
			Photograph(ThumbnailCard, ThumbnailFrame, Thumbnail.Value);
		}
	}
}

UTextureRenderTarget2D* ACardPhotoBooth::BeginLive(UCardData* Card, const UObject* Requester)
{
	if (!Card || !Requester || !LiveCard)
	{
		return nullptr;
	}
	
	if (!LiveTarget)
	{
		LiveTarget = CreateTarget();
	}
	
	if (LiveCardData != Card)
	{
		LiveCardData = Card;
		LiveCard->SetCardData(Card);
	}
	LiveCard->ResetUserRotation();
	LiveOwner = Requester;
	
	// First photo right away, so the slot never shows the previous card for a frame
	Photograph(LiveCard, LiveFrame, LiveTarget);
	return LiveTarget;
}

void ACardPhotoBooth::UpdateLive(const UObject* Requester, FVector2D Tilt, FVector2D GlareUV, bool bGlare)
{
	if (!IsLiveOwner(Requester))
	{
		return;
	}
	
	// The card eases toward these in its own Tick, so the photos animate smoothly
	LiveCard->SetTiltInput(Tilt * LiveTiltScale);
	LiveCard->SetGlare(GlareUV, bGlare);
	Photograph(LiveCard, LiveFrame, LiveTarget);
}

void ACardPhotoBooth::EndLive(const UObject* Requester)
{
	if (!IsLiveOwner(Requester))
	{
		return;
	}
	
	LiveCard->SetTiltInput(FVector2D::ZeroVector);
	LiveCard->SetGlare(FVector2D(0.5, 0.5), false);
	LiveOwner.Reset();
}
