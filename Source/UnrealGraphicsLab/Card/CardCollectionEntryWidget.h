#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "CardCollectionEntryWidget.generated.h"

class UImage;
class UTextBlock;
class UWidget;

// One slot of the collection grid: the card art if owned, an empty slot otherwise
UCLASS(Abstract)
class UNREALGRAPHICSLAB_API UCardCollectionEntryWidget : public UUserWidget, public IUserObjectListEntry
{
	GENERATED_BODY()
	
protected:
	// Called every time the TileView (re)uses this widget for a card
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> ArtImage;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> EmptySlot;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> NumberText;
};