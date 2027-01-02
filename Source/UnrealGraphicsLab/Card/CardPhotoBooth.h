#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CardPhotoBooth.generated.h"

class ACardActor;
class UCardData;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;

// Photographs cards into render targets for the album, far away from the showcase and visible only to its camera.
// Thumbnails are taken once and cached. The card under the mouse goes "live": a second card is photographed
// every frame, tilting toward the mouse with its glare, so the hover keeps the holo effects.
UCLASS(NotBlueprintable)
class UNREALGRAPHICSLAB_API ACardPhotoBooth : public AActor
{
	GENERATED_BODY()

public:
	ACardPhotoBooth();
	
	// The card's photo, taken the first time it's asked for
	UTextureRenderTarget2D* GetThumbnail(UCardData* Card);
	
	// Starts photographing Card every UpdateLive call and returns the target the photos go to.
	// Only one owner at a time: a new BeginLive takes the live card from the previous owner
	UTextureRenderTarget2D* BeginLive(UCardData* Card, const UObject* Requester);
	
	// Tilt is -1..1 per axis (like ACardActor::SetTiltInput), GlareUV is in the card material's UV
	void UpdateLive(const UObject* Requester, FVector2D Tilt, FVector2D GlareUV, bool bGlare);
	
	void EndLive(const UObject* Requester);
	
	bool IsLiveOwner(const UObject* Requester) const { return Requester && LiveOwner.Get() == Requester; }
	
	// Photographs the cached thumbnails again (card.Booth.Retake in the console)
	void RetakeThumbnails();
	
	void Prepare();
	
protected:
	virtual void BeginPlay() override;
	virtual void Destroyed() override;
	
	UPROPERTY(VisibleAnywhere, Category = "Photo Booth")
	TObjectPtr<USceneCaptureComponent2D> Capture;
	
	// Thumbnails must fit the frame: a smaller tilt than the showcase keeps the card inside the photo
	UPROPERTY(EditAnywhere, Category = "Photo Booth", meta = (ClampMin = 0, ClampMax = 1))
	float LiveTiltScale = 0.4f;

private:
	void CopyLevelPostProcess();
	
	// Where the camera points and how wide the photo is, measured once with the card at rest
	struct FCardFrame
	{
		FVector Center = FVector::ZeroVector;
		double OrthoWidth = 0.0;
	};
	
	ACardActor* SpawnCard(const FVector& Center, FCardFrame& OutFrame);
	void Photograph(ACardActor* Card, const FCardFrame& Frame, UTextureRenderTarget2D* Target);
	UTextureRenderTarget2D* CreateTarget();
	
	// The level volume's exposure, which card.Booth.Exposure is added to
	float LevelExposureBias = 0.0f;
	
	FCardFrame ThumbnailFrame;
	FCardFrame LiveFrame;
	
	// One card for the cached thumbnails and one for the live hover, so neither waits for the other
	UPROPERTY(Transient)
	TObjectPtr<ACardActor> ThumbnailCard;
	
	UPROPERTY(Transient)
	TObjectPtr<ACardActor> LiveCard;
	
	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> LiveTarget;
	
	UPROPERTY(Transient)
	TObjectPtr<UCardData> LiveCardData;
	
	UPROPERTY(Transient)
	TMap<FPrimaryAssetId, TObjectPtr<UTextureRenderTarget2D>> Thumbnails;
	
	TWeakObjectPtr<const UObject> LiveOwner;
};
