#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Engine/StreamableManager.h"
#include "CardCollectionSubsystem.generated.h"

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
	
private:
	void HandleCardsLoaded();
	
	UPROPERTY()
	TArray<TObjectPtr<UCardData>> AllCards;
	
	TSharedPtr<FStreamableHandle> LoadHandle;
	bool bCardsLoaded = false;
};