#include "CardCollectionEntryWidget.h"
#include "CardCollectionSubsystem.h"
#include "CardData.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/Texture2D.h"

namespace
{
        // 63:88 like the card; this only sets the proportion the Scale Box keeps
        const FVector2D CardBrushSize(630.0, 880.0);
}

void UCardCollectionEntryWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
        IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);
        
        // Entries are recycled: let go of the previous card first
        ResetHover();
        ReleaseThumbnail();
        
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
        
        CountText->SetText(FText::Format(INVTEXT("x{0}"), FText::AsNumber(OwnedCount)));
        CountBadge->SetVisibility(OwnedCount > 0 ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
        
        if (OwnedCount > 0)
        {
                LoadThumbnail();
        }
}

void UCardCollectionEntryWidget::LoadThumbnail()
{
        if (Card->Thumbnail.IsNull())
        {
                return; // not baked yet: the slot keeps showing the number
        }
        
        // Doesn't block the game: HandleThumbnailLoaded runs when the texture is ready
        ThumbnailHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(
                Card->Thumbnail.ToSoftObjectPath(),
                FStreamableDelegate::CreateUObject(this, &UCardCollectionEntryWidget::HandleThumbnailLoaded));
}

void UCardCollectionEntryWidget::HandleThumbnailLoaded()
{
        UTexture2D* Texture = Card ? Card->Thumbnail.Get() : nullptr;
        if (!Texture)
        {
                return;
        }
        
        ArtImage->SetBrushResourceObject(Texture);
        ArtImage->SetDesiredSizeOverride(CardBrushSize);
        ShowArt(true);
}

void UCardCollectionEntryWidget::ReleaseThumbnail()
{
        if (ThumbnailHandle)
        {
                // Also cancels a load still on its way, so a late texture never lands on the wrong card
                ThumbnailHandle->CancelHandle();
                ThumbnailHandle.Reset();
        }
        
        // The brush holds the texture too. With both gone, the garbage collector can free it
        ArtImage->SetBrushResourceObject(nullptr);
        ShowArt(false);
}

void UCardCollectionEntryWidget::ShowArt(bool bShow)
{
        // Visible (hit-testable) so the mouse finds the card and the hover events reach this widget
        ArtImage->SetVisibility(bShow ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
        
        const ESlateVisibility EmptyVisibility = bShow ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible;
        EmptySlot->SetVisibility(EmptyVisibility);
        NumberText->SetVisibility(EmptyVisibility);
}

void UCardCollectionEntryWidget::NativeDestruct()
{
        ResetHover();
        ReleaseThumbnail(); // the album closed
        Super::NativeDestruct();
}

void UCardCollectionEntryWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
        Super::NativeTick(MyGeometry, InDeltaTime);
        
        const float Target = bHovered ? 1.0f : 0.0f;
        if (HoverAmount == Target)
        {
                return; // nothing to animate
        }
        
        HoverAmount = FMath::FInterpTo(HoverAmount, Target, InDeltaTime, HoverSpeed);
        SetRenderScale(FVector2D(FMath::Lerp(1.0f, HoverScale, HoverAmount)));
}

void UCardCollectionEntryWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
        Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
        bHovered = true;
}

void UCardCollectionEntryWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
        Super::NativeOnMouseLeave(InMouseEvent);
        bHovered = false; // NativeTick eases the scale back
}

void UCardCollectionEntryWidget::ResetHover()
{
        bHovered = false;
        HoverAmount = 0.0f;
        SetRenderScale(FVector2D::UnitVector);
}