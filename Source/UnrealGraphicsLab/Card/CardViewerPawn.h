#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "CardViewerPawn.generated.h"

class ACardActor;
class APlayerController;
class UCameraComponent;
class UCardCollectionWidget;
class UCardData;
class UCardViewerMenuWidget;
struct FStreamableHandle;

// Drag with the left mouse button to spin it, R to reset, Right/Left (or D/A) for the next/previous card, mouse wheel to zoom.
UCLASS()
class UNREALGRAPHICSLAB_API ACardViewerPawn : public APawn
{
	GENERATED_BODY()
	
public:
	ACardViewerPawn();
	virtual void Tick(float DeltaSeconds) override;
	
protected:
	virtual void NotifyControllerChanged() override;
	
	UPROPERTY(VisibleAnywhere, Category = "Viewer")
	TObjectPtr<UCameraComponent> Camera;
	
	// The card actor to spawn (BP_Card). Two of them show the whole set, no matter how many cards it has
	UPROPERTY(EditAnywhere, Category = "Viewer")
	TSubclassOf<ACardActor> CardClass;
	
	UPROPERTY(EditAnywhere, Category = "Viewer|Zoom", meta = (ClampMin = 0, Units = "Centimeters"))
	float ViewDistance = 450.0f;
	
	UPROPERTY(EditAnywhere, Category = "Viewer|Zoom", meta = (ClampMin = 0, Units = "Centimeters"))
	float MinViewDistance = 200.0f;
	
	UPROPERTY(EditAnywhere, Category = "Viewer|Zoom", meta = (ClampMin = 0, Units = "Centimeters"))
	float MaxViewDistance = 900.0f;
	
	UPROPERTY(EditAnywhere, Category = "Viewer|Zoom", meta = (ClampMin = 0, Units = "Centimeters"))
	float ZoomStep = 50.0f;
	
	UPROPERTY(EditAnywhere, Category = "Viewer|Zoom", meta = (ClampMin = 0))
	float ZoomSpeed = 10.0f;
	
	UPROPERTY(EditAnywhere, Category = "Viewer", meta = (ClampMin = 0, Units = "Centimeters"))
	float SlideDistance = 160.0f;
	
	UPROPERTY(EditAnywhere, Category = "Viewer", meta = (ClampMin = 0.01, Units = "Seconds"))
	float SlideTime = 0.35f;
	
	UPROPERTY(EditAnywhere, Category = "Viewer", meta = (ClampMin = 0))
	float DragSpeed = 0.4f;
	
	UPROPERTY(EditAnywhere, Category = "Viewer|UI")
	TSubclassOf<UCardViewerMenuWidget> MenuWidgetClass;
	
	UPROPERTY(EditAnywhere, Category = "Viewer|UI")
	TSubclassOf<UCardCollectionWidget> CollectionWidgetClass;
	
private:
	ACardActor* SpawnCard();
	UCardData* GetCardData(int32 Index) const;
	FVector GetShowcaseCenter() const;
	
	void LayOutCards();
	void PreloadNeighbors();
	void ShowCard(int32 Index, int32 Direction);
	void UpdateSlide(float DeltaSeconds);
	void FinishSlide();
	void HandleKeys(APlayerController& PlayerController);
	void HandleDrag(APlayerController& PlayerController);
	void UpdateZoom(float DeltaSeconds);
	
	bool bLaidOut = false;
	
	float TargetViewDistance = 0.0f;
	float CurrentViewDistance = 0.0f;
	int32 CurrentIndex = 0;
	
	// Every card of the set, in album order
	UPROPERTY(Transient)
	TArray<TObjectPtr<UCardData>> CardSet;
	
	UPROPERTY(Transient)
	TObjectPtr<ACardActor> CurrentCard;
	
	// Slides out while the current card slides in, and stays hidden the rest of the time
	UPROPERTY(Transient)
	TObjectPtr<ACardActor> OtherCard;
	
	// Keeps the art of the next and previous cards in memory, so changing cards doesn't wait for the disk
	TSharedPtr<FStreamableHandle> NeighborsHandle;
	
	float SlideAlpha = 1.0f;
	int32 SlideDirection = 1;
	
	bool bDragging = false;
	FVector2D LastMousePosition = FVector2D::ZeroVector;
	
	void HandleGlare(APlayerController& PlayerController);
	
	void ShowMenu(APlayerController& PlayerController);
	void ToggleCollection(APlayerController& PlayerController);
	bool IsCollectionOpen() const;
	
	UFUNCTION()
	void HandleCollectionClicked();
	
	UPROPERTY()
	TObjectPtr<UCardViewerMenuWidget> MenuWidget;
	
	UPROPERTY()
	TObjectPtr<UCardCollectionWidget> CollectionWidget;
};