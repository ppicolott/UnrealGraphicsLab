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
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTileView> CardTileView;
	
private:
	// UFUNCTION so it can be bound to the dynamic delegate
	UFUNCTION()
	void RefreshCards();
};