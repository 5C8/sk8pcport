// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::CACSkateboard: the Create-a-Character skateboard, built from deck, truck and wheel part recipes.

#include "cacskateboard.h"

#include "be/cac/be_cac.h"
#include "be/cac/cacpartdb.h"
#include "generated/eventsys/messages/cmsgrendercharacter.h"
#include "presentation/presentation.h"
#include "recipes/cacpartsrecipeloader.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/assert.h"

namespace Sk8 {
namespace FE {

// Same typedefs as caccharacter.cpp/cacmanager.cpp (one TU in the fe_lib bulk build, so not file-local).

/// The board's parts by slot (deck, trucks, wheels).
typedef eastl::map<Sk8::BE::PARTSLOT, Sk8::BE::_CACPartID> CACPartMap;

typedef SingletonHolder<Sk8::BE::CACPartDB, DynamicMemorySingletonTypeTraits<Sk8::BE::CACPartDB> > TheCACPartDB;



// Where a replaced board is moved to (below the scene) while it unloads.
const rw::math::vpu::Vector3 CACSkateboard::kOffscreenPos(0.0f, -50.0f, 0.0f);

/**
  \brief Starts unloaded and empty: the deck, truck and wheel slots hold kInvalidPartID until parts are set.
*/
// 0x838167C0
CACSkateboard::CACSkateboard()
: mStatus(eCACSkateboardStatus_Unloaded),
  mSkateboard(NULL),
  mPosition(0.0f, 0.0f, 0.0f),
  mXRotation(0.0f),
  mYRotation(0.0f),
  mParts(),
  mLoading(),
  mUnloading(),
  mBoardRecipeCount(0)
{
    mParts.insert(eastl::make_pair(Sk8::BE::SKATE_DECK, Sk8::BE::kInvalidPartID));
    mParts.insert(eastl::make_pair(Sk8::BE::SKATE_TRUCK, Sk8::BE::kInvalidPartID));
    mParts.insert(eastl::make_pair(Sk8::BE::SKATE_WHEEL, Sk8::BE::kInvalidPartID));
}

// 0x83816988
CACSkateboard::~CACSkateboard()
{
}

/**
  \brief Tells whether every slot (deck, trucks, wheels) holds a part.
  \return  False as soon as one slot holds kInvalidPartID.
*/
// 0x838169E0
bool CACSkateboard::IsValid() const
{
    bool valid = true;
    CACPartMap::const_iterator iter = mParts.begin();
    CACPartMap::const_iterator endparts = mParts.end();
    for (; valid && iter != endparts; ++iter)
    {
        valid = (iter->second != Sk8::BE::kInvalidPartID);
    }

    return valid;
}

/**
  \brief Puts a part into one of the board's slots; a complete board that is not unloading starts swapping.
  \param partid  The part; kInvalidPartID is ignored.
  \param slot    The slot (deck, trucks or wheels); slots the board does not have are ignored.
*/
// 0x83816A88
void CACSkateboard::SetPart(const Sk8::BE::_CACPartID &partid, const Sk8::BE::PARTSLOT slot)
{
    if (partid != Sk8::BE::kInvalidPartID)
    {
        CACPartMap::iterator iter = mParts.find(slot);
        if (iter != mParts.end())
        {
            if (iter->second != partid)
            {
                if (slot == Sk8::BE::SKATE_DECK)
                {
                    // The deck slot takes the display-only variant of the deck.
                    Sk8::BE::CACPartDB *db = &TheCACPartDB::Get();
                    db->GetDisplayOnlySkateboard(iter->second, partid);
                }
                else
                {
                    iter->second = partid;
                }

                if (IsValid() && mStatus != eCACSkateboardStatus_Unloading && mStatus != eCACSkateboardStatus_Unloaded)
                {
                    mStatus = eCACSkateboardStatus_Swapping;
                }
            }
        }
    }
}

/**
  \brief Sets every part of a part map (SetPart for each entry).
  \param parts  The parts by slot.
*/
// 0x83816BC8
void CACSkateboard::SwapParts(const eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator> &parts)
{
    CACPartMap::const_iterator iter = parts.begin();
    CACPartMap::const_iterator endparts = parts.end();
    for (; iter != endparts; ++iter)
    {
        SetPart(iter->second, iter->first);
    }
}

/**
  \brief The board's state machine: shows the first board once loaded, replaces the shown board with the
         newest loaded recipe (older ones are moved off screen and unloaded), starts a new recipe after a
         part swap, and unloads everything on request.
  \param dT  Frame time (unused).
*/
// 0x83816C58
void CACSkateboard::Update(float dT)
{
    switch (mStatus)
    {
        case eCACSkateboardStatus_InitialLoad:
            if (mSkateboard != NULL && mSkateboard->IsLoaded())
            {
                Display();
                mStatus = eCACSkateboardStatus_Idle;
            }
            break;

        case eCACSkateboardStatus_Idle:
        {
            CACSkateboardContainer::iterator iter;
            CACSkateboardContainer::iterator endlist;

            if (!mLoading.empty())
            {
                Schema::CACPartsRecipeLoader *latest = mLoading.back();
                if (latest->IsLoaded())
                {
                    // Move the board being replaced off screen and let it unload.
                    if (mSkateboard != NULL)
                    {
                        rw::math::vpu::Matrix44 mat;
                        GetTransformationMatrix(mat, kOffscreenPos, mXRotation, mYRotation);
                        UpdateTransform(mat);
                        mUnloading.push_back(mSkateboard);
                    }

                    mSkateboard = latest;
                    Display();
                    mLoading.pop_back();

                    // Recipes requested before the newest one are no longer needed.
                    iter = mLoading.begin();
                    endlist = mLoading.end();
                    for (; iter != endlist; ++iter)
                    {
                        mUnloading.push_back(*iter);
                    }
                    mLoading.clear();
                }
            }

            if (!mUnloading.empty())
            {
                iter = mUnloading.begin();
                endlist = mUnloading.end();
                while (iter != endlist)
                {
                    if ((*iter)->IsLoaded())
                    {
                        (*iter)->Unload(NULL);
                        ++iter;
                    }
                    else if ((*iter)->IsUnloaded())
                    {
                        delete *iter;
                        iter = mUnloading.erase(iter);
                        endlist = mUnloading.end();
                    }
                    else
                    {
                        ++iter;
                    }
                }
            }
            break;
        }

        case eCACSkateboardStatus_Swapping:
            if (IsValid())
            {
                eastl::string skatename("");
                skatename.sprintf("cac_board_%d", mBoardRecipeCount++);
                Schema::CACPartsRecipeLoader *newskate = new (kMemCategory_CAC, "CACCharacterManager::DisplaySkateboard", 0) Schema::CACPartsRecipeLoader(skatename.c_str(), mParts);
#line 193
                XCORE_ASSERT(newskate != NULL);
                if (newskate != NULL)
                {
                    newskate->Load();
                    mLoading.push_back(newskate);
                    mStatus = eCACSkateboardStatus_Idle;
                }
            }
            break;

        case eCACSkateboardStatus_Unloading:
            if (mSkateboard == NULL && mLoading.empty() && mUnloading.empty())
            {
                mStatus = eCACSkateboardStatus_Unloaded;
            }
            else
            {
                CACSkateboardContainer::iterator iter;
                CACSkateboardContainer::iterator endlist;

                if (mSkateboard != NULL)
                {
                    if (mSkateboard->IsLoaded())
                    {
                        mSkateboard->Unload(NULL);
                    }
                    else if (mSkateboard->IsUnloaded())
                    {
                        delete mSkateboard;
                        mSkateboard = NULL;
                    }
                }

                if (!mLoading.empty())
                {
                    iter = mLoading.begin();
                    endlist = mLoading.end();
                    for (; iter != endlist; ++iter)
                    {
                        mUnloading.push_back(*iter);
                    }
                    mLoading.clear();
                }

                if (!mUnloading.empty())
                {
                    iter = mUnloading.begin();
                    endlist = mUnloading.end();
                    while (iter != endlist)
                    {
                        if ((*iter)->IsLoaded())
                        {
                            (*iter)->Unload(NULL);
                            ++iter;
                        }
                        else if ((*iter)->IsUnloaded())
                        {
                            delete *iter;
                            iter = mUnloading.erase(iter);
                            endlist = mUnloading.end();
                        }
                        else
                        {
                            ++iter;
                        }
                    }
                }
            }
            break;

        case eCACSkateboardStatus_Unloaded:
            break;

        // eCACSkateboardStatus_Loading is never entered.
        default:
#line 269
            XCORE_ASSERT_MSG(false, "In unspecified state %d in CACSkateboard state machine.", mStatus);
    }
}

/**
  \brief Moves the shown board: sends the render message that updates its transform.
  \param mat  The board's new transform.
*/
// 0x83817348
void CACSkateboard::UpdateTransform(rw::math::vpu::Matrix44 &mat)
{
    if (mSkateboard != NULL)
    {
        cMsgRenderCharacter smsg(mSkateboard->GetAssetID(), stdRecipe, mat, updateTrans);
        Sk8::Presentation::Get()->GetBroadcaster().SendMsg(smsg);
    }
}

/**
  \brief Turns the board about its y axis (the stored rotation is not changed).
  \param rotation  The y rotation to show.
*/
// 0x838173F0
void CACSkateboard::Rotate(float rotation)
{
    rw::math::vpu::Matrix44 mat;
    GetTransformationMatrix(mat, mPosition, mXRotation, rotation);
    UpdateTransform(mat);
}

/**
  \brief Shows the current board recipe at the stored position and rotation (render message with the
         recipe update).
*/
// 0x83817448
void CACSkateboard::Display()
{
    if (mSkateboard != NULL)
    {
        rw::math::vpu::Matrix44 mat;
        GetTransformationMatrix(mat);
        cMsgRenderCharacter smsg(mSkateboard->GetAssetID(), stdRecipe, mat, updateRecipe);
        Sk8::Presentation::Get()->GetBroadcaster().SendMsg(smsg);
    }
}

/**
  \brief Stores a new position and rotation and shows the board there.
  \param pos   The position.
  \param xrot  The x rotation.
  \param yrot  The y rotation.
*/
// 0x83817500
void CACSkateboard::Display(const rw::math::vpu::Vector3 &pos, float xrot, float yrot)
{
    mPosition = pos;
    mXRotation = xrot;
    mYRotation = yrot;
    Display();
}

/**
  \brief Stores a new position and rotation and moves the shown board there (transform update only).
  \param pos   The position.
  \param xrot  The x rotation.
  \param yrot  The y rotation.
*/
// 0x83817560
void CACSkateboard::MoveAndRotate(const rw::math::vpu::Vector3 &pos, float xrot, float yrot)
{
    mPosition = pos;
    mXRotation = xrot;
    mYRotation = yrot;
    rw::math::vpu::Matrix44 mat;
    GetTransformationMatrix(mat);
    UpdateTransform(mat);
}

/**
  \brief Requests the unload of every board recipe (Update finishes it).
*/
// 0x838175D8
void CACSkateboard::Unload()
{
#line 325
    XCORE_ASSERT_MSG(mStatus == eCACSkateboardStatus_Idle, "Unload requested on CACSkateboard when not in the IDLE state. Currently in the %d state.", mStatus);
    mStatus = eCACSkateboardStatus_Unloading;
}

/**
  \brief Starts loading a recipe of the current parts; a board with an empty slot goes straight to idle.
*/
// 0x83817648
void CACSkateboard::Load()
{
#line 331
    XCORE_ASSERT_MSG(mStatus == eCACSkateboardStatus_Unloaded, "Load requested on CACSkateboard when not in the UNLOADED state. Currently in the %d state.", mStatus);
    if (IsValid())
    {
        eastl::string skatename("");
        skatename.sprintf("cac_board_%d", mBoardRecipeCount++);
        mSkateboard = new (kMemCategory_CAC, "CACCharacterManager::DisplaySkateboard", 0) Schema::CACPartsRecipeLoader(skatename.c_str(), mParts);
#line 337
        XCORE_ASSERT(mSkateboard != NULL);
        if (mSkateboard != NULL)
        {
            mSkateboard->Load();
        }
        mStatus = eCACSkateboardStatus_InitialLoad;
    }
    else
    {
        mStatus = eCACSkateboardStatus_Idle;
    }
}

/**
  \brief The board's transform at the stored position and rotation.
  \param mat  Receives the transform.
*/
// 0x838177F0
void CACSkateboard::GetTransformationMatrix(rw::math::vpu::Matrix44 &mat) const
{
    GetTransformationMatrix(mat, mPosition, mXRotation, mYRotation);
}

/**
  \brief Builds a board transform: translation, then y rotation, then x rotation.
  \param mat   Receives the transform.
  \param pos   The position.
  \param xrot  The x rotation.
  \param yrot  The y rotation.
*/
// 0x83817838
void CACSkateboard::GetTransformationMatrix(rw::math::vpu::Matrix44 &mat, const rw::math::vpu::Vector3 &pos, const float xrot, const float yrot) const
{
    mat.SetIdentity();
    mat = rw::math::vpu::Matrix44Translate(mat, pos);
    mat = rw::math::vpu::RotateAroundYAxis(mat, yrot);
    mat = rw::math::vpu::RotateAroundXAxis(mat, xrot);
}

} // namespace FE
} // namespace Sk8
