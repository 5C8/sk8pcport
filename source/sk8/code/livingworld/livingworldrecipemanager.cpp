// (c) Electronic Arts. All Rights Reserved.
/// \file
/// LivingWorldRecipeManager: loads, counts and unloads the living world's model recipes (character schemas).
#include "livingworldrecipemanager.h"

#include "assets/gameassetmanager.h"
#include "debug/debugoverlay.h"
#include "generated/attribsys/classes/livingworld_entities.h"
#include "generated/attribsys/classes/livingworld_models.h"
#include "generated/eventsys/messages/cmsgassetpresdreglwschema.h"
#include "generated/eventsys/messages/cmsgassetpresreglwschema.h"
#include "generated/eventsys/messages/cmsgassetsimdreglwschema.h"
#include "generated/eventsys/messages/cmsgassetsimlwschemaloadcomplete.h"
#include "generated/eventsys/messages/cmsgassetsimlwschemaunloadcomplete.h"
#include "generated/eventsys/messages/cmsgassetsimreglwschema.h"
#include "main/modules/gamemodule.h"
#include "main/simpres/presthreadbroadcaster.h"
#include "main/simpres/simthreadbroadcaster.h"
#include "main/sk8appman.h"
#include "recipes/marqueeskaterloader.h"
#include "recipes/schemamanager.h"
#include "render/font/font.h"
#include "render/font/fontmanager.h"
#include "scaffold/attrib/attribsysutils.h"

#include <utility>

/// The singleton's debug name (allocation name in DynamicMemorySingletonTypeTraits::Construct).
// 0x84461A78
template <>
const char *SingletonHolder<Sk8::LivingWorld::LivingWorldRecipeManager, DynamicMemorySingletonTypeTraits<Sk8::LivingWorld::LivingWorldRecipeManager> >::sName = "Sk8::LivingWorld::TheLivingWorldRecipeManager";

// Parent collections (livingworld_models) whose leaf models make up the recipe categories. The names
// of the first two are not known (Attrib::StringToKey of the collection name).
#define REQUIRED_MODELS_COLLECTION_KEY  0x473C370392671785ull   ///< Models that are always loaded.
#define OPTIONAL_MODELS_COLLECTION_KEY  0xC79A1101ADAB19DBull
#define VEHICLES_COLLECTION_KEY         0x8BE1D151F9DA2D29ull   ///< Attrib::StringToKey("vehicles")
#define PROPS_COLLECTION_KEY            0x21D3CDD93EAE05E5ull   ///< Attrib::StringToKey("props")

namespace Sk8 {
namespace LivingWorld {

typedef SingletonHolder<LivingWorldRecipeManager, DynamicMemorySingletonTypeTraits<LivingWorldRecipeManager> > RecipeManagerHolder;
typedef SingletonHolder<SchemaManager, DynamicMemorySingletonTypeTraits<SchemaManager> > SchemaManagerHolder;
typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > GameAssetManagerHolder;
typedef SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> > DebugOverlayHolder;
typedef SingletonHolder<Render::cFontManager, DynamicMemorySingletonTypeTraits<Render::cFontManager> > FontManagerHolder;

enum
{
    kStatsX = 500,                  ///< Screen position of the recipe stats.
    kStatsY = 65,
    kStatsScreenHeight = 700,       ///< Height the stats are scaled to fit in.
    kStatsLineHeight = 15           ///< Line height at scale 1.
};

#line 37
const unsigned int LivingWorldRecipeManager::kMaxModelCategoryRecipies[4] = { 25, 3, 1, 25 };
static cVarBoolRef kShowLivingWorldRecipeStats("AI_LivingWorld_Recipe", "kShowLivingWorldRecipeStats", "Show Living World Recipe Stats", false, NULL);
static cVarCallbackRef __RemoveAllLivingWorldMarqueeRecipes("AI_LivingWorld_Recipe", "RemoveAllLivingWorldMarqueeRecipes", "Remove All LivingWorld Marquee Recipes", RemoveAllLivingWorldMarqueeRecipes, NULL);
static cVarCallbackRef __ResetLivingWorldMarqueeRecipeLimit("AI_LivingWorld_Recipe", "ResetLivingWorldMarqueeRecipeLimit", "Reset LivingWorld Marquee Recipe Limits", ResetLivingWorldMarqueeRecipeLimit, NULL);

static cVarIntRef kMaxInitialPassModelLoads("AI_LivingWorld_Recipe", "kMaxInitialPassModelLoads", "Max Initial Base Model Load", 15, 0, 64, NULL);


static cVarIntRef kMaxSecondaryPassModelLoads("AI_LivingWorld_Recipe", "kMaxSecondaryPassModelLoads", "Max Secondary Base Model Load", 0, 0, 64, NULL);




static cVarFloatRef kMinRecipeOutputScale("AI_LivingWorld_Recipe", "kMinRecipeOutputScale", "Minimum Recipe Stats Scale", 0.7f, 0.1f, 2.0, NULL);

/**
  \brief Console callback: allows no marquee pedestrian recipes (unloads the loaded ones).
  \param formal  Unused.
*/
// 0x82AF3B80
#line 52
void RemoveAllLivingWorldMarqueeRecipes(void *formal)
{
    RecipeManagerHolder::Get().LimitModelCategoryRecipes(eLivingWorldModelCategory_MarqueePedestrian, 0);
}

/**
  \brief Console callback: restores the marquee pedestrian recipe limit.
  \param formal  Unused.
*/
// 0x82ADEDC0
#line 57
void ResetLivingWorldMarqueeRecipeLimit(void *formal)
{
    RecipeManagerHolder::Get().ResetModelCategoryRecipeLimits(eLivingWorldModelCategory_MarqueePedestrian);
}

/**
  \brief Sets the category limits and registers for the sim thread's schema load/unload complete messages.
*/
// 0x82B17AF0
#line 75
LivingWorldRecipeManager::LivingWorldRecipeManager()
    : Initialized(false)
    , NumActiveLoadRequests(0)
    , NumActiveUnloadRequests(0)
{
    ResetModelCategoryRecipeLimits();
    LWSchemaCompleteHandler = SK8App->GetSimThreadBroadcaster().AddHandler(this, &LivingWorldRecipeManager::ReceiveLWSchemaCompleteMsg, 0);
    LWSchemaUnloadCompleteHandler = SK8App->GetSimThreadBroadcaster().AddHandler(this, &LivingWorldRecipeManager::ReceiveLWSchemaUnloadCompleteMsg, 0);
}

/**
  \brief Releases everything and checks that no request is still pending.
*/
// 0x82B13F90
#line 83
LivingWorldRecipeManager::~LivingWorldRecipeManager()
{
    DeInit();

#line 88
    XCORE_ASSERT(this->NumActiveLoadRequests == 0);
#line 92
    XCORE_ASSERT_MSG(NumActiveUnloadRequests.GetValue() == RecipeMapping.size(), "Unloads aren't the same as RecipeMappings %d != %d", NumActiveUnloadRequests.GetValue(), RecipeMapping.size());
}

/**
  \brief Builds the recipe categories and loads the base models.
  \param hitInitialLoadCount  Fill the initial load up to kMaxInitialPassModelLoads from the queued models.
*/
// 0x82B1E198
#line 97
void LivingWorldRecipeManager::Init(bool hitInitialLoadCount)
{
    XCORE_ASSERT(this->Initialized == false);
    Initialized = true;
    InitRecipeMappings();
    LoadBaseModels(hitInitialLoadCount);
}

/**
  \brief Unloads every recipe and drops the recipe categories.
*/
// 0x82B128C0
#line 106
void LivingWorldRecipeManager::DeInit()
{
    if (Initialized)
    {
        UnloadEverything();
        DeInitRecipeMappings();
        Initialized = false;
    }
}

/**
  \brief Sim thread message: a recipe finished loading. Stores its asset, advances its state and registers
         the schema with the sim and presentation threads.
  \param msg  The recipe's asset, name hash and model key.
*/
// 0x82AED4C0
#line 116
void LivingWorldRecipeManager::ReceiveLWSchemaCompleteMsg(const cMsgAssetSimLWSchemaLoadComplete &msg)
{
    tLivingWorldRecipeMapping::iterator it = RecipeMapping.find(msg.GetRecipeHashName());
#line 120
    XCORE_ASSERT(it != this->RecipeMapping.end());

    tLivingWorldRecipeInfo &info = it->second;
    info.AssetID = msg.GetRecipeID();

#line 126
    XCORE_ASSERT(this->NumActiveLoadRequests > 0);
    --NumActiveLoadRequests;

    switch (info.Status)
    {
    case eLivingWorldRecipeStatus_WaitingForLoad:
        info.Status = eLivingWorldRecipeStatus_Loaded;
        break;

    case eLivingWorldRecipeStatus_WaitingForLoadToUnload:
        // Released while loading: Update unloads it.
        info.Status = eLivingWorldRecipeStatus_LoadedToUnload;
        break;

    default:
#line 146
        XCORE_ASSERT_MSG(false, "Invalid Living World Recipe Request State to receive a SchemaComplete Message");
        break;
    }

    if (info.AssetID != assman::kNullAssetID)
    {
        cMsgAssetSimRegLWSchema smsg(info.AssetID, msg.GetModelKey());
        SK8App->GetSimThreadBroadcaster().SendMsg(smsg);

        cMsgAssetPresRegLWSchema presmsg(info.AssetID, msg.GetModelKey());
        SK8App->GetPresThreadBroadcaster().SendMsg(presmsg);
    }
}

/**
  \brief Sim thread message: a recipe finished unloading. Drops it from the mapping.
  \param msg  The recipe's name hash.
*/
// 0x82AED718
#line 162
void LivingWorldRecipeManager::ReceiveLWSchemaUnloadCompleteMsg(const cMsgAssetSimLWSchemaUnloadComplete &msg)
{
    tLivingWorldRecipeMapping::iterator it = RecipeMapping.find(msg.GetRecipeHashName());
#line 166
    XCORE_ASSERT(it != this->RecipeMapping.end());

    const tLivingWorldRecipeInfo &info = it->second;
    XCORE_ASSERT(info.Status == eLivingWorldRecipeStatus_Unloading);

    XCORE_ASSERT(this->NumActiveUnloadRequests > 0);
    --NumActiveUnloadRequests;

    RecipeMapping.erase(it);
}

/**
  \brief Loads the model of a living world entity.
  \param entityKey  The entity's livingworld_entities collection key.
  \return           Whether the model is loaded or loading.
*/
// 0x82B17D80
#line 178
bool LivingWorldRecipeManager::LoadLivingWorldModelFromEntity(const unsigned __int64 entityKey)
{
    Attrib::Gen::livingworld_entities entity(entityKey, 0);
    XCORE_ASSERT(entity.IsValid());
    return LoadLivingWorldModelFromEntity(entity);
}

/**
  \brief Loads the model of a living world entity.
  \param entity  The entity's attributes.
  \return        Whether the model is loaded or loading.
*/
// 0x82B14128
#line 187
bool LivingWorldRecipeManager::LoadLivingWorldModelFromEntity(const Attrib::Gen::livingworld_entities &entity)
{
    Attrib::Gen::livingworld_models model(entity.Model(), 0);
    XCORE_ASSERT(model.IsValid());
    return LoadLivingWorldModel(model);
}

/**
  \brief Loads a living world model.
  \param modelKey  The model's livingworld_models collection key.
  \return          Whether the model is loaded or loading.
*/
// 0x82B14200
#line 196
bool LivingWorldRecipeManager::LoadLivingWorldModel(const unsigned __int64 modelKey)
{
    Attrib::Gen::livingworld_models model(modelKey, 0);
    XCORE_ASSERT(model.IsValid());
    return LoadLivingWorldModel(model);
}

/**
  \brief Loads a living world model's recipe, or adds a user to it when it is already tracked.
  \param model  The model's attributes.
  \return       true when the recipe is loaded or loading; false when its category is at its limit or the
                recipe is still unloading.
*/
// 0x82B12938
#line 205
bool LivingWorldRecipeManager::LoadLivingWorldModel(const Attrib::Gen::livingworld_models &model)
{
    bool tracked = true;
    Schema::CharacterSchema::Category schemaCategory = Schema::CharacterSchema::Category_LivingWorld;
    xcore::MemCategoryID memCategory = kMemCategory_CharLW;
    const eLivingWorldModelCategory modelCategory = model.Model_Type();
    switch (modelCategory)
    {
    case eLivingWorldModelCategory_MarqueePedestrian:
        schemaCategory = Schema::CharacterSchema::Category_Marquee;
        memCategory = kMemCategory_CharMarquee;
        break;

    case eLivingWorldModelCategory_Vehicle:
        schemaCategory = Schema::CharacterSchema::Category_Vehicle;
        memCategory = kMemCategory_CharVehicle;
        break;
    }

    const char *recipeName = model.Model_File_Name();
    unsigned int recipeHash = GenerateRecipeHash(recipeName);
    tLivingWorldRecipeMapping::iterator it = RecipeMapping.find(recipeHash);
    if (it == RecipeMapping.end())
    {
#line 242
        XCORE_ASSERT(modelCategory< eLivingWorldModelCategory_Count);
        if (GetActiveRecipeCount(modelCategory) + 1 <= GetAllowableRecipeCount(modelCategory))
        {
            cLivingWorldSchemaRequest *request = new (kMemCategory_LivingWorld, "Schema Load Request", EA::Allocator::MEM_PERM) cLivingWorldSchemaRequest(recipeHash, model.GetCollection());
            tLivingWorldRecipeInfo info(model);
            RecipeMapping[recipeHash] = info;
            ++NumActiveLoadRequests;
            SchemaManagerHolder::Get().LoadSchemaFromFile(recipeName, schemaCategory, NULL, request, memCategory, NULL, Schema::CharacterSchema::CloneType_MaterialClone);
            return true;
        }
        // The category is at its limit.
        return false;
    }
    else
    {
        tLivingWorldRecipeInfo &info = it->second;
        switch (info.Status)
        {
        case eLivingWorldRecipeStatus_WaitingForLoad:
        case eLivingWorldRecipeStatus_Loaded:
            ++info.Count;
            break;

        case eLivingWorldRecipeStatus_LoadedToUnload:
            // Released but not unloaded yet: take it back.
#line 284
            XCORE_ASSERT(info.Count == 0);
            info.Count = 1;
            info.Status = eLivingWorldRecipeStatus_Loaded;
            break;

        case eLivingWorldRecipeStatus_WaitingForLoadToUnload:
            // Released while loading: keep the load.
#line 293
            XCORE_ASSERT(info.Count == 0);
            info.Count = 1;
            info.Status = eLivingWorldRecipeStatus_WaitingForLoad;
            break;

        case eLivingWorldRecipeStatus_Unloading:
            // Cannot be used until the unload completes.
            tracked = false;
            break;

        default:
#line 308
            XCORE_ASSERT_MSG(false, "Invalid State for a tracked Livingworld Recipe Info block");
            break;
        }
    }

    return tracked;
}

/**
  \brief Number of tracked recipes of a model category, whatever their state.
  \param category  The model category.
  \return          The recipe count.
*/
// 0x82ADEE38
#line 318
unsigned int LivingWorldRecipeManager::GetActiveRecipeCount(eLivingWorldModelCategory category) const
{
    unsigned int count = 0;
    for (tLivingWorldRecipeMapping::const_iterator it = RecipeMapping.begin(); it != RecipeMapping.end(); ++it)
    {
        if (it->second.ModelCategory == category)
        {
            ++count;
        }
    }
    return count;
}

/**
  \brief Releases the model of a living world entity.
  \param entityKey  The entity's livingworld_entities collection key.
*/
// 0x82B0DFB8
#line 336
void LivingWorldRecipeManager::UnloadLivingWorldModelFromEntity(const unsigned __int64 entityKey)
{
    Attrib::Gen::livingworld_entities entity(entityKey, 0);
    XCORE_ASSERT(entity.IsValid());
    UnloadLivingWorldModelFromEntity(entity);
}

/**
  \brief Releases the model of a living world entity.
  \param entity  The entity's attributes.
*/
// 0x82B07CF8
#line 345
void LivingWorldRecipeManager::UnloadLivingWorldModelFromEntity(const Attrib::Gen::livingworld_entities &entity)
{
    Attrib::Gen::livingworld_models model(entity.Model(), 0);
    XCORE_ASSERT(model.IsValid());
    UnloadLivingWorldModel(model);
}

/**
  \brief Releases a living world model.
  \param modelKey  The model's livingworld_models collection key.
*/
// 0x82B07E08
#line 354
void LivingWorldRecipeManager::UnloadLivingWorldModel(const unsigned __int64 modelKey)
{
    Attrib::Gen::livingworld_models model(modelKey, 0);
    XCORE_ASSERT(model.IsValid());
    UnloadLivingWorldModel(model);
}

/**
  \brief Releases a living world model.
  \param model  The model's attributes.
*/
// 0x82AFE328
#line 363
void LivingWorldRecipeManager::UnloadLivingWorldModel(const Attrib::Gen::livingworld_models &model)
{
    UnloadLivingWorldModel(model.Model_File_Name());
}

/**
  \brief Releases one user of a recipe; the last user unloads it (or marks a loading recipe for unload).
  \param modelName  The recipe (model file) name.
*/
// 0x82AF3C08
#line 368
void LivingWorldRecipeManager::UnloadLivingWorldModel(const char *modelName)
{
    unsigned int hashName = GenerateRecipeHash(modelName);
    tLivingWorldRecipeMapping::iterator it = RecipeMapping.find(hashName);
    if (it != RecipeMapping.end())
    {
        tLivingWorldRecipeInfo &info = it->second;
        if (--info.Count == 0)
        {
            switch (info.Status)
            {
            case eLivingWorldRecipeStatus_WaitingForLoad:
                // ReceiveLWSchemaCompleteMsg passes it on to Update for the unload.
                info.Status = eLivingWorldRecipeStatus_WaitingForLoadToUnload;
                break;

            case eLivingWorldRecipeStatus_Loaded:
                UnloadLivingWorldModel(it);
                break;

            case eLivingWorldRecipeStatus_Unloading:
                break;

            default:
#line 406
                XCORE_ASSERT_MSG(false, "Invalid State for an unload request of a Livingworld Recipe Info block");
                break;
            }
        }
    }
}

/**
  \brief Requests the unload of a loaded recipe from the schema manager and deregisters it from the sim and
         presentation threads.
  \param assetID  The recipe's asset.
*/
// 0x82AED880
#line 415
void LivingWorldRecipeManager::UnloadLivingWorldModel(assman::cAssetID assetID)
{
    Schema::CharacterSchema *schema = GameAssetManagerHolder::Get().GetRegistryObject<Schema::CharacterSchema>(assetID);
    XCORE_ASSERT(schema != 0);

    const char *schemaName = schema->GetSchemaName();
    cLivingWorldSchemaUnloadRequest *request = new (kMemCategory_LivingWorld, "Schema Unload Request", EA::Allocator::MEM_PERM) cLivingWorldSchemaUnloadRequest(schemaName);
    SchemaManagerHolder::Get().RequestUnload(schema, request);
    ++NumActiveUnloadRequests;

    cMsgAssetSimDRegLWSchema smsg(assetID);
    SK8App->GetSimThreadBroadcaster().SendMsg(smsg);

    cMsgAssetPresDRegLWSchema presmsg(assetID);
    SK8App->GetPresThreadBroadcaster().SendMsg(presmsg);
}

/**
  \brief Unloads a loaded recipe: one with an asset is requested for unload (and stays tracked until the
         unload completes), one without is dropped at once.
  \param it  The recipe.
  \return          The recipe after it.
*/
// 0x82AEDB00
#line 433
LivingWorldRecipeManager::tLivingWorldRecipeMapping::iterator LivingWorldRecipeManager::UnloadLivingWorldModel(tLivingWorldRecipeMapping::iterator it)
{
    tLivingWorldRecipeInfo &info = it->second;
#line 438
    XCORE_ASSERT(( info.Status == eLivingWorldRecipeStatus_Loaded ) || ( info.Status == eLivingWorldRecipeStatus_LoadedToUnload ));

    if (info.AssetID != assman::kNullAssetID)
    {
        UnloadLivingWorldModel(info.AssetID);
        info.Status = eLivingWorldRecipeStatus_Unloading;
        ++it;
    }
    else
    {
        it = RecipeMapping.erase(it);
    }
    return it;
}

/**
  \brief Whether the model of a living world entity is tracked (loaded or loading).
  \param entityKey  The entity's livingworld_entities collection key.
  \return           Whether its recipe is tracked.
*/
// 0x82AFE3B0
#line 455
bool LivingWorldRecipeManager::IsLivingWorldModelLoadedFromEntity(const unsigned __int64 entityKey)
{
    Attrib::Gen::livingworld_entities entity(entityKey, 0);
    XCORE_ASSERT(entity.IsValid());
    return IsLivingWorldModelLoadedFromEntity(entity);
}

/**
  \brief Whether the model of a living world entity is tracked (loaded or loading).
  \param entity  The entity's attributes.
  \return        Whether its recipe is tracked.
*/
// 0x82AF3D38
#line 464
bool LivingWorldRecipeManager::IsLivingWorldModelLoadedFromEntity(const Attrib::Gen::livingworld_entities &entity)
{
    Attrib::Gen::livingworld_models model(entity.Model(), 0);
    XCORE_ASSERT(model.IsValid());
    return IsLivingWorldModelLoaded(model);
}

/**
  \brief Whether a living world model is tracked (loaded or loading).
  \param modelKey  The model's livingworld_models collection key.
  \return          Whether its recipe is tracked.
*/
// 0x82AF3E10
#line 473
bool LivingWorldRecipeManager::IsLivingWorldModelLoaded(const unsigned __int64 modelKey)
{
    Attrib::Gen::livingworld_models model(modelKey, 0);
    XCORE_ASSERT(model.IsValid());
    return IsLivingWorldModelLoaded(model);
}

/**
  \brief Whether a living world model is tracked (loaded or loading).
  \param model  The model's attributes.
  \return       Whether its recipe is tracked.
*/
// 0x82AEDC00
#line 482
bool LivingWorldRecipeManager::IsLivingWorldModelLoaded(const Attrib::Gen::livingworld_models &model)
{
    return IsLivingWorldModelLoaded(model.Model_File_Name());
}

/**
  \brief Whether a recipe is tracked (loaded or loading).
  \param modelName  The recipe (model file) name.
  \return           Whether it is tracked.
*/
// 0x82ADEEA0
#line 488
bool LivingWorldRecipeManager::IsLivingWorldModelLoaded(const char *modelName)
{
    unsigned int hashName = GenerateRecipeHash(modelName);
    tLivingWorldRecipeMapping::iterator it = RecipeMapping.find(hashName);
    return it != RecipeMapping.end();
}

/**
  \brief Whether a marquee skater's recipe is tracked (loaded or loading).
  \param recipeID  The marquee skater.
  \return          Whether its recipe is tracked.
*/
// 0x82ADEF20
#line 498
bool LivingWorldRecipeManager::IsLivingWorldModelLoaded(Schema::eMarqueeRecipe recipeID)
{
    char modelName[64];
    Schema::MarqueeSkaterLoader::GetSkaterName(modelName, sizeof(modelName), recipeID);
    return IsLivingWorldModelLoaded(modelName);
}

/**
  \brief Draws the recipes of one model category by state (debug overlay).
  \param x               Screen position.
  \param y               Screen position of the first line.
  \param yOffset         Line height.
  \param scale           Text scale.
  \param recipeInfoList  The category's recipes, one list per eLivingWorldRecipeStatus.
  \return                Screen position after the last line.
*/
// 0x82ADEFB8
#line 511
unsigned int LivingWorldRecipeManager::DumpRecipeStats(unsigned int x, unsigned int y, unsigned int yOffset, float scale, tLivingWorldRecipeInfoList recipeInfoList[eLivingWorldRecipeStatus_Count]) const
{
    Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();

    debugOverlay.DrawScaledText2D(x, y, xcore::tRGBA::kYellow, true, scale, "          Loading: %d", recipeInfoList[eLivingWorldRecipeStatus_WaitingForLoad].size() + recipeInfoList[eLivingWorldRecipeStatus_WaitingForLoadToUnload].size());
    y += yOffset;
    for (unsigned int i = 0; i < recipeInfoList[eLivingWorldRecipeStatus_WaitingForLoad].size(); ++i)
    {
        const tLivingWorldRecipeInfo *info = recipeInfoList[eLivingWorldRecipeStatus_WaitingForLoad][i];
#line 530
        XCORE_ASSERT(info != 0);
        debugOverlay.DrawScaledText2D(x, y, xcore::tRGBA::kYellow, true, scale, "               %s( %d )", info->ModelFileName, info->Count);
        y += yOffset;
    }
    for (unsigned int i = 0; i < recipeInfoList[eLivingWorldRecipeStatus_WaitingForLoadToUnload].size(); ++i)
    {
        const tLivingWorldRecipeInfo *info = recipeInfoList[eLivingWorldRecipeStatus_WaitingForLoadToUnload][i];
#line 538
        XCORE_ASSERT(info != 0);
        debugOverlay.DrawScaledText2D(x, y, xcore::tRGBA::kYellow, true, scale, "               %s( %d )", info->ModelFileName, info->Count);
        y += yOffset;
    }

    debugOverlay.DrawScaledText2D(x, y, xcore::tRGBA::kYellow, true, scale, "          Loaded: %d", recipeInfoList[eLivingWorldRecipeStatus_Loaded].size() + recipeInfoList[eLivingWorldRecipeStatus_LoadedToUnload].size());
    y += yOffset;
    for (unsigned int i = 0; i < recipeInfoList[eLivingWorldRecipeStatus_Loaded].size(); ++i)
    {
        const tLivingWorldRecipeInfo *info = recipeInfoList[eLivingWorldRecipeStatus_Loaded][i];
#line 555
        XCORE_ASSERT(info != 0);
        debugOverlay.DrawScaledText2D(x, y, xcore::tRGBA::kYellow, true, scale, "               %s( %d )", info->ModelFileName, info->Count);
        y += yOffset;
    }
    for (unsigned int i = 0; i < recipeInfoList[eLivingWorldRecipeStatus_LoadedToUnload].size(); ++i)
    {
        const tLivingWorldRecipeInfo *info = recipeInfoList[eLivingWorldRecipeStatus_LoadedToUnload][i];
#line 563
        XCORE_ASSERT(info != 0);
        debugOverlay.DrawScaledText2D(x, y, xcore::tRGBA::kYellow, true, scale, "               %s( %d )", info->ModelFileName, info->Count);
        y += yOffset;
    }

    debugOverlay.DrawScaledText2D(x, y, xcore::tRGBA::kYellow, true, scale, "          Unloading: %d", recipeInfoList[eLivingWorldRecipeStatus_Unloading].size());
    y += yOffset;
    for (unsigned int i = 0; i < recipeInfoList[eLivingWorldRecipeStatus_Unloading].size(); ++i)
    {
        const tLivingWorldRecipeInfo *info = recipeInfoList[eLivingWorldRecipeStatus_Unloading][i];
#line 580
        XCORE_ASSERT(info != 0);
        debugOverlay.DrawScaledText2D(x, y, xcore::tRGBA::kYellow, true, scale, "               %s( %d )", info->ModelFileName, info->Count);
        y += yOffset;
    }

    return y;
}

/**
  \brief Unloads the recipes released while loading, loads one queued base model when no load is pending,
         and draws the recipe stats when kShowLivingWorldRecipeStats is set.
  \param dT  Frame time (unused).
*/
// 0x82B142B8
#line 590
void LivingWorldRecipeManager::Update(float dT)
{
    for (tLivingWorldRecipeMapping::iterator it = RecipeMapping.begin(); it != RecipeMapping.end(); )
    {
        if (it->second.Status != eLivingWorldRecipeStatus_LoadedToUnload)
        {
            ++it;
        }
        else
        {
            it = UnloadLivingWorldModel(it);
        }
    }

    // The base models LoadBaseModels left out are loaded one at a time.
    if (NumActiveLoadRequests == 0 && BaseModelQueuedLoadingVector.size() > 0)
    {
        LoadLivingWorldModel(BaseModelQueuedLoadingVector.back());
        BaseModelQueuedLoadingVector.pop_back();
    }

    if (kShowLivingWorldRecipeStats)
    {
        Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();

        tLivingWorldRecipeInfoList recipeInfos[eLivingWorldModelCategory_Count][eLivingWorldRecipeStatus_Count];
        for (tLivingWorldRecipeMapping::const_iterator it = RecipeMapping.begin(); it != RecipeMapping.end(); ++it)
        {
            const tLivingWorldRecipeInfo &info = it->second;
            if (info.ModelCategory != eLivingWorldModelCategory_Count)
            {
                recipeInfos[info.ModelCategory][info.Status].push_back(&info);
            }
        }

        // The title, per category its name and three state lines, and a line per recipe.
        unsigned int lineCount = 1 + eLivingWorldModelCategory_Count * 4;
        for (int category = 0; category < eLivingWorldModelCategory_Count; ++category)
        {
            for (int status = 0; status < eLivingWorldRecipeStatus_Count; ++status)
            {
                lineCount += recipeInfos[category][status].size();
            }
        }

        // Shrink the text to fit the screen, down to kMinRecipeOutputScale.
        Render::cFont *font = FontManagerHolder::Get().GetFont(Render::eFont_DEBUG);
        float scale = 1.0f;
        if (font != NULL)
        {
            unsigned int maxLineCount = (unsigned int)((float)kStatsScreenHeight / font->GetMaxCharHeight());
            scale = rw::math::fpu::Clamp((float)maxLineCount / (float)lineCount, (float)kMinRecipeOutputScale, 1.0f);
        }

        debugOverlay.DrawScaledText2D(kStatsX, kStatsY, xcore::tRGBA::kYellow, true, scale, "Living World Recipe Stats");

        const char *kModelCategoryNames[eLivingWorldModelCategory_Count] = { "RegularPedestrian", "MarqueePedestrian", "Prop", "Vehicle" };
        unsigned int scaledOffset = (unsigned int)(scale * (float)kStatsLineHeight);
        unsigned int y = kStatsY + scaledOffset;
        for (int category = 0; category < eLivingWorldModelCategory_Count; ++category)
        {
            debugOverlay.DrawScaledText2D(kStatsX, y, xcore::tRGBA::kYellow, true, scale, "     %s:", kModelCategoryNames[category]);
            y = DumpRecipeStats(kStatsX, y + scaledOffset, scaledOffset, scale, recipeInfos[category]);
        }
    }
}

/**
  \brief Asset of the recipe of a living world entity's model.
  \param entityKey  The entity's livingworld_entities collection key.
  \return           The recipe's asset, or kNullAssetID when it is not tracked.
*/
// 0x82AFE448
#line 702
assman::cAssetID LivingWorldRecipeManager::GenerateModelAssetIDFromEntity(const unsigned __int64 entityKey) const
{
    Attrib::Gen::livingworld_entities entity(entityKey, 0);
    XCORE_ASSERT(entity.IsValid());
    return GenerateModelAssetIDFromEntity(entity);
}

/**
  \brief Asset of the recipe of a living world entity's model.
  \param entity  The entity's attributes.
  \return        The recipe's asset, or kNullAssetID when it is not tracked.
*/
// 0x82AF3EC8
#line 711
assman::cAssetID LivingWorldRecipeManager::GenerateModelAssetIDFromEntity(const Attrib::Gen::livingworld_entities &entity) const
{
    Attrib::Gen::livingworld_models model(entity.Model(), 0);
    XCORE_ASSERT(model.IsValid());
    return GenerateModelAssetID(model);
}

/**
  \brief Asset of a living world model's recipe.
  \param modelKey  The model's livingworld_models collection key.
  \return          The recipe's asset, or kNullAssetID when it is not tracked.
*/
// 0x82AF3FB0
#line 720
assman::cAssetID LivingWorldRecipeManager::GenerateModelAssetID(const unsigned __int64 modelKey) const
{
    Attrib::Gen::livingworld_models model(modelKey, 0);
    XCORE_ASSERT(model.IsValid());
    return GenerateModelAssetID(model);
}

/**
  \brief Asset of a living world model's recipe.
  \param model  The model's attributes.
  \return       The recipe's asset, or kNullAssetID when it is not tracked.
*/
// 0x82AEDCD0
#line 729
assman::cAssetID LivingWorldRecipeManager::GenerateModelAssetID(const Attrib::Gen::livingworld_models &model) const
{
    unsigned int recipeHashName = GenerateRecipeHash(model.Model_File_Name());
    tLivingWorldRecipeMapping::const_iterator it = RecipeMapping.find(recipeHashName);
    if (it != RecipeMapping.end())
    {
        return it->second.AssetID;
    }
    return assman::kNullAssetID;
}

/**
  \brief Builds RecipeCategoryMapping: the loadable leaf models of each category collection, grouped by their
         parent model (a model whose parent is the category collection itself is its own group).
*/
// 0x82B1B270
#line 747
void LivingWorldRecipeManager::InitRecipeMappings()
{
    eastl::fixed_vector<tLivingWorldRecipeCategoryEntryInfo, 5, false> modelCategories;
    modelCategories.push_back(tLivingWorldRecipeCategoryEntryInfo(REQUIRED_MODELS_COLLECTION_KEY, true));
    modelCategories.push_back(tLivingWorldRecipeCategoryEntryInfo(OPTIONAL_MODELS_COLLECTION_KEY, false));
    modelCategories.push_back(tLivingWorldRecipeCategoryEntryInfo(VEHICLES_COLLECTION_KEY, false));
    modelCategories.push_back(tLivingWorldRecipeCategoryEntryInfo(PROPS_COLLECTION_KEY, false));

    tLivingWorldRecipeCategoryEntry tempCategoryRecipeList;
    for (unsigned int i = 0; i < 4; ++i)
    {
        tLivingWorldRecipeCategoryEntryInfo modelCategory = modelCategories[i];

        eastl::vector<unsigned __int64> modelKeys;
        AttribSysUtils::GetLeafCollections(Attrib::Gen::livingworld_models::ClassKey(), modelCategory.mModelKey, modelKeys);
        const unsigned int modelKeyCount = modelKeys.size();
        for (unsigned int j = 0; j < modelKeyCount; ++j)
        {
            const unsigned __int64 modelKey = modelKeys[j];
            Attrib::Gen::livingworld_models model(modelKey, 0);
            if (model.Load_Model())
            {
                // Models directly under the category collection are their own group.
                const unsigned __int64 modelParentKey = model.GetParent();
                unsigned __int64 parentKey = (modelParentKey != modelCategory.mModelKey) ? modelParentKey : modelKey;

                tLivingWorldRecipeCategoryEntryInfo tempRecipeCategoryEntryInfo(modelKey, modelCategory.mRequired);
                tLivingWorldRecipeCategoryMapping::iterator categoryRecipeIter;
                categoryRecipeIter = RecipeCategoryMapping.find(parentKey);
                if (categoryRecipeIter != RecipeCategoryMapping.end())
                {
                    categoryRecipeIter->second.push_back(tempRecipeCategoryEntryInfo);
                }
                else
                {
                    tempCategoryRecipeList.push_back(tempRecipeCategoryEntryInfo);
                    RecipeCategoryMapping.insert(eastl::pair<unsigned __int64, tLivingWorldRecipeCategoryEntry>(parentKey, tempCategoryRecipeList));
                    tempCategoryRecipeList.clear();
                }
            }
        }
    }
}

/**
  \brief Drops RecipeCategoryMapping.
*/
// 0x82B10320
#line 810
void LivingWorldRecipeManager::DeInitRecipeMappings()
{
    RecipeCategoryMapping.clear();
}

/**
  \brief A random model of a parent model's group; while base models are still queued, only from the loaded
         (tracked) ones.
  \param parentKey  The parent model's key.
  \return           The chosen model's key, or parentKey when it has no group (or no loaded model).
*/
// 0x82B07EF8
#line 816
unsigned __int64 LivingWorldRecipeManager::GetRandomSubModelKey(const unsigned __int64 &parentKey)
{
    const unsigned __int64 defaultKey = parentKey;
    tLivingWorldRecipeCategoryMapping::const_iterator it = RecipeCategoryMapping.find(parentKey);
    if (it == RecipeCategoryMapping.end())
    {
        return defaultKey;
    }

    const tLivingWorldRecipeCategoryEntry *subModelKeys = &it->second;
    tLivingWorldRecipeCategoryEntry loadedSubModelKeys;
    if (BaseModelQueuedLoadingVector.size() > 0)
    {
        for (tLivingWorldRecipeCategoryEntry::const_iterator subModelIt = subModelKeys->begin(); subModelIt != subModelKeys->end(); ++subModelIt)
        {
            if (IsLivingWorldModelLoaded(subModelIt->mModelKey) == true)
            {
                loadedSubModelKeys.push_back(tLivingWorldRecipeCategoryEntryInfo(subModelIt->mModelKey, false));
            }
        }
        subModelKeys = &loadedSubModelKeys;
    }

    if (subModelKeys != NULL)
    {
        unsigned int subModelCount = subModelKeys->size();
        if (subModelCount > 0)
        {
            return (*subModelKeys)[rw::math::Random() % subModelCount].mModelKey;
        }
    }
    return defaultKey;
}

/**
  \brief Loads the required models, plus the first model of each group up to kMaxInitialPassModelLoads (all
         loads together); the other models are queued for Update, at most kMaxSecondaryPassModelLoads.
  \param hitInitialLoadCount  Fill the initial load up to kMaxInitialPassModelLoads from the queue.
*/
// 0x82B147E0
#line 862
void LivingWorldRecipeManager::LoadBaseModels(bool hitInitialLoadCount)
{
    tLivingWorldRecipeLoadingVector requiredLoadModelKeys;
    tLivingWorldRecipeLoadingVector initialLoadModelKeys;

    for (tLivingWorldRecipeCategoryMapping::const_iterator categoryIt = RecipeCategoryMapping.begin(); categoryIt != RecipeCategoryMapping.end(); ++categoryIt)
    {
        const tLivingWorldRecipeCategoryEntry &subModels = categoryIt->second;
        for (tLivingWorldRecipeCategoryEntry::const_iterator subModelIt = subModels.begin(), subModelEnd = subModels.end(); subModelIt != subModelEnd; ++subModelIt)
        {
            if (subModelIt->mRequired)
            {
                requiredLoadModelKeys.push_back(subModelIt->mModelKey);
            }
        }
    }

    int initialLoadCount = kMaxInitialPassModelLoads - (int)requiredLoadModelKeys.size();
    if (initialLoadCount <= 0)
    {
        initialLoadCount = 0;
    }

    for (tLivingWorldRecipeCategoryMapping::const_iterator categoryIt = RecipeCategoryMapping.begin(); categoryIt != RecipeCategoryMapping.end(); ++categoryIt)
    {
        const tLivingWorldRecipeCategoryEntry &subModels = categoryIt->second;
#line 894
        XCORE_ASSERT(subModels.begin() != subModels.end());

        // The first model of each group goes into the initial load while there is room.
        tLivingWorldRecipeCategoryEntry::const_iterator subModelIt = subModels.begin();
        if ((int)initialLoadModelKeys.size() < initialLoadCount)
        {
            if (!subModelIt->mRequired)
            {
                initialLoadModelKeys.push_back(subModelIt->mModelKey);
            }
            ++subModelIt;
        }

        for (; subModelIt != subModels.end(); ++subModelIt)
        {
            if (!subModelIt->mRequired)
            {
                BaseModelQueuedLoadingVector.push_back(subModelIt->mModelKey);
            }
        }
    }

    if (hitInitialLoadCount)
    {
        while ((int)initialLoadModelKeys.size() < initialLoadCount && BaseModelQueuedLoadingVector.size() > 0)
        {
            initialLoadModelKeys.push_back(BaseModelQueuedLoadingVector.back());
            BaseModelQueuedLoadingVector.pop_back();
        }
    }

    while (BaseModelQueuedLoadingVector.size() > (unsigned int)kMaxSecondaryPassModelLoads)
    {
        BaseModelQueuedLoadingVector.pop_back();
    }

    for (tLivingWorldRecipeLoadingVector::const_iterator it = requiredLoadModelKeys.begin(); it != requiredLoadModelKeys.end(); ++it)
    {
        LoadLivingWorldModel(*it);
    }
    for (tLivingWorldRecipeLoadingVector::const_iterator it = initialLoadModelKeys.begin(); it != initialLoadModelKeys.end(); ++it)
    {
        LoadLivingWorldModel(*it);
    }
}

/**
  \brief Empties the base model queue and releases the models of every group.
*/
// 0x82B080B8
#line 953
void LivingWorldRecipeManager::UnloadBaseModels()
{
    BaseModelQueuedLoadingVector.clear();

    for (tLivingWorldRecipeCategoryMapping::iterator categoryIt = RecipeCategoryMapping.begin(); categoryIt != RecipeCategoryMapping.end(); ++categoryIt)
    {
        const tLivingWorldRecipeCategoryEntry &subModels = categoryIt->second;
        // Shipped bug, kept: the inner loop advances categoryIt instead of subModelIt, so it releases the
        // group's first model over and over while walking off through the following groups.
        for (tLivingWorldRecipeCategoryEntry::const_iterator subModelIt = subModels.begin(); subModelIt != subModels.end(); ++categoryIt)
        {
            UnloadLivingWorldModel(subModelIt->mModelKey);
        }
    }
}

/**
  \brief Empties the base model queue and unloads every recipe (loading ones are marked for unload).
*/
// 0x82AEDDD8
#line 972
void LivingWorldRecipeManager::UnloadEverything()
{
    BaseModelQueuedLoadingVector.clear();

    tLivingWorldRecipeMapping::iterator it = RecipeMapping.begin();
    while (it != RecipeMapping.end())
    {
        tLivingWorldRecipeInfo &info = it->second;
        switch (info.Status)
        {
        case eLivingWorldRecipeStatus_WaitingForLoad:
        case eLivingWorldRecipeStatus_WaitingForLoadToUnload:
            info.Status = eLivingWorldRecipeStatus_WaitingForLoadToUnload;
            ++it;
            break;

        case eLivingWorldRecipeStatus_Loaded:
        case eLivingWorldRecipeStatus_LoadedToUnload:
            it = UnloadLivingWorldModel(it);
            break;

        case eLivingWorldRecipeStatus_Unloading:
            ++it;
            break;

        default:
#line 1006
            XCORE_ASSERT_MSG(false, "Invalid State for a tracked Livingworld Recipe Info block");
            break;
        }
    }
}

/**
  \brief Limits the recipes of a model category (at most its kMaxModelCategoryRecipies) and releases the
         recipes above the limit.
  \param category  The model category.
  \param limit     The new limit.
*/
// 0x82AEDEF0
#line 1014
void LivingWorldRecipeManager::LimitModelCategoryRecipes(eLivingWorldModelCategory category, unsigned int limit)
{
    XCORE_ASSERT(category < eLivingWorldModelCategory_Count);
    AllowableCategoryRecipes[category] = (limit < kMaxModelCategoryRecipies[category]) ? limit : kMaxModelCategoryRecipies[category];

    unsigned int activeCount = GetActiveRecipeCount(category);
    if (activeCount > AllowableCategoryRecipes[category])
    {
        unsigned int unloadCount = activeCount - AllowableCategoryRecipes[category];
        tLivingWorldRecipeMapping::iterator it = RecipeMapping.begin();
        while (unloadCount != 0 && it != RecipeMapping.end())
        {
            tLivingWorldRecipeInfo &info = it->second;
            if (info.ModelCategory == category)
            {
                switch (info.Status)
                {
                case eLivingWorldRecipeStatus_WaitingForLoad:
                    info.Status = eLivingWorldRecipeStatus_WaitingForLoadToUnload;
                    // fall through
                case eLivingWorldRecipeStatus_WaitingForLoadToUnload:
                case eLivingWorldRecipeStatus_LoadedToUnload:
                case eLivingWorldRecipeStatus_Unloading:
                    ++it;
                    --unloadCount;
                    break;

                case eLivingWorldRecipeStatus_Loaded:
                    it = UnloadLivingWorldModel(it);
                    --unloadCount;
                    break;

                default:
#line 1057
                    XCORE_ASSERT_MSG(false, "Invalid State for a tracked Livingworld Recipe Info block");
                    break;
                }
            }
            else
            {
                ++it;
            }
        }
    }
}

/**
  \brief Restores every model category's recipe limit.
*/
// 0x82AD4078
#line 1071
void LivingWorldRecipeManager::ResetModelCategoryRecipeLimits()
{
    for (int category = 0; category < eLivingWorldModelCategory_Count; ++category)
    {
        ResetModelCategoryRecipeLimits((eLivingWorldModelCategory)category);
    }
}

/**
  \brief Restores a model category's recipe limit (kMaxModelCategoryRecipies).
  \param category  The model category.
*/
// 0x82AC6FF0
#line 1080
void LivingWorldRecipeManager::ResetModelCategoryRecipeLimits(eLivingWorldModelCategory category)
{
    XCORE_ASSERT(category < eLivingWorldModelCategory_Count);
    AllowableCategoryRecipes[category] = kMaxModelCategoryRecipies[category];
}

/**
  \brief Hash of a recipe name (taken in lower case), the key of RecipeMapping.
  \param name  The recipe (model file) name.
  \return      The hash.
*/
// 0x82AC7080
#line 1087
unsigned int LivingWorldRecipeManager::GenerateRecipeHash(const char *name)
{
    char lowercase[256];
    rw::core::stdc::StringToLowerCase(lowercase, name);
    return GetHashValue32(lowercase);
}

/**
  \brief The schema manager loaded the recipe: tells the sim thread (ReceiveLWSchemaCompleteMsg) and deletes
         this request.
  \param assetID  The recipe's asset.
*/
// 0x82AEE0A0
#line 1095
void LivingWorldRecipeManager::cLivingWorldSchemaRequest::OnComplete(assman::cAssetID assetID)
{
    cMsgAssetSimLWSchemaLoadComplete completeMsg(assetID, RecipeHashName, LivingWorldModelKey);
    SK8App->GetSimThreadBroadcaster().SendMsg(completeMsg);
    delete this;
}

/**
  \brief The schema manager unloaded the recipe: tells the sim thread (ReceiveLWSchemaUnloadCompleteMsg) and
         deletes this request.
  \param assetID  The recipe's asset.
*/
// 0x82AEE168
#line 1104
void LivingWorldRecipeManager::cLivingWorldSchemaUnloadRequest::OnComplete(assman::cAssetID assetID)
{
    cMsgAssetSimLWSchemaUnloadComplete completeMsg(assetID, RecipeHashName);
    SK8App->GetSimThreadBroadcaster().SendMsg(completeMsg);
    delete this;
}

} // namespace LivingWorld
} // namespace Sk8
