#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CardViewerMenuWidget.generated.h"

class UButton;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnViewerMenuAction);

// Small on-screen panel with one button per feature (only the album for now)
UCLASS(Abstract)
class UNREALGRAPHICSLAB_API UCardViewerMenuWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
	UPROPERTY(BlueprintAssignable, Category = "Viewer|Menu")
	FOnViewerMenuAction OnCollectionClicked;
	
protected:
	virtual void NativeOnInitialized() override;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> CollectionButton;
	
private:
	UFUNCTION()
	void HandleCollectionClicked();
};