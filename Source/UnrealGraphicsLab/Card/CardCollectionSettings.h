#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "CardCollectionSettings.generated.h"

class ACardActor;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Card Collection"))
class UNREALGRAPHICSLAB_API UCardCollectionSettings : public UDeveloperSettings
{
	GENERATED_BODY()
	
public:
	// Cards the player owns when the game starts (until boosters and saving/loading exist)
	UPROPERTY(Config, EditAnywhere, Category = "Collection", meta = (AllowedTypes = "CardData"))
	TArray<FPrimaryAssetId> StartingOwnedCards;
	
	// The card the photo booth photographs for the album thumbnails (BP_Card, the same one the showcase uses)
	UPROPERTY(Config, EditAnywhere, Category = "Album")
	TSoftClassPtr<ACardActor> PhotoBoothCardClass;
	
	// Size of each album thumbnail (63:88, like the card). Big enough for a 220 px slot on a high-DPI screen
	UPROPERTY(Config, EditAnywhere, Category = "Album")
	FIntPoint ThumbnailSize = FIntPoint(504, 704);
};