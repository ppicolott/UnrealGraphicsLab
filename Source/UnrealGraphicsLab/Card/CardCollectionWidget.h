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
	
	// No thumbnail gets wider than this: a wider screen gets more columns instead (PC 5-6, phone 3)
	UPROPERTY(EditAnywhere, Category = "Album|Grid", meta = (ClampMin = 60))
	float MaxEntryWidth = 220.0f;
	
	// Width kept free for the TileView's scrollbar, so the last column doesn't wrap
	UPROPERTY(EditAnywhere, Category = "Album|Grid", meta = (ClampMin = 0))
	float ScrollbarReserve = 16.0f;
	
private:
	// Columns and entry size from the TileView's current width (height follows the card's 63:88 proportion)
	void UpdateEntrySize(float ListWidth);
	
	float LastListWidth = 0.0f;
	
	// UFUNCTION so it can be bound to the dynamic delegate
	UFUNCTION()
	void RefreshCards();
};