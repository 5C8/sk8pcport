// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::SpotBibleBackend: back-end module of the spot bible (the map's list of tracked spots).

#ifndef BE_MAP_BE_SPOTBIBLE_H
#define BE_MAP_BE_SPOTBIBLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/be.h"
#include "be/be_online.h"

namespace Sk8 {
namespace BE {

/// Back-end module of the spot bible: the spots (own-the-spot challenges) the map lists, with their
/// district, name, description, status, ABD value and position; sets map waypoints and opens a
/// spot's online leaderboard.
class SpotBibleBackend : public IBackEndModule
{
public:
    /// One tracked spot.
    struct sSpotBibleEntry
    {
        unsigned __int64 mKey;
        eMapDistrict mDistrict;
        eastl::basic_string<char,eastl::allocator> mName;
        eastl::basic_string<char,eastl::allocator> mDescription;
        eSpotStatus mStatus;
        int mAbdValue;
        rw::math::vpu::Vector3 mPosition;
    };

    // In-class initializer: the binary has COMDAT copies (0x82088734), no definition.
    static const int kMaxNoSpot = 50;
private:
    SpotBibleBackend::sSpotBibleEntry mSpotList[50];
    int mNumSpotTracked;
    int mCurrentOLBSpotIndex;
    int mInitialSpotIndex;
    unsigned __int64 mCareerNewlyOwnedSpot;

public:
    // 0x838E53E8
    SpotBibleBackend()
        : IBackEndModule(BE_MODULE_SPOTBIBLE),
          mInitialSpotIndex(0)
    {
    }

    // 0x838E5498
    virtual ~SpotBibleBackend()
    {
    }

    virtual void Init();

    virtual void Purge();

    void MyInit();

    // 0x83834FE0
    int GetSpotCount()
    {
        return mNumSpotTracked;
    }

    const char *GetSpotTitle(int index);

    const char *GetSpotDescription(int index);

    int GetSpotABD(int index);

    eSpotStatus GetSpotStatus(int index);

    void SetWayPointAtSpot(int index);

    void OpenOnlineLeaderBoard(int index);

    unsigned __int64 GetPrevOwnedSpotKey(unsigned __int64 currentSpotKey);

    unsigned __int64 GetNextOwnedSpotKey(unsigned __int64 currentSpotKey);

    int GetInitialSpotIndex();

    // 0x82C24318
    void SetCareerNewlyOwnedSpot(unsigned __int64 justOwned)
    {
        mCareerNewlyOwnedSpot = justOwned;
    }

private:
    int GetCurrentSpotIndex(unsigned __int64 currentSpotKey);
};

} // namespace BE
} // namespace Sk8

#endif // BE_MAP_BE_SPOTBIBLE_H
