#include "CardCollectionWidget.h"
#include "CardCollectionSubsystem.h"
#include "Components/TileView.h"
#include "CardData.h"

void UCardCollectionWidget::NativeConstruct()
{
	Super::NativeConstruct();
	
	UCardCollectionSubsystem* Collection = GetGameInstance()->GetSubsystem<UCardCollectionSubsystem>();
	
	if (!Collection)
	{
		return;
	}
	
	if (Collection->AreCardsLoaded())
	{
		RefreshCards();
	}
	else
	{
		// Cards still loading: fill the grid when they arrive
		Collection->OnCardsLoaded.AddDynamic(this, &UCardCollectionWidget::RefreshCards);
	}
}

void UCardCollectionWidget::NativeDestruct()
{
	if (UCardCollectionSubsystem* Collection = GetGameInstance()->GetSubsystem<UCardCollectionSubsystem>())
	{
		Collection->OnCardsLoaded.RemoveDynamic(this, &UCardCollectionWidget::RefreshCards);
	}
	Super::NativeDestruct();
}

void UCardCollectionWidget::RefreshCards()
{
	const UCardCollectionSubsystem* Collection = GetGameInstance()->GetSubsystem<UCardCollectionSubsystem>();
	CardTileView->SetListItems(Collection->GetAllCards());
}

void UCardCollectionWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	
	// Only recompute when the size changes (window resized, phone rotated)
	const FVector2D ListSize = CardTileView->GetCachedGeometry().GetLocalSize();
	if (ListSize.X > 0.0 && !ListSize.Equals(LastListSize, 0.5))
	{
		LastListSize = ListSize;
		UpdateEntrySize(ListSize);
	}
}

void UCardCollectionWidget::UpdateEntrySize(const FVector2D& ListSize)
{
	static constexpr float CardAspect = 88.0f / 63.0f; // height / width of a trading card
	
	const float Usable = FMath::Max(static_cast<float>(ListSize.X) - ScrollbarReserve, 1.0f);
	const bool bPortrait = ListSize.Y > ListSize.X;
	const int32 Columns = bPortrait ? PortraitColumns : FMath::Max(1, FMath::CeilToInt(Usable / MaxEntryWidth));
	const float EntryWidth = FMath::FloorToFloat(Usable / Columns);
	
	CardTileView->SetEntryWidth(EntryWidth);
	
	// Changing the entry size doesn't update the scrollbar by itself
	CardTileView->RequestRefresh();
	
	CardTileView->SetEntryHeight(FMath::FloorToFloat(EntryWidth * CardAspect));
}
