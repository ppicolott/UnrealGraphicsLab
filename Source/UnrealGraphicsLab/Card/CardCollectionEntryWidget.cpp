#include "CardCollectionEntryWidget.h"
#include "CardCollectionSubsystem.h"
#include "CardData.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Materials/MaterialInterface.h"
#include "Engine/Texture2D.h"

void UCardCollectionEntryWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);
	
	const UCardData* Card = Cast<UCardData>(ListItemObject);
	if (!Card)
	{
		return;
	}
	
	// "001", "002"... like a real set
	FNumberFormattingOptions NumberFormat;
	NumberFormat.MinimumIntegralDigits = 3;
	NumberFormat.UseGrouping = false;
	NumberText->SetText(FText::AsNumber(Card->CardNumber, &NumberFormat));
	
	const UGameInstance* GameInstance = GetGameInstance();
	const UCardCollectionSubsystem* Collection = GameInstance ? GameInstance->GetSubsystem<UCardCollectionSubsystem>() : nullptr;
	const bool bOwned = Collection && Collection->IsOwned(Card);
	
	// Thumbnail = the Foreground texture of the card's material instance
	UTexture* Art = nullptr;
	if (bOwned && Card->CardMaterial)
	{
		Card->CardMaterial->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("Foreground")), Art);
	}
	ArtImage->SetBrushFromTexture(Cast<UTexture2D>(Art), /*bMatchSize*/true);
	
	// Set both states every time: entries are recycled
	ArtImage->SetVisibility(bOwned ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	EmptySlot->SetVisibility(bOwned ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
}