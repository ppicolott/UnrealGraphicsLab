#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Engine/StreamableManager.h"
#include "CardCollectionSubsystem.generated.h"

class ACardPhotoBooth;
class UCardData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCardsLoaded);

UCLASS()
class UNREALGRAPHICSLAB_API UCardCollectionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	
	// Every card in the set, sorted by CardNumber (empty until OnCardsLoaded fires)
	UFUNCTION(BlueprintPure, Category = "Card|Collection")
	TArray<UCardData*> GetAllCards() const;
	
	UFUNCTION(BlueprintPure, Category = "Card|Collection")
	bool AreCardsLoaded() const { return bCardsLoaded; }
	
	UPROPERTY(BlueprintAssignable, Category = "Card|Collection")
	FOnCardsLoaded OnCardsLoaded;
	
	UFUNCTION(BlueprintPure, Category = "Card|Collection")
	bool IsOwned(const UCardData* Card) const;
	
	UFUNCTION(BlueprintPure, Category = "Card|Collection")
	int32 GetOwnedCount(const UCardData* Card) const;
	
	UFUNCTION(BlueprintCallable, Category = "Card|Collection")
	void AddCard(const UCardData* Card, int32 Count = 1);
	
	// The booth that photographs cards for the album, spawned in the current world the first time it's needed
	ACardPhotoBooth* GetPhotoBooth();
	
private:
	void HandleCardsLoaded();
	
	UPROPERTY()
	TArray<TObjectPtr<UCardData>> AllCards;
	
	TSharedPtr<FStreamableHandle> LoadHandle;
	bool bCardsLoaded = false;
	
	// How many copies of each card the player has (duplicates count)
	TMap<FPrimaryAssetId, int32> OwnedCounts;
	
	// Weak: the booth belongs to its level and goes away with it (a new one is spawned in the next level)
	TWeakObjectPtr<ACardPhotoBooth> PhotoBooth;
};