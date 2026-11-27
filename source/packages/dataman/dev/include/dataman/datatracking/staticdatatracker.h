// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The static data tracker of the data tracking system (DataSystem): data that changes rarely, stored once per change with the frame range it is valid for instead of in every frame.

#ifndef DATAMAN_DATATRACKING_STATICDATATRACKER_H
#define DATAMAN_DATATRACKING_STATICDATATRACKER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "dataman/irestoreable.h"
#include "EASTL/bonus/ring_buffer.h"
#include "EASTL/hash_map.h"
#include "eathread/eathread_mutex.h"
#include "xcore/impl/memory.h"

namespace DataSystem {

class DataBuffer;
class DataTracker;

/// Keeps each data provider's static data (DataProvider::SubmitStaticData) in a buffer of its own,
/// with a header per version naming the frames it is valid for; restoring a frame looks the valid
/// version up. The work is done by Implementation (pimpl), guarded by its mutex.
class StaticDataTracker
{
public:
    /// The tracker's state: per provider id, the provider's static data and its headers.
    class Implementation
    {
    public:
        /// Where one version of a provider's static data is in its buffer and the frames it is valid for.
        class StaticDataHeader
        {
        public:
            static const int kNumBitsInAlignment;
        private:
            unsigned int mDataSize : 18;
            unsigned int mAlignmentRequired : 7;
            unsigned int mDataLocation : 18;
            unsigned int mFrameNumberValidFrom : 25;
            unsigned int mFrameNumberValidTo : 25;

        public:
            StaticDataHeader(unsigned int framenumberfrom, unsigned int framenumberto, unsigned int datasize, unsigned int datalocation, unsigned int alignment);

            StaticDataHeader(unsigned int framenumber, unsigned int datasize, unsigned int datalocation, unsigned int alignment);

            StaticDataHeader();

            unsigned int GetDataSize() const;

            unsigned int GetAlignmentRequired() const;

            unsigned int GetDataLocation() const;

            unsigned int GetFrameNumberValidFrom() const;

            unsigned int GetFrameNumberValidTo() const;

            void SetFrameNumberValidTo(unsigned int framenumber);
        };

        /// One provider's static data: a ring buffer of headers and the data buffer they point into.
        class PerProviderStaticDataInfo
        {
            typedef eastl::ring_buffer<StaticDataTracker::Implementation::StaticDataHeader,eastl::vector<StaticDataTracker::Implementation::StaticDataHeader,eastl::allocator> > StaticDataHeaderContainer_t;
        public:
            static const int MAX_STATIC_DATA_HEADERS_PER_PROVIDER;
            eastl::ring_buffer<StaticDataTracker::Implementation::StaticDataHeader,eastl::vector<StaticDataTracker::Implementation::StaticDataHeader,eastl::allocator> > mStaticDataHeaders;
            DataBuffer *mDataBuffer;
            unsigned int mWriteLocation;
            const void *mLastDataRestored;

            PerProviderStaticDataInfo();

            ~PerProviderStaticDataInfo();

            bool IsInited() const;

            void Init(unsigned int databuffersize);

            void Purge();

            IRestoreable::RestoreData::StaticFrameRestoreData GetStaticData(unsigned int framenumber);

            void WriteStaticData(const DataTracker &datatracker, const void *data, const int size, unsigned int alignment);
        };

        typedef eastl::hash_map<unsigned int,StaticDataTracker::Implementation::PerProviderStaticDataInfo,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,eastl::allocator,0> PerProviderStaticDataInfoContainer_t;
    private:
        eastl::hash_map<unsigned int,StaticDataTracker::Implementation::PerProviderStaticDataInfo,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,eastl::allocator,0> mPerProviderStaticData;
        const DataTracker &mDataTracker;
        EA::Thread::Mutex mMutex;

    public:
        Implementation(const DataTracker &datatracker, int NumProviders);

        void WriteStaticData(unsigned int providerID, const void *data, const int size, unsigned int alignment);

        IRestoreable::RestoreData::StaticFrameRestoreData GetStaticData(unsigned int providerID, unsigned int framenumber);
    };

    /// Writes the static data of a frame range into a serialization buffer (for DataSystem::Serialization::Serializer).
    class Serializer_Implementation
    {
    public:
        enum SerializationPhase
        {
            SerializationPhase_Dormant = 0,
        };

    private:
        StaticDataTracker &mSDTracker;
        unsigned int mStartFrame;
        unsigned int mEndFrame;
        StaticDataTracker::Serializer_Implementation::SerializationPhase mPhase;

    public:
        Serializer_Implementation(StaticDataTracker &sdtracker, unsigned int startframenumber, unsigned int endframenumber);

        ~Serializer_Implementation();

        int Serialize(void *outbuffer, int outbuffersize);

        bool IsFinished() const;
    };

    /// The public face of Serializer_Implementation (pimpl).
    class Serializer
    {
        StaticDataTracker::Serializer_Implementation *pImpl;

    public:
        Serializer(StaticDataTracker &sdtracker, unsigned int startframenumber, unsigned int endframenumber);

        ~Serializer();

        int Serialize(void *outbuffer, int outbuffersize);

        bool IsFinished() const;
    };

    class Deserializer_Implementation;

    /// Reads serialized static data back (declared only: no code of it in the binary).
    class Deserializer
    {
        StaticDataTracker::Deserializer_Implementation *pImpl;

    public:
        Deserializer(StaticDataTracker &, unsigned int, unsigned int);

        ~Deserializer();

        void Deserialize(void *, int);
    };

private:
    StaticDataTracker::Implementation *mpImpl;

public:
    StaticDataTracker(const DataTracker &datatracker, int NumProviders);

    ~StaticDataTracker()
    {
        delete mpImpl;
    }

    void Purge();

    void WriteStaticData(unsigned int providerID, const void *data, const int size, unsigned int alignment);

    IRestoreable::RestoreData::StaticFrameRestoreData GetStaticData(unsigned int providerID, unsigned int framenumber);
};

} // namespace DataSystem

#endif // DATAMAN_DATATRACKING_STATICDATATRACKER_H
