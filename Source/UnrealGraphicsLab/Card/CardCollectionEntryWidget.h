#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "CardCollectionEntryWidget.generated.h"

class UCardData;
class UImage;
class UTextBlock;
class UWidget;
struct FStreamableHandle;

// One slot of the collection grid: the card's baked thumbnail if owned, an empty slot otherwise.
// The thumbnail is loaded when the slot shows the card and let go when the slot moves on to another one
UCLASS(Abstract)
class UNREALGRAPHICSLAB_API UCardCollectionEntryWidget : public UUserWidget, public IUserObjectListEntry
{
        GENERATED_BODY()
        
protected:
        // Called every time the TileView (re)uses this widget for a card
        virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;
        
        virtual void NativeDestruct() override;
        virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
        virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
        virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;
        
        UPROPERTY(meta = (BindWidget))
        TObjectPtr<UImage> ArtImage;
        
        UPROPERTY(meta = (BindWidget))
        TObjectPtr<UWidget> EmptySlot;
        
        UPROPERTY(meta = (BindWidget))
        TObjectPtr<UTextBlock> NumberText;
        
        // "x2" badge, shown only on owned cards
        UPROPERTY(meta = (BindWidget))
        TObjectPtr<UWidget> CountBadge;
        
        UPROPERTY(meta = (BindWidget))
        TObjectPtr<UTextBlock> CountText;
        
        UPROPERTY(EditAnywhere, Category = "Album|Hover", meta = (ClampMin = 1))
        float HoverScale = 1.04f;
        
        UPROPERTY(EditAnywhere, Category = "Album|Hover", meta = (ClampMin = 0))
        float HoverSpeed = 10.0f;
        
private:
        void LoadThumbnail();
        void HandleThumbnailLoaded();
        void ReleaseThumbnail();
        
        // Shows the card's picture, or the empty slot with its number
        void ShowArt(bool bShow);
        void ResetHover();
        
        // The card this entry shows right now (entries are recycled, so this changes)
        UPROPERTY(Transient)
        TObjectPtr<UCardData> Card;
        
        // Keeps the thumbnail in memory while this entry shows it
        TSharedPtr<FStreamableHandle> ThumbnailHandle;
        
        bool bHovered = false;
        float HoverAmount = 0.0f;
};