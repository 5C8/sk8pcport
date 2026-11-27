// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::CACCharacter: the Create-a-Character skater (recipe loading, part swaps, morphs, placement messages).

#include "caccharacter.h"

#include "assets/gameassetmanager.h"
#include "eathread/eathread_mutex.h"
#include "generated/eventsys/messages/cmsgrenderandmorphcharacter.h"
#include "generated/eventsys/messages/cmsgrendercharacter.h"
#include "presentation/presentation.h"
#include "recipes/cacpartsrecipeloader.h"
#include "recipes/schemamanager.h"
#include "rw/core/stdc/string.h"
#include "rw/math/vpu/detail/xbox2/scalar_operation_platform_inline.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/assert.h"

#include <string.h>

// The #line directives put each assert on the line the binary passes as __LINE__.

namespace Sk8 {
namespace FE {

/// The parts of a character by slot (CaC part lists).
typedef eastl::map<Sk8::BE::PARTSLOT, Sk8::BE::_CACPartID> CACPartMap;

typedef SingletonHolder<SchemaManager, DynamicMemorySingletonTypeTraits<SchemaManager> > TheSchemaManager;
typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > TheGameAssetManager;

/// Largest number in a part swap recipe name ("swappart_%d"); the count starts again at 1 after it.
#define CAC_MAX_SWAP_PART_NUM 99999

unsigned int CACCharacter::sSwapPartNum = 1;
bool CACCharacter::sPendingOperationDone;
EA::Thread::Mutex CACCharacter::sPendingOperationDoneMutex(NULL, true);

/**
  \brief Makes the character's recipe loader (not loaded yet: see Load).
  \param name   The character recipe's name.
  \param parts  The parts the character starts with.
*/
// 0x83814EB8
CACCharacter::CACCharacter(const char *name, const eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator> &parts)
    : mFullRecipeOperationInProgressMutex(NULL, true),
      mReplacementPartSchema(NULL),
      mSwapPart(NULL),
      mStatus(eCACCharacterStatus_Unloaded),
      mPosition(0.0f, 0.0f, 0.0f),
      mRotation(0.0f)
{
    mRecipeLoader = new (kMemCategory_CAC, "CACCharacter::mRecipeLoader", 0)
        Schema::CACCharacterRecipeLoader(name, Schema::CharacterSchema::CloneType_EverythingButBlendTargetsClone, parts);
}

// 0x83814FF0
CACCharacter::~CACCharacter()
{
    delete mRecipeLoader;
    mRecipeLoader = NULL;
    delete mSwapPart;
    mSwapPart = NULL;
}

/**
  \brief Starts replacing the parts of the character's recipe with those of partRecipe. The full recipe
         mutex stays locked until the swap is complete (Update, eCACCharacterStatus_Swapping).
  \param partRecipe  The loaded recipe of the new parts.
*/
// 0x838150E8
void CACCharacter::SwapPart(Schema::CharacterSchema *partRecipe)
{
#line 39
    XCORE_ASSERT_MSG(mFullRecipeOperationInProgressMutex.GetLockCount() == 0, "Mutex lock before part swap already locked. Swapping too fast?\n");
    mFullRecipeOperationInProgressMutex.Lock();

#line 42
    XCORE_ASSERT_MSG(partRecipe != NULL, "Given part recipe (to swap CAC character parts with) is NULL!\n");
    mReplacementPartSchema = partRecipe;
    TheSchemaManager::Get().RequestReplace(mRecipeLoader->GetRecipe(), mReplacementPartSchema, PartSwapCompleted);
}

/**
  \brief Queues parts to swap in (Update makes a part recipe of the queue once the character is idle);
         a part queued earlier for the same slot is replaced.
  \param parts  The new parts by slot.
*/
// 0x838151C8
void CACCharacter::SwapParts(const eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator> &parts)
{
    CACPartMap::const_iterator iter = parts.begin();
    CACPartMap::const_iterator endparts = parts.end();
    for (; iter != endparts; ++iter)
    {
        CACPartMap::iterator dest_iter = mPartsQueue.find(iter->first);
        if (dest_iter == mPartsQueue.end())
            mPartsQueue.insert(eastl::make_pair(iter->first, iter->second));
        else
            dest_iter->second = iter->second;
    }
}

/**
  \brief SchemaManager callback: the part replacement SwapPart requested is done (Update picks it up).
*/
// 0x83815310
void CACCharacter::PartSwapCompleted()
{
    EA::Thread::AutoMutex requestMutex(sPendingOperationDoneMutex);
#line 77
    XCORE_ASSERT(!sPendingOperationDone);
    sPendingOperationDone = true;
}

/**
  \brief Runs the character's state machine: initial load, part swaps (queue -> part recipe load ->
         replace -> part recipe unload) and unload.
  \param dT  Frame time (unused).
*/
// 0x83815388
void CACCharacter::Update(float dT)
{
    switch (mStatus)
    {
        case eCACCharacterStatus_Idle:
            if (!mPartsQueue.empty())
            {
                // Each part recipe gets a new name.
                if (sSwapPartNum > CAC_MAX_SWAP_PART_NUM)
                    sSwapPartNum = 1;

                char partSwapRecipeName[32];
                rw::core::stdc::Snprintf(partSwapRecipeName, 32, "swappart_%d", sSwapPartNum);
                mSwapPart = new (kMemCategory_CAC, "CACCharacter::SwapPart", EA::Allocator::MEM_PERM)
                    Schema::CACPartsRecipeLoader(partSwapRecipeName, mPartsQueue);
                mSwapPart->Load();
                ++sSwapPartNum;
                mStatus = eCACCharacterStatus_LoadingSwapRecipe;
                mPartsQueue.clear();
            }
            break;

        case eCACCharacterStatus_InitialLoad:
            if (IsLoaded())
            {
                UpdateMorphs();
                mStatus = eCACCharacterStatus_Idle;
            }
            break;

        case eCACCharacterStatus_LoadingSwapRecipe:
            if (mSwapPart->IsLoaded())
            {
                Schema::CharacterSchema *partRecipe = TheGameAssetManager::Get().GetRegistryObject<Schema::CharacterSchema>(mSwapPart->GetAssetID());
                SwapPart(partRecipe);
                mStatus = eCACCharacterStatus_Swapping;
            }
            break;

        case eCACCharacterStatus_Swapping:
        {
            EA::Thread::AutoMutex requestMutex(sPendingOperationDoneMutex);
            if (sPendingOperationDone)
            {
                // The replacement is done: unload the part recipe, then release the swap.
                if (mSwapPart->IsLoaded())
                {
                    mSwapPart->Unload(NULL);
                }
                else if (mSwapPart->IsUnloaded())
                {
#line 137
                    XCORE_ASSERT_MSG(mFullRecipeOperationInProgressMutex.GetLockCount() == 1, "Apparently a swap was requested, then something else locked (or unlocked) the mutex for swapping parts!\n");
                    XCORE_ASSERT_MSG(mReplacementPartSchema != NULL, "Somehow a swap order was initiated and the part recipe being swapped was NULLified during the op.\n");
                    mReplacementPartSchema = NULL;
                    sPendingOperationDone = false;
                    delete mSwapPart;
                    mSwapPart = NULL;
                    mFullRecipeOperationInProgressMutex.Unlock();
                    mStatus = eCACCharacterStatus_Idle;
                }
            }
            break;
        }

        case eCACCharacterStatus_Unloading:
            if (mRecipeLoader->IsUnloaded())
                mStatus = eCACCharacterStatus_Unloaded;
            break;

        case eCACCharacterStatus_Unloaded:
            break;

        default:
#line 161
            XCORE_ASSERT_MSG(false, "In unspecified state %d in CACCharacter state machine.", mStatus);
            break;
    }
}

/**
  \brief Sends the character's new transform to the presentation.
  \param mat  The character's transform.
  \return     Whether the character has a recipe.
*/
// 0x83815758
bool CACCharacter::UpdateCharacterTransform(rw::math::vpu::Matrix44 &mat)
{
    cMsgRenderCharacter smsg(GetAssetID(), morphRecipe, mat, updateTrans);
    Sk8::Presentation::Get()->GetBroadcaster().SendMsg(smsg);
    return GetRecipe() != NULL;
}

/**
  \brief Turns the character in place.
  \param rotation  The heading, in radians about the Y axis.
*/
// 0x83815810
void CACCharacter::Rotate(float rotation)
{
    rw::math::vpu::Matrix44 mat;
    mat.SetIdentity();
    mat = rw::math::vpu::Matrix44Translate(mat, mPosition);
    mat = rw::math::vpu::RotateAroundYAxis(mat, rotation);
    UpdateCharacterTransform(mat);
}

/**
  \brief Fills the body morphs for the presentation: a pair of weights per body zone, the first for
         negative morph values (their magnitude), the second for positive ones.
  \param morphdata  Receives the morphs (slot OUTER_TORSO).
*/
// 0x83815898
void CACCharacter::GetBodyMorphsForPres(Sk8::tMorphInfo &morphdata) const
{
    int start = Sk8::BE::MZONE_BODYMUSCLE;
    int end = Sk8::BE::MZONE_BODYFATNESS;
    morphdata.eCACMorphSlot = Sk8::BE::OUTER_TORSO;
    int valueIndex = 0;
    int antiValueIndex = 0;
    float morphValue;
    for (int i = start; i <= end; ++i)
    {
        valueIndex = (i - start) * 2;
        antiValueIndex = valueIndex + 1;
        morphdata.vMorphVals[valueIndex] = 0.0f;
        morphdata.vMorphVals[antiValueIndex] = 0.0f;
        morphValue = mRecipeLoader->GetMorphValue((Sk8::BE::MORPH_ZONES)i);
        if (morphValue < 0.0f)
            morphdata.vMorphVals[valueIndex] = rw::math::vpu::Abs(morphValue);
        else
            morphdata.vMorphVals[antiValueIndex] = morphValue;
    }
}

/**
  \brief Fills the head morphs for the presentation: each head zone's value, twice.
  \param morphdata  Receives the morphs (slot ROSTRAL).
*/
// 0x838159D8
void CACCharacter::GetHeadMorphsForPres(Sk8::tMorphInfo &morphdata) const
{
    morphdata.eCACMorphSlot = Sk8::BE::ROSTRAL;
    int start = Sk8::BE::MZONE_HEADSHAPE;
    int end = Sk8::BE::MZONE_TEMPLE;
    float morphValue = 0.0f;
    for (int i = start; i <= end; ++i)
    {
        int valueIndex = (i - start) * 2;
        int antiValueIndex = valueIndex + 1;
        morphValue = mRecipeLoader->GetMorphValue((Sk8::BE::MORPH_ZONES)i);
        morphdata.vMorphVals[valueIndex] = morphValue;
        morphdata.vMorphVals[antiValueIndex] = morphValue;
    }
}

/**
  \brief Places the character and sends it to the presentation with its recipe and morphs.
  \param pos  Where the character stands.
  \param rot  Its heading, in radians about the Y axis.
*/
// 0x83815AB8
void CACCharacter::Display(rw::math::vpu::Vector3 &pos, float rot)
{
    mPosition = pos;
    mRotation = rot;

    rw::math::vpu::Matrix44 mat;
    mat.SetIdentity();
    mat = rw::math::vpu::Matrix44Translate(mat, pos);
    mat = rw::math::vpu::RotateAroundYAxis(mat, rot);

    Sk8::tMorphInfo bodyMorphs;
    GetBodyMorphsForPres(bodyMorphs);
    Sk8::tMorphInfo headMorphs;
    GetHeadMorphsForPres(headMorphs);

    cMsgRenderAndMorphCharacter smsg(GetAssetID(), headMorphs, bodyMorphs, mat, updateRecipe | updateMorphs);
    Sk8::Presentation::Get()->GetBroadcaster().SendMsg(smsg);
}

/**
  \brief Starts unloading the character (it must be idle).
*/
// 0x83815C50
void CACCharacter::Unload()
{
#line 253
    XCORE_ASSERT_MSG(mStatus == eCACCharacterStatus_Idle, "Unload requested on CACCharacter when not in the IDLE state. Currently in the %d state.", mStatus);
    mRecipeLoader->Unload(NULL);
    mStatus = eCACCharacterStatus_Unloading;
}

/**
  \brief Starts loading the character (it must be unloaded).
*/
// 0x83815CD0
void CACCharacter::Load()
{
#line 260
    XCORE_ASSERT_MSG(mStatus == eCACCharacterStatus_Unloaded, "Load requested on CACCharacter when not in the UNLOADED state. Currently in the %d state.", mStatus);
    mRecipeLoader->Load();
    mStatus = eCACCharacterStatus_InitialLoad;
}

/**
  \brief Places the character and sends its new transform to the presentation.
  \param pos  Where the character stands.
  \param rot  Its heading, in radians about the Y axis.
*/
// 0x83815D50
void CACCharacter::MoveAndRotate(rw::math::vpu::Vector3 &pos, float rot)
{
    mPosition = pos;
    mRotation = rot;

    rw::math::vpu::Matrix44 mat;
    mat.SetIdentity();
    mat = rw::math::vpu::Matrix44Translate(mat, pos);
    mat = rw::math::vpu::RotateAroundYAxis(mat, rot);
    UpdateCharacterTransform(mat);
}

} // namespace FE
} // namespace Sk8
