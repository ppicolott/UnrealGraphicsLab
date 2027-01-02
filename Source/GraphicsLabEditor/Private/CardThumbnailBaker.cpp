#include "CardThumbnailBaker.h"
#include "AssetCompilingManager.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Card/CardData.h"
#include "Card/CardPhotoBooth.h"
#include "ContentStreaming.h"
#include "Editor.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "FileHelpers.h"
#include "TextureResource.h"

DEFINE_LOG_CATEGORY_STATIC(LogCardBaker, Log, All);

namespace
{
        const FString ThumbnailFolder = TEXT("/Game/GraphicsLab/Card/Textures/Thumbnails/");
        
        // The photo copies this level's lights and exposure, so every bake has to happen in it
        const FString ShowcaseLevel = TEXT("L_Card_Showcase");
        
        // An existing texture is updated in place
        UTexture2D* FindOrCreateTexture(const UCardData* Card)
        {
                const FString Name = TEXT("T_Thumb_") + Card->GetName().Replace(TEXT("DA_Card_"), TEXT(""));
                const FString PackageName = ThumbnailFolder + Name;
                
                if (UTexture2D* Existing = LoadObject<UTexture2D>(nullptr, *(PackageName + TEXT(".") + Name), nullptr, LOAD_NoWarn | LOAD_Quiet))
                {
                        return Existing;
                }
                
                UTexture2D* Texture = NewObject<UTexture2D>(CreatePackage(*PackageName), *Name, RF_Public | RF_Standalone);
                FAssetRegistryModule::AssetCreated(Texture);
                return Texture;
        }
        
        bool CopyPhoto(UTextureRenderTarget2D* Photo, UTexture2D* Texture)
        {
                TArray<FColor> Pixels;
                if (!Photo->GameThread_GetRenderTargetResource()->ReadPixels(Pixels))
                {
                        return false;
                }
                
                for (FColor& Pixel : Pixels)
                {
                        Pixel.A = 255; // the capture's alpha isn't the card's opacity
                }
                
                Texture->PreEditChange(nullptr);
                Texture->Source.Init(Photo->SizeX, Photo->SizeY, 1, 1, TSF_BGRA8, reinterpret_cast<const uint8*>(Pixels.GetData()));
                Texture->SRGB = true;
                Texture->CompressionSettings = TC_BC7;
                Texture->MipGenSettings = TMGS_NoMipmaps;
                Texture->LODGroup = TEXTUREGROUP_UI;
                Texture->PostEditChange(); // compresses it
                Texture->MarkPackageDirty();
                return true;
        }
}

void CardThumbnailBaker::Bake(const TArray<UCardData*>& Cards)
{
        UWorld* World = GEditor->GetEditorWorldContext().World();
        if (!World || World->GetMapName() != ShowcaseLevel)
        {
                UE_LOG(LogCardBaker, Error, TEXT("Open %s before baking: the photos use its lights and exposure"), *ShowcaseLevel);
                return;
        }
        
        FActorSpawnParameters Params;
        Params.ObjectFlags |= RF_Transient;
        Params.bTemporaryEditorActor = true;
        ACardPhotoBooth* Booth = World->SpawnActor<ACardPhotoBooth>(FVector(0.0, 0.0, -50000.0), FRotator::ZeroRotator, Params);
        if (!Booth)
        {
                return;
        }
        Booth->Prepare();
        
        // The first photo only makes the engine ask for each card's shaders and textures
        for (UCardData* Card : Cards)
        {
                Booth->GetThumbnail(Card);
        }
        FAssetCompilingManager::Get().FinishAllCompilation();
        IStreamingManager::Get().StreamAllResources();
        Booth->RetakeThumbnails();
        
        TArray<UPackage*> Packages;
        for (UCardData* Card : Cards)
        {
                UTextureRenderTarget2D* Photo = Booth->GetThumbnail(Card);
                UTexture2D* Texture = Photo ? FindOrCreateTexture(Card) : nullptr;
                
                if (!Texture || !CopyPhoto(Photo, Texture))
                {
                        UE_LOG(LogCardBaker, Error, TEXT("Could not bake %s"), *Card->GetName());
                        continue;
                }
                
                Card->Modify();
                Card->Thumbnail = Texture;
                
                Packages.Add(Texture->GetPackage());
                Packages.Add(Card->GetPackage());
                UE_LOG(LogCardBaker, Display, TEXT("Baked %s"), *Texture->GetName());
        }
        
        Booth->Destroy(/*bNetForce*/false, /*bShouldModifyLevel*/false);
        UEditorLoadingAndSavingUtils::SavePackages(Packages, /*bOnlyDirty*/true);
}