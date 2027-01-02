#pragma once

#include "CoreMinimal.h"

class UCardData;

namespace CardThumbnailBaker
{
	// Photographs each card in the open level and saves the photo as the card's Thumbnail texture
	void Bake(const TArray<UCardData*>& Cards);
}