#include "CardCollectionEntryWidget.h"
#include "CardCollectionSubsystem.h"
#include "CardData.h"
#include "CardPhotoBooth.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/TextureRenderTarget2D.h"

namespace
{
	// The photo is 63:88 like the card; this only sets the proportion the Scale Box keeps
	const FVector2D CardBrushSize(630.0, 880.0);
	
	// M_Card is drawn on a square mesh: the card sits in the middle and the Opacity Mask cuts away the sides.
	// The glare is placed in that square's UV, so a position across the visible card is squeezed toward the center
	constexpr double CardAspect = 63.0 / 88.0;
	
	FVector2D SlotToMaterialUV(const FVector2D& SlotUV)
	{
		return FVector2D(0.5 + (SlotUV.X - 0.5) * CardAspect, SlotUV.Y);
	}
}

ACardPhotoBooth* UCardCollectionEntryWidget::GetPhotoBooth() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	UCardCollectionSubsystem* Collection = GameInstance ? GameInstance->GetSubsystem<UCardCollectionSubsystem>() : nullptr;
	return Collection ? Collection->GetPhotoBooth() : nullptr;
}

void UCardCollectionEntryWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);
	
	// Recycled while live (scrolled away mid-hover): hand the live card back first
	ResetHover();
	
	Card = Cast<UCardData>(ListItemObject);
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
	const int32 OwnedCount = Collection ? Collection->GetOwnedCount(Card) : 0;
	
	ACardPhotoBooth* Booth = OwnedCount > 0 ? GetPhotoBooth() : nullptr;
	Thumbnail = Booth ? Booth->GetThumbnail(Card) : nullptr;
	const bool bOwned = Thumbnail != nullptr;
	
	if (bOwned)
	{
		ShowTexture(Thumbnail);
		CountText->SetText(FText::Format(INVTEXT("x{0}"), FText::AsNumber(OwnedCount)));
	}
	
	// Set every state every time: entries are recycled
	const ESlateVisibility Shown = ESlateVisibility::SelfHitTestInvisible;
	// Visible (hit-testable) so the mouse finds the card and the hover events reach this widget
	ArtImage->SetVisibility(bOwned ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	CountBadge->SetVisibility(bOwned ? Shown : ESlateVisibility::Collapsed);
	EmptySlot->SetVisibility(bOwned ? ESlateVisibility::Collapsed : Shown);
	NumberText->SetVisibility(bOwned ? ESlateVisibility::Collapsed : Shown);
}

void UCardCollectionEntryWidget::NativeDestruct()
{
	ResetHover(); // the album closed while this card was live
	Super::NativeDestruct();
}

void UCardCollectionEntryWidget::ShowTexture(UTexture* Texture)
{
	ArtImage->SetBrushResourceObject(Texture);
	ArtImage->SetDesiredSizeOverride(CardBrushSize);
}

void UCardCollectionEntryWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	
	ACardPhotoBooth* Booth = bLive ? GetPhotoBooth() : nullptr;
	
	// Another card took the live card (the mouse moved on before this one finished easing back)
	if (bLive && (!Booth || !Booth->IsLiveOwner(this)))
	{
		bLive = false;
		ShowTexture(Thumbnail);
		Booth = nullptr;
	}
	
	const float Target = bHovered ? 1.0f : 0.0f;
	const bool bAnimating = !FMath::IsNearlyEqual(HoverAmount, Target, 0.001f);
	if (!bAnimating && !bMouseMoved && !bLive)
	{
		return; // nothing changed: skip the transform update
	}
	bMouseMoved = false;
	HoverAmount = bAnimating ? FMath::FInterpTo(HoverAmount, Target, InDeltaTime, HoverSpeed) : Target;
	
	SetRenderScale(FVector2D(FMath::Lerp(1.0f, HoverScale, HoverAmount)));
	
	if (Booth)
	{
		// Mouse offset from the center leans the card; the booth photographs it every frame while live
		const FVector2D Lean = (MouseUV - FVector2D(0.5, 0.5)) * 2.0 * HoverTilt * HoverAmount;
		Booth->UpdateLive(this, Lean, SlotToMaterialUV(MouseUV), bHovered);
		
		// Fully eased back: the flat cached photo looks the same, so stop photographing
		if (!bHovered && HoverAmount <= 0.0f)
		{
			Booth->EndLive(this);
			bLive = false;
			ShowTexture(Thumbnail);
		}
	}
}

void UCardCollectionEntryWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	bHovered = true;
	
	if (!Card || !Thumbnail)
	{
		return; // empty slot: no live card
	}
	
	if (ACardPhotoBooth* Booth = GetPhotoBooth())
	{
		if (UTexture* LiveTarget = Booth->BeginLive(Card, this))
		{
			bLive = true;
			ShowTexture(LiveTarget);
		}
	}
}

void UCardCollectionEntryWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	bHovered = false; // the live card eases back in NativeTick before it's handed back
}

FReply UCardCollectionEntryWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const FVector2D Size = InGeometry.GetLocalSize();
	if (Size.X > 0.0 && Size.Y > 0.0)
	{
		const FVector2D Local = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
		MouseUV = (Local / Size).ClampAxes(0.0, 1.0);
		bMouseMoved = true;
	}
	return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
}

void UCardCollectionEntryWidget::ResetHover()
{
	if (bLive)
	{
		if (ACardPhotoBooth* Booth = GetPhotoBooth())
		{
			Booth->EndLive(this);
		}
		bLive = false;
		ShowTexture(Thumbnail);
	}
	
	bHovered = false;
	bMouseMoved = false;
	HoverAmount = 0.0f;
	MouseUV = FVector2D(0.5, 0.5);
	SetRenderScale(FVector2D::UnitVector);
}
