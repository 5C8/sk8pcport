// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DataSystem::IRestoreable: the interface through which replay playback hands recorded frames back to their owner.

#ifndef DATAMAN_IRESTOREABLE_H
#define DATAMAN_IRESTOREABLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include <math.h>

#include "EASTL/fixed_vector.h"

namespace DataSystem {

/// Implemented by an object whose recorded data a DataProvider plays back: Restore receives the
/// frames around the playback time.
class IRestoreable
{
public:
    /// The data Restore receives: up to kRestoreData_MaxFramesRestored recorded frames, the static
    /// (once per recording) data, the playback rate and whether playback runs backwards.
    struct RestoreData
    {
        /// One recorded frame's data block.
        struct FrameRestoreData
        {
            const void *pdata;
            unsigned int datasize;

            FrameRestoreData(const IRestoreable::RestoreData::FrameRestoreData &rhs)
            : pdata(rhs.pdata),
              datasize(rhs.datasize)
            {
            }

            FrameRestoreData(const void *const pdat, unsigned int dsize)
            : pdata(pdat),
              datasize(dsize)
            {
            }

            FrameRestoreData()
            : pdata(NULL),
              datasize(0)
            {
            }

            IRestoreable::RestoreData::FrameRestoreData &operator=(const IRestoreable::RestoreData::FrameRestoreData &rhs)
            {
                pdata = rhs.pdata;
                datasize = rhs.datasize;
                return *this;
            }
        };

        /// The static data block, with a flag set when it differs from the previous one restored.
        struct StaticFrameRestoreData : public IRestoreable::RestoreData::FrameRestoreData
        {
            unsigned int IsDataDifferent : 1;

            StaticFrameRestoreData()
            {
                pdata = NULL;
                datasize = 0;
                IsDataDifferent = 0;
            }
        };

        typedef eastl::fixed_vector<IRestoreable::RestoreData::FrameRestoreData,2,0,eastl::allocator> RestoreDataContainer_t;
        static const int kRestoreData_MaxFramesRestored;
        eastl::fixed_vector<IRestoreable::RestoreData::FrameRestoreData,2,0,eastl::allocator> mRestoreDataContainer;
        IRestoreable::RestoreData::StaticFrameRestoreData mRestoreStaticData;
    private:
        float mRestoreDataRate;
        unsigned int mIsRewinding : 1;

    public:
        RestoreData(float datarate, bool IsRewinding)
        : mRestoreDataRate(datarate),
          mIsRewinding(IsRewinding)
        {
        }

        float GetRestoreRate() const
        {
            return fabsf(mRestoreDataRate);
        }

        bool IsRewinding() const
        {
            return mIsRewinding;
        }
    };

    virtual ~IRestoreable()
    {
    }

    virtual void Restore(const IRestoreable::RestoreData &, float) = 0;
};

} // namespace DataSystem

#endif // DATAMAN_IRESTOREABLE_H
