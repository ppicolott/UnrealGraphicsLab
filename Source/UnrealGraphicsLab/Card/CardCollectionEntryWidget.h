#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "CardCollectionEntryWidget.generated.h"

class ACardPhotoBooth;
class UCardData;
class UImage;
class UTextBlock;
class UTexture;
class UWidget;

// One slot of the collection grid: the card's photo (from ACardPhotoBooth) if owned, an empty slot otherwise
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
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	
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
	
	// How much the live card leans toward the mouse (1 = the booth's full live tilt)
	UPROPERTY(EditAnywhere, Category = "Album|Hover", meta = (ClampMin = 0, ClampMax = 1))
	float HoverTilt = 1.0f;
	
	UPROPERTY(EditAnywhere, Category = "Album|Hover", meta = (ClampMin = 1))
	float HoverScale = 1.04f;
	
	UPROPERTY(EditAnywhere, Category = "Album|Hover", meta = (ClampMin = 0))
	float HoverSpeed = 10.0f;

private:
	void ResetHover();
	void ShowTexture(UTexture* Texture);
	ACardPhotoBooth* GetPhotoBooth() const;
	
	// The card this entry shows right now (entries are recycled, so this changes)
	UPROPERTY(Transient)
	TObjectPtr<UCardData> Card;
	
	// Its cached photo, shown whenever this entry isn't the live one
	UPROPERTY(Transient)
	TObjectPtr<UTexture> Thumbnail;
	
	bool bLive = false;
	
	bool bHovered = false;
	bool bMouseMoved = false;
	float HoverAmount = 0.0f;
	FVector2D MouseUV = FVector2D(0.5, 0.5);
};
