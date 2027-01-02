#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "CardCollectionSettings.generated.h"

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Card Collection"))
class UNREALGRAPHICSLAB_API UCardCollectionSettings : public UDeveloperSettings
{
	GENERATED_BODY()
	
public:
	// Cards the player owns when the game starts (until boosters and saving/loading exist)
	UPROPERTY(Config, EditAnywhere, Category = "Collection", meta = (AllowedTypes = "CardData"))
	TArray<FPrimaryAssetId> StartingOwnedCards;
};
