#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CardPhotoBooth.generated.h"

class ACardActor;
class UCardData;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;

// Photographs cards for the album thumbnails, far away from the showcase and lit by the same level.
// Only the bake tool uses it, so it never reaches the packaged game
UCLASS(NotBlueprintable, NotPlaceable, Transient)
class ACardPhotoBooth : public AActor
{
	GENERATED_BODY()

public:
	ACardPhotoBooth();
	
	// Spawns the card and copies the level's exposure. Call it once, before the first photo
	void Prepare();
	
	// Every photo goes to the same target, so copy it before taking the next one
	UTextureRenderTarget2D* Photograph(UCardData* CardData);

protected:
	virtual void Destroyed() override;
	
	UPROPERTY(VisibleAnywhere, Category = "Photo Booth")
	TObjectPtr<USceneCaptureComponent2D> Capture;

private:
	void CopyLevelPostProcess();
	void SpawnCard();
	
	UPROPERTY(Transient)
	TObjectPtr<ACardActor> Card;
	
	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> Target;
};
