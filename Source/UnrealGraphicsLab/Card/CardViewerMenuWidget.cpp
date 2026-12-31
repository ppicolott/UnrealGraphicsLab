#include "CardViewerMenuWidget.h"
#include "Components/Button.h"

void UCardViewerMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	CollectionButton->OnClicked.AddDynamic(this, &UCardViewerMenuWidget::HandleCollectionClicked);
}

void UCardViewerMenuWidget::HandleCollectionClicked()
{
	OnCollectionClicked.Broadcast();
}