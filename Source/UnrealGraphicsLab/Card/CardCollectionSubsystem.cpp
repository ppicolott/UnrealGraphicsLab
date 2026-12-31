#include "CardCollectionSubsystem.h"
#include "CardCollectionSettings.h"
#include "CardData.h"
#include "CardPhotoBooth.h"
#include "Engine/World.h"
#include "Engine/AssetManager.h"
#include "Algo/Sort.h"

static const FPrimaryAssetType CardDataType(TEXT("CardData"));

void UCardCollectionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	
	for (const FPrimaryAssetId& CardId : GetDefault<UCardCollectionSettings>()->StartingOwnedCards)
	{
		if (CardId.IsValid())
		{
			++OwnedCounts.FindOrAdd(CardId);
		}
	}
	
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

int32 UCardCollectionSubsystem::GetOwnedCount(const UCardData* Card) const
{
	if (!Card)
	{
		return 0;
	}
	const int32* Count = OwnedCounts.Find(Card->GetPrimaryAssetId());
	return Count ? *Count : 0;
}

bool UCardCollectionSubsystem::IsOwned(const UCardData* Card) const
{
	return GetOwnedCount(Card) > 0;
}

void UCardCollectionSubsystem::AddCard(const UCardData* Card, int32 Count)
{
	if (!Card || Count <= 0)
	{
		return;
	}
	OwnedCounts.FindOrAdd(Card->GetPrimaryAssetId()) += Count;
}

ACardPhotoBooth* UCardCollectionSubsystem::GetPhotoBooth()
{
	if (PhotoBooth.IsValid())
	{
		return PhotoBooth.Get();
	}
	
	UWorld* World = GetGameInstance()->GetWorld();
	if (!World)
	{
		return nullptr;
	}
	
	// Far below the level, out of the player's sight (its cards are also visible to scene captures only)
	static const FVector BoothLocation(0.0, 0.0, -50000.0);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	PhotoBooth = World->SpawnActor<ACardPhotoBooth>(BoothLocation, FRotator::ZeroRotator, Params);
	return PhotoBooth.Get();
}
