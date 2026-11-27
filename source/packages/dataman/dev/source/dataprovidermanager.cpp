// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The data provider manager (DataSystem::DataProviderManager): the id-sorted collection of data providers and the
/// passes that gather and restore all of them.

#include "dataman/dataprovider.h"
#include "dataman/dataprovidermanager.h"
#include "dataman/datatracking/databuffer.h"
#include "dataman/datatracking/staticdatatracker.h"
#include "dataman/datatracking/subframe.h"
#include "dataman/iprovideable.h"
#include "EASTL/algorithm.h"
#include "EASTL/sort.h"
#include "job_manager/job_scheduler.h"
#include "scaffold/profiling/impl/profileimpl.h"

namespace DataSystem {

/// Comparison for the binary search of a provider by id in the id-sorted collection: provider id < id.
struct FindProvider
{
    bool operator()(const DataProvider *a, unsigned int id) const;
};

/// Ordering of the provider collection: by provider id.
struct SortProviders
{
    bool operator()(const DataProvider *a, const DataProvider *b) const;
};

#line 21

// 0x8391F3D0
bool FindProvider::operator()(const DataProvider *a, unsigned int id) const
{
    return a->GetID() < id;
}

// 0x8391F3E8
bool SortProviders::operator()(const DataProvider *a, const DataProvider *b) const
{
    return a->GetID() < b->GetID();
}

/**
  \brief Creates the manager with room for a number of providers.
  \param jobscheduler  The scheduler the providers' compression jobs run on.
  \param NumProviders  The number of providers to reserve room for.
*/
// 0x83929590
DataProviderManager::DataProviderManager(EA::Jobs::JobScheduler &jobscheduler, int NumProviders)
: mJobScheduler(jobscheduler)
{
    mDataProviders.reserve(NumProviders);
}

/**
  \brief Deletes every provider.
*/
// 0x83926398
DataProviderManager::~DataProviderManager()
{
    for (DataProviderCollection_t::iterator it = mDataProviders.begin(); it != mDataProviders.end(); ++it)
        delete *it;
}

/**
  \brief Creates a provider and adds it to the collection, which stays sorted by id.
  \param providerID            The provider's id.
  \param irestoreable          The object the provider restores data to.
  \param iprovideable          The object the provider gathers data from.
  \param required_buffer_size  The most data the provider submits per frame.
  \return                      The new provider.
*/
// 0x839295F0
DataProvider *DataProviderManager::RequestProvider(unsigned int providerID, IRestoreable *irestoreable, IProvideable *iprovideable, unsigned int required_buffer_size)
{
    DataProvider *pProvider = new DataProvider(providerID, irestoreable, iprovideable, required_buffer_size);
    mDataProviders.push_back(pProvider);
    eastl::quick_sort(mDataProviders.begin(), mDataProviders.end(), SortProviders());
    return pProvider;
}

/**
  \brief Removes a provider from the collection and deletes it.
  \param pdataprovider  The provider.
*/
// 0x839288A8
void DataProviderManager::DeleteProvider(DataProvider *pdataprovider)
{
    mDataProviders.erase(eastl::find(mDataProviders.begin(), mDataProviders.end(), pdataprovider));
    delete pdataprovider;
}

/**
  \brief Finds a provider by id (binary search of the sorted collection).
  \param providerID  The provider's id.
  \return            The provider, or NULL when there is none with that id.
*/
// 0x83926400
DataProvider *DataProviderManager::GetProvider(unsigned int providerID) const
{
    DataProviderCollection_t::const_iterator it = eastl::lower_bound(mDataProviders.begin(), mDataProviders.end(), providerID, FindProvider());
    if (it != mDataProviders.end() && (*it)->GetID() == providerID)
        return *it;
    return NULL;
}

/**
  \brief Gathers this frame's data of every provider into the submission buffer: first every provider's client
         submits and the provider starts its compression (GatherData_All), then the compressed data is collected
         (PostGather_All).
  \param submissionbuffer   The buffer the frame is gathered into.
  \param staticdatatracker  The static data tracker the static submissions go to.
  \param AllowCompression   Whether the data may be compressed.
  \return                   The number of sub frames gathered and the compressed and uncompressed data sizes.
*/
// 0x8392B3C0
DataProviderManager::GatherAllDataInfo DataProviderManager::GatherAllData(DataBuffer *submissionbuffer, StaticDataTracker *staticdatatracker, bool AllowCompression)
{
    GatherAllDataInfo info;
    info.NumSubFrames = 0;
    info.CompressedSize = 0;
    info.UncompressedSize = 0;

    {
#line 85
        PROFILE_SCOPE(GatherData_All);
        for (DataProviderCollection_t::iterator it = mDataProviders.begin(), itEnd = mDataProviders.end(); it != itEnd; ++it)
        {
            // The client submits its data for this frame first.
            IProvideable *pProvideable = (*it)->GetProvideable();
            if (pProvideable != NULL)
                pProvideable->SubmitNow();
            info.NumSubFrames += (*it)->GatherData(mJobScheduler, AllowCompression);
        }
    }

    {
#line 104
        PROFILE_SCOPE(PostGather_All);
        for (DataProviderCollection_t::iterator it = mDataProviders.begin(), itEnd = mDataProviders.end(); it != itEnd; ++it)
            (*it)->PostGather(mJobScheduler, submissionbuffer, staticdatatracker, info.CompressedSize, info.UncompressedSize);
    }

    return info;
}

/**
  \brief Hands one recorded sub frame to its provider (DataProvider::PrepareRestore).
  \param providerID  The id of the sub frame's provider.
  \param pSubframe   The sub frame's header.
  \param Source      The sub frame's data.
  \param frame       Which restore buffer (0: the restored frame, 1: the frame before it).
  \return            The size of the sub frame's data.
*/
// 0x83926470
int DataProviderManager::PrepareRestore(unsigned int providerID, const Subframe *pSubframe, const char *Source, int frame)
{
    return GetProvider(providerID)->PrepareRestore(pSubframe, Source, frame);
}

/**
  \brief Has every provider restore its client from its prepared restore buffers.
  \param staticdatatracker  The static data tracker.
  \param FrameNumber        The frame number restored.
  \param Percentage         Passed to the clients.
  \param DataRate           The playback rate.
  \param IsRewinding        Whether playback is going backwards.
*/
// 0x8392B4E8
void DataProviderManager::RestoreAll(StaticDataTracker *staticdatatracker, unsigned int FrameNumber, float Percentage, float DataRate, bool IsRewinding)
{
    for (DataProviderCollection_t::iterator it = mDataProviders.begin(), itEnd = mDataProviders.end(); it != itEnd; ++it)
        (*it)->DoRestore(staticdatatracker, FrameNumber, Percentage, DataRate, IsRewinding);
}

} // namespace DataSystem
