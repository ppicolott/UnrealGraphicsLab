#include "CardViewerPawn.h"
#include "CardActor.h"
#include "CardCollectionSubsystem.h"
#include "CardData.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "CardCollectionWidget.h"
#include "CardViewerMenuWidget.h"
#include "Blueprint/UserWidget.h"
#include "Engine/AssetManager.h"
#include "Engine/GameInstance.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"

ACardViewerPawn::ACardViewerPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	RootComponent = Camera;
	Camera->SetFieldOfView(40.0f); // narrow lens for less perspective distortion on the card
}

void ACardViewerPawn::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();
	
	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		PlayerController->SetShowMouseCursor(true);
		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PlayerController->SetInputMode(InputMode);
		ShowMenu(*PlayerController);
	}
}

void ACardViewerPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	
	if (!bLaidOut)
	{
		LayOutCards();
	}
	
	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		HandleKeys(*PlayerController);
		if (!IsCollectionOpen())
		{
			HandleDrag(*PlayerController);
			HandleGlare(*PlayerController);
		}
	}
	
	UpdateSlide(DeltaSeconds);
	UpdateZoom(DeltaSeconds);
}

void ACardViewerPawn::UpdateZoom(float DeltaSeconds)
{
	CurrentViewDistance = FMath::FInterpTo(CurrentViewDistance, TargetViewDistance, DeltaSeconds, ZoomSpeed);
	
	if (CurrentCard && SlideAlpha >= 1.0f)
	{
		CurrentCard->PlaceFacing(GetShowcaseCenter(), -Camera->GetForwardVector());
	}
}

UCardData* ACardViewerPawn::GetCardData(int32 Index) const
{
	const int32 Num = CardSet.Num();
	return Num > 0 ? CardSet[(Index % Num + Num) % Num].Get() : nullptr; // wrap around both ends
}

FVector ACardViewerPawn::GetShowcaseCenter() const
{
	return Camera->GetComponentLocation() + Camera->GetForwardVector() * CurrentViewDistance;
}

ACardActor* ACardViewerPawn::SpawnCard()
{
	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACardActor* Card = GetWorld()->SpawnActor<ACardActor>(CardClass, FTransform::Identity, Params);
	if (Card)
	{
		Card->SetActorHiddenInGame(true);
	}
	return Card;
}

void ACardViewerPawn::LayOutCards()
{
	const UCardCollectionSubsystem* Collection = GetGameInstance()->GetSubsystem<UCardCollectionSubsystem>();
	if (!CardClass || !Collection || !Collection->AreCardsLoaded())
	{
		return; // the card data is still loading: Tick tries again on the next frame
	}
	bLaidOut = true;
	
	TargetViewDistance = FMath::Clamp(ViewDistance, MinViewDistance, MaxViewDistance);
	CurrentViewDistance = TargetViewDistance;
	
	CardSet = TArray<TObjectPtr<UCardData>>(Collection->GetAllCards());
	CurrentCard = SpawnCard();
	OtherCard = SpawnCard();
	if (!CurrentCard || CardSet.IsEmpty())
	{
		return;
	}
	
	CurrentCard->SetCardData(GetCardData(CurrentIndex));
	CurrentCard->PlaceFacing(GetShowcaseCenter(), -Camera->GetForwardVector());
	CurrentCard->SetActorHiddenInGame(false);
	PreloadNeighbors();
}

void ACardViewerPawn::PreloadNeighbors()
{
	TArray<FSoftObjectPath> Paths;
	for (const int32 Offset : { -1, 1 })
	{
		const UCardData* Neighbor = GetCardData(CurrentIndex + Offset);
		if (Neighbor && !Neighbor->CardMaterial.IsNull())
		{
			Paths.AddUnique(Neighbor->CardMaterial.ToSoftObjectPath());
		}
	}
	
	// Ask for the new neighbors before letting go of the old ones, so art they share stays in memory
	const TSharedPtr<FStreamableHandle> OldHandle = NeighborsHandle;
	NeighborsHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths);
	if (OldHandle)
	{
		OldHandle->CancelHandle();
	}
}

void ACardViewerPawn::ShowCard(int32 Index, int32 Direction)
{
	if (CardSet.Num() < 2 || !CurrentCard || !OtherCard)
	{
		return;
	}
	
	FinishSlide();
	
	// The card on screen becomes the one that leaves, and the hidden one comes in with the new data
	Swap(CurrentCard, OtherCard);
	CurrentIndex = (Index % CardSet.Num() + CardSet.Num()) % CardSet.Num(); // wrap around both ends
	SlideDirection = Direction;
	SlideAlpha = 0.0f;
	bDragging = false;
	
	CurrentCard->SetCardData(GetCardData(CurrentIndex));
	CurrentCard->ResetUserRotation();
	CurrentCard->SetActorHiddenInGame(false);
	
	PreloadNeighbors();
	UpdateSlide(0.0f);
}

void ACardViewerPawn::UpdateSlide(float DeltaSeconds)
{
	if (SlideAlpha >= 1.0f)
	{
		return;
	}
	
	SlideAlpha = FMath::Min(1.0f, SlideAlpha + DeltaSeconds / SlideTime);
	const float Eased = FMath::InterpEaseInOut(0.0f, 1.0f, SlideAlpha, 2.0f);
	
	const FVector Center = GetShowcaseCenter();
	const FVector Slide = Camera->GetRightVector() * (-SlideDirection * SlideDistance);
	const FVector ToViewer = -Camera->GetForwardVector();
	
	CurrentCard->PlaceFacing(Center + Slide * (Eased - 1.0f), ToViewer);
	OtherCard->PlaceFacing(Center + Slide * Eased, ToViewer);
	
	if (SlideAlpha >= 1.0f)
	{
		FinishSlide();
	}
}

void ACardViewerPawn::FinishSlide()
{
	CurrentCard->PlaceFacing(GetShowcaseCenter(), -Camera->GetForwardVector());
	
	OtherCard->SetActorHiddenInGame(true);
	OtherCard->ResetUserRotation();
	
	SlideAlpha = 1.0f;
}

void ACardViewerPawn::HandleKeys(APlayerController& PlayerController)
{
	auto Pressed = [&PlayerController](const FKey& Key) { return PlayerController.WasInputKeyJustPressed(Key); };
	
	if (Pressed(EKeys::C))
	{
		ToggleCollection(PlayerController);
	}
	
	// While the album is open, the viewer keys do nothing
	if (IsCollectionOpen())
	{
		return;
	}
	
	if (Pressed(EKeys::Right) || Pressed(EKeys::D))
	{
		ShowCard(CurrentIndex + 1, 1);
	}
	else if (Pressed(EKeys::Left) || Pressed(EKeys::A))
	{
		ShowCard(CurrentIndex - 1, -1);
	}
	
	if (Pressed(EKeys::MouseScrollUp))
	{
		TargetViewDistance = FMath::Max(TargetViewDistance - ZoomStep, MinViewDistance);
	}
	else if (Pressed(EKeys::MouseScrollDown))
	{
		TargetViewDistance = FMath::Min(TargetViewDistance + ZoomStep, MaxViewDistance);
	}
	
	if (Pressed(EKeys::R) && CurrentCard)
	{
		CurrentCard->ResetUserRotation();
	}
}

void ACardViewerPawn::HandleDrag(APlayerController& PlayerController)
{
	float MouseX, MouseY;
	const bool bHasMouse = PlayerController.GetMousePosition(MouseX, MouseY);
	
	const FVector2D MousePosition(MouseX, MouseY);
	
	if (!bHasMouse || SlideAlpha < 1.0f || !PlayerController.IsInputKeyDown(EKeys::LeftMouseButton))
	{
		bDragging = false;
		return;
	}
	
	if (bDragging && CurrentCard)
	{
		const FVector2D Delta = MousePosition - LastMousePosition;
		CurrentCard->AddUserRotation(-Delta.X * DragSpeed, -Delta.Y * DragSpeed);
	}
	
	bDragging = true;
	LastMousePosition = MousePosition;
}

void ACardViewerPawn::HandleGlare(APlayerController& PlayerController)
{
	if (!CurrentCard || !OtherCard)
	{
		return;
	}
	
	FVector RayOrigin, RayDirection;
	const bool bHasRay = SlideAlpha >= 1.0f && PlayerController.DeprojectMousePositionToWorld(RayOrigin, RayDirection);
	
	FVector2D UV = FVector2D::ZeroVector;
	const bool bHovering = bHasRay && CurrentCard->TraceCardUV(RayOrigin, RayDirection, UV);
	CurrentCard->SetGlare(UV, bHovering);
	OtherCard->SetGlare(FVector2D::ZeroVector, false);
}

void ACardViewerPawn::ShowMenu(APlayerController& PlayerController)
{
	if (MenuWidget || !MenuWidgetClass)
	{
		return;
	}
	MenuWidget = CreateWidget<UCardViewerMenuWidget>(&PlayerController, MenuWidgetClass);
	MenuWidget->OnCollectionClicked.AddDynamic(this, &ACardViewerPawn::HandleCollectionClicked);
	MenuWidget->AddToViewport(10); // above the album, so its button also closes it
}

void ACardViewerPawn::HandleCollectionClicked()
{
	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		ToggleCollection(*PlayerController);
	}
}

void ACardViewerPawn::ToggleCollection(APlayerController& PlayerController)
{
	if (!CollectionWidget)
	{
		if (!CollectionWidgetClass)
		{
			return;
		}
		// Created once, then reused every time the album opens
		CollectionWidget = CreateWidget<UCardCollectionWidget>(&PlayerController, CollectionWidgetClass);
	}
	
	if (CollectionWidget->IsInViewport())
	{
		CollectionWidget->RemoveFromParent();
	}
	else
	{
		CollectionWidget->AddToViewport(0);
	}
}

bool ACardViewerPawn::IsCollectionOpen() const
{
	return CollectionWidget && CollectionWidget->IsInViewport();
}