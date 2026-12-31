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
	
	// Only recompute when the width changes (window resized, phone rotated)
	const float ListWidth = CardTileView->GetCachedGeometry().GetLocalSize().X;
	if (ListWidth > 0.0f && !FMath::IsNearlyEqual(ListWidth, LastListWidth))
	{
		LastListWidth = ListWidth;
		UpdateEntrySize(ListWidth);
	}
}

void UCardCollectionWidget::UpdateEntrySize(float ListWidth)
{
	static constexpr float CardAspect = 88.0f / 63.0f; // height / width of a trading card
	
	const float Usable = FMath::Max(ListWidth - ScrollbarReserve, 1.0f);
	const int32 Columns = FMath::Max(1, FMath::CeilToInt(Usable / MaxEntryWidth));
	const float EntryWidth = FMath::FloorToFloat(Usable / Columns);
	
	CardTileView->SetEntryWidth(EntryWidth);
	CardTileView->SetEntryHeight(FMath::FloorToFloat(EntryWidth * CardAspect));
}
