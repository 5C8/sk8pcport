// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::SpotBibleBackend: the spot bible back end (the own-the-spot challenges the map lists, their
/// status and ABD score, map waypoints, and the online leaderboard of a spot).

#include "be_spotbible.h"

#include "be_map.h"
#include "challenge/locationmanager.h"
#include "challenge/progressiondata.h"
#include "challenge/progressionmanager.h"
#include "generated/attribsys/classes/challenges.h"
#include "main/flow/flowman.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"
#include "rw/math/vpu/detail/matrix44affine_type_inline.h"
#include "sim/sim.h"

namespace Sk8 {
namespace BE {

#line 13
// 0x8386C200
void SpotBibleBackend::Init()
{
    // The list is built by MyInit.
}
/// Builds the spot list from the own-the-spot challenges: name, description, status, ABD score (the owner's
/// score of an owned spot, else the challenge's point requirement) and the spot's world position.
// 0x8386C208
void SpotBibleBackend::MyInit()
{
    mCareerNewlyOwnedSpot = (unsigned __int64)-1;
    mCurrentOLBSpotIndex = -1;
    mNumSpotTracked = 0;

    eastl::vector<cImportedChallengeWrapper *> allChallenges;
    allChallenges.clear();
    SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetAllChallenges(eMapProgCategory_OwnTheSpot, &allChallenges);

    int k = 0;
    XCORE_PRINT("FE", "OWN THE SPOT CHALLENGES\n");
    for (eastl::vector<cImportedChallengeWrapper *>::iterator iter = allChallenges.begin(); iter != allChallenges.end(); ++iter, ++k)
    {
        // Only own-the-spot challenges are spots.
        Attrib::Gen::challenges activity((*iter)->mKey, 0);
        if (activity.ChallengeType() == Sk8::Challenge::eChallengeTypes_OwnTheSpot)
        {
            sSpotBibleEntry &entry = mSpotList[mNumSpotTracked];

            entry.mKey = (*iter)->mKey;

            if (activity.Title())
                entry.mName = activity.Title();
            else
                entry.mName = "#NULL TITLE";

            if (activity.Description())
                entry.mDescription = activity.Description();
            else
                entry.mDescription = "#NULL DESCRIPTION";


            entry.mStatus = SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetSpotStatus((*iter)->mKey);
            if (entry.mStatus == eSpotStatus_Owned)
            {
                entry.mAbdValue = SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetSpotABD((*iter)->mKey);
            }
            else
            {
                entry.mAbdValue = activity.PointRequirement();
            }

            if (activity.Location().LocationName)
            {
                const rw::math::vpu::Matrix44Affine &rMatrix = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetLocationManager().GetStreamerLocation(activity.Location().LocationName);
                entry.mPosition = rMatrix.GetW();
            }
            else
            {
                entry.mPosition.Set(0.0f, 0.0f, 0.0f);
            }

            mNumSpotTracked++;
        }
    }
}



// 0x8386C500
void SpotBibleBackend::Purge()
{

}



// 0x8386C508
const char *SpotBibleBackend::GetSpotTitle(int index)
{
    XCORE_ASSERT(index < mNumSpotTracked);
    return mSpotList[index].mName.c_str();
}


// 0x8386C578
const char *SpotBibleBackend::GetSpotDescription(int index)
{
    XCORE_ASSERT(index < mNumSpotTracked);
    return mSpotList[index].mDescription.c_str();
}


// 0x8386C5E8
int SpotBibleBackend::GetSpotABD(int index)
{
    XCORE_ASSERT(index < mNumSpotTracked);
    return mSpotList[index].mAbdValue;
}



// 0x8386C658
eSpotStatus SpotBibleBackend::GetSpotStatus(int index)
{
    XCORE_ASSERT(index < mNumSpotTracked);
    return mSpotList[index].mStatus;
}

/// Puts the map marker on a spot.
// 0x8386C6C8
void SpotBibleBackend::SetWayPointAtSpot(int index)
{
    XCORE_ASSERT(index < mNumSpotTracked);


    rw::math::vpu::Vector2 posOnMainMap = MapBackend::WorldCoordToMapCoord(mSpotList[index].mPosition);
    MapBackend::SetMarkerPosition(posOnMainMap);
}


// 0x8386C748
int SpotBibleBackend::GetInitialSpotIndex()
{
    return mInitialSpotIndex;
}

/// Remembers the spot and, when it is owned, opens its online leaderboard.
// 0x8386C758
void SpotBibleBackend::OpenOnlineLeaderBoard(int index)
{
    XCORE_ASSERT(index < mNumSpotTracked);

    mInitialSpotIndex = index;

    if (mSpotList[index].mStatus == eSpotStatus_Owned)
    {
        mCurrentOLBSpotIndex = index;


        Flow::Manager &manager = SK8App->GetFlowMan();
        Flow::StateMessage_FE_OpenOTSLeaderboard *ots = new (kMemCategory_System, "FlowMessage", 1) Flow::StateMessage_FE_OpenOTSLeaderboard(mSpotList[index].mKey);

        manager.SendMessage(ots);
    }
}
// 0x8386C880
int SpotBibleBackend::GetCurrentSpotIndex(unsigned __int64 currentSpotKey)
{
    for (int i = 0; i < mNumSpotTracked; i++)
    {
        if (mSpotList[i].mKey == currentSpotKey)
        {
            return i;
        }
    }

    XCORE_ASSERT_MSG(false, "Cannot find the current spot!");
    return 0;
}

/// Walks back from the current spot (wrapping around) to the previous owned spot, or the one just owned in the
/// career, makes it the leaderboard's spot and returns its key; -1 when there is none.
// 0x8386C930
unsigned __int64 SpotBibleBackend::GetPrevOwnedSpotKey(unsigned __int64 currentSpotKey)
{
    int k = GetCurrentSpotIndex(currentSpotKey) - 1;


    for (int i = mNumSpotTracked; i > 0; i--, k--)
    {

        if (k < 0)
        {
            k = mNumSpotTracked - 1;
        }


        if (SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetSpotStatus(mSpotList[k].mKey) == eSpotStatus_Owned || mSpotList[k].mKey == mCareerNewlyOwnedSpot)
        {
            mCurrentOLBSpotIndex = k;
            XCORE_PRINT("FE", "Previous Owned Spot is: %s", mSpotList[k].mName.c_str());
            return mSpotList[k].mKey;
        }
    }


    XCORE_ASSERT_MSG(false, "This assert means there's no owned spot while online leader board is open.");
    return (unsigned __int64)-1;
}


/// Walks forward from the current spot (wrapping around) to the next owned spot, as GetPrevOwnedSpotKey.
// 0x8386CAB8
unsigned __int64 SpotBibleBackend::GetNextOwnedSpotKey(unsigned __int64 currentSpotKey)
{
    int k = GetCurrentSpotIndex(currentSpotKey) + 1;


    for (int i = 0; i < mNumSpotTracked; i++, k++)
    {

        if (k >= mNumSpotTracked)
        {
            k = 0;
        }


        if (SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetSpotStatus(mSpotList[k].mKey) == eSpotStatus_Owned || mSpotList[k].mKey == mCareerNewlyOwnedSpot)
        {
            mCurrentOLBSpotIndex = k;
            XCORE_PRINT("FE", "Next Owned Spot is: %s", mSpotList[k].mName.c_str());
            return mSpotList[k].mKey;
        }
    }


    XCORE_ASSERT_MSG(false, "This assert means there's no owned spot while online leader board is open.");
    return (unsigned __int64)-1;
}

} // namespace BE
} // namespace Sk8
