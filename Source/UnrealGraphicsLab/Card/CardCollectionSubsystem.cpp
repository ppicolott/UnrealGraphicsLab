#include "CardCollectionSubsystem.h"
#include "CardData.h"
#include "Engine/AssetManager.h"
#include "Algo/Sort.h"

static const FPrimaryAssetType CardDataType(TEXT("CardData"));

void UCardCollectionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	
	UAssetManager& AssetManager = UAssetManager::Get();
	
	// Only the IDs: nothing is loaded yet
	TArray<FPrimaryAssetId> CardIds;
	AssetManager.GetPrimaryAssetIdList(CardDataType, CardIds);
	
	LoadHandle = AssetManager.LoadPrimaryAssets(CardIds, {},
		FStreamableDelegate::CreateUObject(this, &UCardCollectionSubsystem::HandleCardsLoaded));
	
	// No handle means there was nothing to load (or no cards at all)
	if (!LoadHandle.IsValid())
	{
		HandleCardsLoaded();
	}
}

TArray<UCardData*> UCardCollectionSubsystem::GetAllCards() const
{
	return ObjectPtrDecay(AllCards);
}

void UCardCollectionSubsystem::HandleCardsLoaded()
{
	// The callback can run right away if the cards were already in memory
	if (bCardsLoaded)
	{
		return;
	}
	
	TArray<UObject*> LoadedObjects;
	UAssetManager::Get().GetPrimaryAssetObjectList(CardDataType, LoadedObjects);
	
	for (UObject* Object : LoadedObjects)
	{
		if (UCardData* Card = Cast<UCardData>(Object))
		{
			AllCards.Add(Card);
		}
	}
	
	Algo::Sort(AllCards, [](const TObjectPtr<UCardData>& A, const TObjectPtr<UCardData>& B)
	{
		if (A->CardNumber != B->CardNumber)
		{
			return A->CardNumber < B->CardNumber;
		}
		return A->GetFName().LexicalLess(B->GetFName());
	});
	
	bCardsLoaded = true;
	UE_LOG(LogTemp, Log, TEXT("Card collection: %d cards loaded"), AllCards.Num());
	OnCardsLoaded.Broadcast();
}