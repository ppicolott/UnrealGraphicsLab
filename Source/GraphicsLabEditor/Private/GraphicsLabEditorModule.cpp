#include "Card/CardData.h"
#include "CardThumbnailBaker.h"
#include "ContentBrowserMenuContexts.h"
#include "Modules/ModuleManager.h"
#include "ToolMenus.h"

class FGraphicsLabEditorModule : public IModuleInterface
{
public:
        virtual void StartupModule() override
        {
                // The menu system may not be ready yet, so register when it is
                UToolMenus::RegisterStartupCallback(
                        FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FGraphicsLabEditorModule::RegisterMenus));
        }
        
        virtual void ShutdownModule() override
        {
                UToolMenus::UnRegisterStartupCallback(this);
                UToolMenus::UnregisterOwner(this);
        }
        
private:
        void RegisterMenus()
        {
                FToolMenuOwnerScoped OwnerScoped(this);
                
                // The last part is the asset's class, so the action only shows up on cards
                UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("ContentBrowser.AssetContextMenu.CardData");
                FToolMenuSection& Section = Menu->FindOrAddSection("GetAssetActions");
                Section.AddMenuEntry(
                        "BakeCardThumbnails",
                        INVTEXT("Bake Card Thumbnails"),
                        INVTEXT("Photographs the selected cards into small textures for the album."),
                        FSlateIcon(),
                        FToolMenuExecuteAction::CreateRaw(this, &FGraphicsLabEditorModule::BakeSelectedCards));
        }
        
        void BakeSelectedCards(const FToolMenuContext& MenuContext)
        {
                const UContentBrowserAssetContextMenuContext* Context = MenuContext.FindContext<UContentBrowserAssetContextMenuContext>();
                if (!Context)
                {
                        return;
                }
                CardThumbnailBaker::Bake(Context->LoadSelectedObjects<UCardData>());
        }
};

IMPLEMENT_MODULE(FGraphicsLabEditorModule, GraphicsLabEditor)