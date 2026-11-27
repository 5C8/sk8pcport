// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Scene::SceneCharacterManager: the characters the scenes instance and their skater render
/// models.

#include "scenecharactermanager.h"

#include "scenecharacter.h"
#include "scenecharacteranim.h"
#include "scenemanagerimpl.h"
#include "assets/gameassetmanager.h"
#include "be/be_game.h"
#include "presentation/presentation.h"
#include "scene/isceneplayer.h"
#include "scene/scenemanager.h"

typedef SingletonHolder<Sk8::Scene::SceneManager, DynamicMemorySingletonTypeTraits<Sk8::Scene::SceneManager> > SceneManagerSingleton;

namespace Sk8 {
namespace Scene {

/// Draws in the scene, shadow and trick tutorial views; no characters.
// 0x82F64A48
SceneCharacterManager::SceneCharacterManager()
: mSceneRenderMode(SCENE_RENDER_MODE_GAME_NIS)
{
    AddRenderView(&Render::RenderMan::Get()->GetRenderView(Render::eSceneView));
    AddRenderView(&Render::RenderMan::Get()->GetRenderView(Render::eShadowView));
    AddRenderView(&Render::RenderMan::Get()->GetRenderView(Render::eTrickTutorialView));
    Init();
}

// 0x82F5F3B8
SceneCharacterManager::~SceneCharacterManager()
{
}

/// The hips position of character idx's animation (render model callback).
// 0x82F59CA8
rw::math::vpu::Vector3 SceneCharacterManager::GetHipsPos(unsigned int idx) const
{
    return mSceneCharacters[idx]->GetAnim()->GetHipsPosition();
}

/// The bone matrices of character idx's animation (render model callback).
// 0x82F59CD0
const rw::math::vpu::Matrix44 *SceneCharacterManager::GetSkaterBoneBuffer(unsigned int idx) const
{
    return reinterpret_cast<const rw::math::vpu::Matrix44 *>(mSceneCharacters[idx]->GetAnim()->GetPoseBuffer().GetBuffer());
}

// 0x82F59D20
void SceneCharacterManager::SetLocalToWorldMatrix(unsigned int idx, const rw::math::vpu::Matrix44 &matLtoW)
{
    mSceneRenderModels[idx]->SetLocalToWorldMatrix(matLtoW);
}

// 0x82F59D50
const rw::math::vpu::Matrix44 &SceneCharacterManager::GetLocalToWorldMatrix(unsigned int idx)
{
    return mSceneRenderModels[idx]->GetLocalToWorldMatrix();
}

/// Takes a render model out of the views (render model callback).
// 0x82F59D78
void SceneCharacterManager::RemoveSkater(Sk8::SkaterPresEntity *pSkaterPresEnt)
{
    RemoveFromView(pSkaterPresEnt);
}

/// No characters and no render models.
// 0x82F5F440
void SceneCharacterManager::Init()
{
    for (unsigned int i = 0; i < 8; ++i)
    {
        mSceneCharacters[i] = NULL;
        mSceneRenderModels[i] = NULL;
        mRenderModelOwnerships[i] = false;
        mRenderModelSavedEntityTypes[i] = eEntTypOther;
        mRenderModelSavedEntityIndexes[i] = 0;
        mSkaterPresCallbackHandlers[i] = NULL;
    }
}

/// Releases every render model (the scene characters belong to their scenes).
// 0x82F64BE8
void SceneCharacterManager::Purge()
{
    for (unsigned int i = 0; i < 8; ++i)
    {
        RemoveCharacterRenderable(i);
        mSceneCharacters[i] = NULL;
    }
}

// 0x82F57480
void SceneCharacterManager::SetSceneRenderMode(eSceneRenderMode sceneRenderMode)
{
    mSceneRenderMode = sceneRenderMode;
}

/// Adds an entity to the views of the render mode: every view for game scenes, the trick tutorial
/// view for the trickbook.
// 0x82F57490
void SceneCharacterManager::AddToView(Sk8::PresentationEntity *pPresEntity)
{
    if (mSceneRenderMode == SCENE_RENDER_MODE_GAME_NIS)
        AddEntityToRenderViews(pPresEntity, Render::eRenderViewAll);
    else if (mSceneRenderMode == SCENE_RENDER_MODE_TRICKBOOK)
        AddEntityToRenderViews(pPresEntity, Render::eTrickTutorialView);
}

/// Takes an entity out of the views AddToView put it in.
// 0x82F574C8
void SceneCharacterManager::RemoveFromView(Sk8::PresentationEntity *pPresEntity)
{
    if (mSceneRenderMode == SCENE_RENDER_MODE_GAME_NIS)
        RmvEntityFrmRenderViews(pPresEntity, Render::eRenderViewAll);
    else if (mSceneRenderMode == SCENE_RENDER_MODE_TRICKBOOK)
        RmvEntityFrmRenderViews(pPresEntity, Render::eTrickTutorialView);
}

/**
  \brief Creates a scene character playing animPlayName of animDBName, with a render model of schemaName.
  \return  The character, or NULL when the scene loader has no such animation database or the render model fails.
*/
// 0x82F7E2C8
IEntity *SceneCharacterManager::InstanceCharacter(unsigned int sceneHash, const char *schemaName, const char *animDBName, const char *animPlayName)
{
    if (SceneManagerSingleton::Get().GetImpl()->Loader()->GetAnimLoaderData(animDBName) != NULL)
    {
        const int index = FindFreeManagerIndex();
        SceneCharacter *sceneCharacter = new (kMemCategory_Scene, "SceneManagerImpl", EA::Allocator::MEM_PERM) SceneCharacter(index, schemaName, animDBName, animPlayName);
        mSceneCharacters[index] = sceneCharacter;

        assman::cAssetID schemaAssetID = SceneManagerSingleton::Get().GetImpl()->Loader()->GetSchemaAssetID(sceneHash, schemaName);
        const bool clothDisabled = !SceneManagerSingleton::Get().Player()->IsCharacterClothOn();
        if (!sceneCharacter->GetAnim()->IsValid()
            || !InstanceCharacterRenderable(index, sceneCharacter->GetAnim()->GetPlaybackData()->GetSkeleton(), schemaName, schemaAssetID, clothDisabled))
        {
            mSceneCharacters[index] = NULL;
            delete sceneCharacter;
            sceneCharacter = NULL;
        }
        return sceneCharacter;
    }
    else
    {
#line 131
        XCORE_PRINT("Scene", "\n[Scene] Scene character not instanced due to missing anim %s\n", animDBName);
        return NULL;
    }
}

/// Releases a character's render model and slot (the character itself belongs to its scene).
// 0x82F64C40
void SceneCharacterManager::RemoveCharacter(SceneCharacter *sceneCharacter)
{
    const int index = sceneCharacter->GetManagerIndex();
    RemoveCharacterRenderable(index);
    mSceneCharacters[index] = NULL;
}

// 0x82F59DB0
rw::math::vpu::Matrix44 *SceneCharacterManager::GetInvBindPoseBuffer(unsigned int idx)
{
    return mSceneRenderModels[idx]->GetInvBindPoseMatrixBuffer();
}

/// The first index without a render model (asserts and gives 0 when all 8 are in use).
// 0x82F59DD0
int SceneCharacterManager::FindFreeManagerIndex()
{
    unsigned int index = 0;
    while (mSceneRenderModels[index])
    {
        if (++index >= 8)
        {
#line 159
            XCORE_ASSERT_MSG(false, "[Scene] Error: Out of render model indexes");
            return 0;
        }
    }
    return (int)index;
}

/**
  \brief Gives character sceneCharacterIndex a render model.

  "current_player" borrows the player's render model (party play: player 0's; else the career
  skater's), or creates one of the player's recipe; "tutorial_skater" borrows the skater
  presentation's model of the recipe when there is one. A borrowed model keeps its views and gets its
  callbacks, index and type back in RemoveCharacterRenderable; a created one is owned and added to
  the render mode's views.
  \param hir            The character's skeleton.
  \param schemaName     The character recipe name.
  \param schemaAssetID  The recipe (not for "current_player").
  \param clothDisabled  No cloth simulation.
  \return               Whether the character has a render model.
*/
// 0x82F64CA0
bool SceneCharacterManager::InstanceCharacterRenderable(int sceneCharacterIndex, const Anim::HierarchyData *hir, const char *schemaName, assman::cAssetID schemaAssetID, bool clothDisabled)
{
    SkaterRMIPtr_t &renderModel = mSceneRenderModels[sceneCharacterIndex];
    SkaterPresentation &skaterPresentation = Presentation::Get()->GetSkaterPresentation();
    bool result = false;
    bool isCurrentPlayer = false;

    bool isPartyPlay = false;
    if (BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME) != NULL
        && static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo().gameMode == BE::CommonBackEnd::GM_PartyPlay)
    {
        isPartyPlay = true;
    }

    assman::cAssetID assetID = skaterPresentation.GetPlayerRecipeID();
    SkaterPresEntity *playerRenderModel;
    if (!isPartyPlay)
    {
#line 188
        XCORE_PRINT("Scene", "[Scene] Looking up career mode player\n");
        playerRenderModel = skaterPresentation.GetSkaterPresEntity(assetID);
    }
    else
    {
#line 193
        XCORE_PRINT("Scene", "[Scene] Looking up party play mode player\n");
        playerRenderModel = skaterPresentation.GetSkaterPresEntityFromPlayerIndex(0);
    }

    if (rw::core::stdc::StringCompare(schemaName, "current_player") == 0)
        isCurrentPlayer = true;

    ISkaterPresentationEntityCallbacks *callbacks;
    if (isCurrentPlayer)
    {
        if (playerRenderModel != NULL)
        {
            // Borrow the player's model; RemoveCharacterRenderable gives it back.
            renderModel = SkaterRMIPtr_t(playerRenderModel);
            mSkaterPresCallbackHandlers[sceneCharacterIndex] = renderModel->GetPresentationCallbacksHandler();
            mRenderModelSavedEntityIndexes[sceneCharacterIndex] = renderModel->GetIndex();
            mRenderModelSavedEntityTypes[sceneCharacterIndex] = renderModel->GetEntityType();
            mRenderModelOwnerships[sceneCharacterIndex] = false;
            callbacks = this;
            renderModel->SetPresentationCallbacksHandler(callbacks);
            renderModel->SetIndex(sceneCharacterIndex);
            renderModel->SetEntityType(eEntTypNISChar);
            renderModel->SetOpacity(1.0f, false);
            if (mSceneRenderMode == SCENE_RENDER_MODE_TRICKBOOK)
                AddEntityToRenderViews(renderModel.get(), Render::eTrickTutorialView);
            return true;
        }

        Schema::CharacterSchema *schema = SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().GetRegistryObject<Schema::CharacterSchema>(assetID);
        if (schema == NULL)
            return result;

        callbacks = this;
        renderModel = SkaterRMIPtr_t(new SkaterPresEntity(eEntTypNISChar, sceneCharacterIndex, *callbacks, hir, schema, clothDisabled, -1));
        mRenderModelOwnerships[sceneCharacterIndex] = true;
        AddToView(renderModel.get());
        return true;
    }

    char lowerSchemaName[160];
    rw::core::stdc::StringToLowerCase(lowerSchemaName, schemaName);
#line 254
    XCORE_ASSERT_MSG(schemaAssetID != assman::kInvalidAssetID, "NIS SceneCharacterManager recipe assetid is Invalid!");

    Schema::CharacterSchema *schema = SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().GetRegistryObject<Schema::CharacterSchema>(schemaAssetID);
    if (schema == NULL)
        return result;
    if (schema->GetNumParts(0) == 0)
        return result;

    // The tutorial skater borrows the skater presentation's model of the recipe when it has one.
    SkaterPresEntity *existingRenderModel = skaterPresentation.GetSkaterPresEntity(schema->GetAssetID());
    if (rw::core::stdc::StringCompare(schemaName, "tutorial_skater") == 0 && existingRenderModel != NULL)
    {
        renderModel = SkaterRMIPtr_t(existingRenderModel);
        mSkaterPresCallbackHandlers[sceneCharacterIndex] = renderModel->GetPresentationCallbacksHandler();
        mRenderModelSavedEntityIndexes[sceneCharacterIndex] = renderModel->GetIndex();
        mRenderModelSavedEntityTypes[sceneCharacterIndex] = renderModel->GetEntityType();
        mRenderModelOwnerships[sceneCharacterIndex] = false;
        callbacks = this;
        renderModel->SetPresentationCallbacksHandler(callbacks);
        renderModel->SetIndex(sceneCharacterIndex);
        renderModel->SetEntityType(eEntTypNISChar);
        renderModel->SetOpacity(1.0f, false);
        return true;
    }

    callbacks = this;
    renderModel = SkaterRMIPtr_t(new SkaterPresEntity(eEntTypNISChar, sceneCharacterIndex, *callbacks, hir, schema, clothDisabled, -1));
    mRenderModelOwnerships[sceneCharacterIndex] = true;
    AddToView(renderModel.get());
    return true;
}

/// Releases character sceneCharacterIndex's render model: a borrowed one gets its callbacks, index and
/// type back, an owned one leaves the views.
// 0x82F5F500
void SceneCharacterManager::RemoveCharacterRenderable(int sceneCharacterIndex)
{
    SkaterRMIPtr_t &renderModel = mSceneRenderModels[sceneCharacterIndex];
    if (renderModel)
    {
        if (mRenderModelOwnerships[sceneCharacterIndex])
        {
            RemoveFromView(renderModel.get());
            renderModel = NULL;
            mRenderModelOwnerships[sceneCharacterIndex] = false;
        }
        else
        {
            // A borrowed model: give it back its callbacks, index and type.
            if (mSceneRenderMode == SCENE_RENDER_MODE_TRICKBOOK)
                RmvEntityFrmRenderViews(renderModel.get(), Render::eTrickTutorialView);
            renderModel->SetEntityType(mRenderModelSavedEntityTypes[sceneCharacterIndex]);
            renderModel->SetIndex(mRenderModelSavedEntityIndexes[sceneCharacterIndex]);
            renderModel->SetPresentationCallbacksHandler(mSkaterPresCallbackHandlers[sceneCharacterIndex]);
            renderModel = NULL;
        }

        if (mSceneRenderMode == SCENE_RENDER_MODE_TRICKBOOK)
            Render::RenderMan::Get()->GetRenderView(Render::eTrickTutorialView).Clear();
    }
}

} // namespace Scene
} // namespace Sk8
