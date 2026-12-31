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