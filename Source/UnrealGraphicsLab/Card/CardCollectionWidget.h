#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CardCollectionWidget.generated.h"

class UTileView;

// The collection album: a grid with every card of the set
UCLASS(Abstract)
class UNREALGRAPHICSLAB_API UCardCollectionWidget : public UUserWidget
{
	GENERATED_BODY()
	
protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTileView> CardTileView;
	
	// Landscape (PC, tablet lying down): no thumbnail gets wider than this, a wider screen gets more columns
	UPROPERTY(EditAnywhere, Category = "Album|Grid", meta = (ClampMin = 60))
	float MaxEntryWidth = 220.0f;
	
	// Portrait (phone standing up): a fixed number of big columns. MaxEntryWidth alone can't tell a phone from a
	// PC, because the DPI scale gives a portrait phone about the same width in UI units as a 1080p monitor
	UPROPERTY(EditAnywhere, Category = "Album|Grid", meta = (ClampMin = 1))
	int32 PortraitColumns = 3;
	
	// Width kept free for the TileView's scrollbar, so the last column doesn't wrap
	UPROPERTY(EditAnywhere, Category = "Album|Grid", meta = (ClampMin = 0))
	float ScrollbarReserve = 24.0f;
	
private:
	// Columns and entry size from the TileView's current size (height follows the card's 63:88 proportion)
	void UpdateEntrySize(const FVector2D& ListSize);
	
	FVector2D LastListSize = FVector2D::ZeroVector;
	
	// UFUNCTION so it can be bound to the dynamic delegate
	UFUNCTION()
	void RefreshCards();
};