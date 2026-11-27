// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::datacontainer::BatchIteratorWrite: writes a data container in batches, each one an iterator
/// range of at most N bytes.

#ifndef RENDERENGINE_DATACONTAINER_BATCHITERATORWRITE_H
#define RENDERENGINE_DATACONTAINER_BATCHITERATORWRITE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace renderengine {

class IteratorWrite;

} // namespace renderengine

namespace rw {
namespace datacontainer {

/// Writes a container of type T (a StateBuffer, for example) in batches of at most N bytes. The
/// container's Lock initializes it with the container's start; each batch hands an iterator (an
/// IteratorWrite) the range from the current write position to N bytes on, cut at the container's end,
/// and the end of a batch moves the write position past what the iterator wrote.
template <typename T, unsigned int N>
class BatchIteratorWrite
{
    struct Limits;
    typedef T Container;
    typedef T *ContainerParam;
    typedef const T *ConstContainerParam;
    T *mContainer;
    void *mWrite;
    unsigned int mJobId;

public:
    template <typename Iterator>
    void BeginBatch(Iterator &iterator);

    template <typename Iterator>
    void EndBatch(Iterator &iterator);

    void Initialize(T *container, unsigned int jobId, void *);

    void Release();

    template <typename Iterator>
    void NextBatch(Iterator &iterator);
};

/**
  \brief Start a batch: point the iterator at the room from the write position to N bytes on, or to
  the end of the container if that comes first.
  \param iterator  The iterator to write the batch with.
*/
// 0x83404B08: BatchIteratorWrite<StateBuffer, 0x80000000>::BeginBatch<IteratorWrite>
template <typename T, unsigned int N>
template <typename Iterator>
inline void BatchIteratorWrite<T, N>::BeginBatch(Iterator &iterator)
{
    void *batchHigh = static_cast<char *>(mWrite) + N;
    void *containerHigh = mContainer->GetHighAddress();

    iterator.SetWriteAddresses(mWrite, batchHigh < containerHigh ? batchHigh : containerHigh);
}

/**
  \brief End a batch: the next batch starts where the iterator stopped writing.
  \param iterator  The iterator the batch was written with.
*/
// 0x833FFE18: BatchIteratorWrite<StateBuffer, 0x80000000>::EndBatch<IteratorWrite>
template <typename T, unsigned int N>
template <typename Iterator>
inline void BatchIteratorWrite<T, N>::EndBatch(Iterator &iterator)
{
    void *low;
    void *written;

    iterator.GetWriteAddresses(low, written);
    mWrite = written;
}

/**
  \brief Start writing a container from its beginning.
  \param container  The container to write.
  \param jobId      The id of the job that writes it.
*/
// 0x833FFE50: BatchIteratorWrite<StateBuffer, 0x80000000>
template <typename T, unsigned int N>
inline void BatchIteratorWrite<T, N>::Initialize(T *container, unsigned int jobId, void *)
{
    mContainer = container;
    mWrite = container->GetLowAddress();
    mJobId = jobId;
}

/**
  \brief End the current batch and start the next one where it stopped.
  \param iterator  The iterator the batches are written with.
*/
// 0x83404D20: BatchIteratorWrite<StateBuffer, 0x80000000>::NextBatch<IteratorWrite>
template <typename T, unsigned int N>
template <typename Iterator>
inline void BatchIteratorWrite<T, N>::NextBatch(Iterator &iterator)
{
    void *low;
    void *written;

    iterator.GetWriteAddresses(low, written);
    mWrite = written;

    void *batchEnd = static_cast<char *>(mWrite) + N;
    void *batchHigh = mContainer->GetHighAddress();

    if (batchEnd < batchHigh)
    {
        batchHigh = batchEnd;
    }

    iterator.SetWriteAddresses(mWrite, batchHigh);
}

} // namespace datacontainer
} // namespace rw

#endif // RENDERENGINE_DATACONTAINER_BATCHITERATORWRITE_H
