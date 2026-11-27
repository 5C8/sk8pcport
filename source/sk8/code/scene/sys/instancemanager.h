// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Scene::InstanceManager: owns instances (scenes) and hands out handles to them.

#ifndef SCENE_SYS_INSTANCEMANAGER_H
#define SCENE_SYS_INSTANCEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/allocator.h"
#include "EASTL/vector.h"
#include "xcore/impl/memory.h"

namespace Sk8 {
namespace Scene {

class Scene;

/// Owns heap instances of U (Scene *) in slots and names them by handles of type T: the low byte of
/// a handle is the slot index plus one, the bits from 16 up a rolling number that changes with every
/// new instance, so the handle of a destroyed instance no longer matches its reused slot.
template <typename T, typename U>
class InstanceManager
{
    /// One slot: the handle of its instance (0 when the slot is free) and the instance.
    template <typename HandleT, typename InstanceT>
    class InstanceWrapper
    {
    public:
        HandleT mHandle;
        InstanceT mInstance;

        // 0x82F57A90: InstanceWrapper<unsigned int, Scene *>
        InstanceWrapper()
        : mHandle(0),
          mInstance(NULL)
        {
        }

        // 0x82F57AA8: InstanceWrapper<unsigned int, Scene *>
        ~InstanceWrapper()
        {
        }
    };

    typedef InstanceWrapper<T, U> InstanceWrapper_t;
    typedef eastl::vector<InstanceWrapper<T, U>,eastl::allocator> InstanceVector_t;

    unsigned int mRollingNum;
    eastl::vector<InstanceWrapper<T, U>,eastl::allocator> mInstanceVector;

public:
    InstanceManager();

    virtual ~InstanceManager();

    T CreateInstance(U instance);

    bool FindInstance(T instanceHandle, U *instance);

    bool DestroyInstance(T instanceHandle);

    unsigned int GetInstanceCount();

    U GetInstanceByIndex(unsigned int index);

    T GetHandleByIndex(unsigned int index);

private:
    bool IsMatchingHandle(T handle, InstanceWrapper<T, U> &wrapper);

    bool FindIterator(T instanceHandle, InstanceWrapper<T, U> *&outIterator);

    unsigned int NextRoll();

    T ApplyRoll(unsigned int num);

    unsigned int RemoveRoll(T num);

    unsigned int GetRoll(T num);
};

/**
  \brief An empty manager.
*/
// 0x82F604D0: InstanceManager<unsigned int, Scene *>
template <typename T, typename U>
inline InstanceManager<T, U>::InstanceManager()
{
    mRollingNum = 0;
}

/**
  \brief Frees the slots (the instances are not deleted).
*/
// 0x82F60510: InstanceManager<unsigned int, Scene *>
template <typename T, typename U>
inline InstanceManager<T, U>::~InstanceManager()
{
}

/**
  \brief Takes ownership of an instance: puts it in the first free slot (or a new one at the end).
  \return The instance's handle.
*/
// 0x82F7BE50: InstanceManager<unsigned int, Scene *>
template <typename T, typename U>
inline T InstanceManager<T, U>::CreateInstance(U instance)
{
    // The slot number (index plus one) of the first free slot, 0 for none.
    unsigned int slot = 0;
    unsigned int index = 1;
    typename InstanceVector_t::iterator it;
    for (it = mInstanceVector.begin(); it != mInstanceVector.end(); ++it, ++index)
    {
        if (it->mHandle == 0)
        {
            slot = index;
            break;
        }
    }

    if (slot == 0)
    {
        mInstanceVector.push_back(InstanceWrapper_t());
        it = mInstanceVector.end() - 1;
        slot = index;
    }

    const T handle = ApplyRoll(slot);
    it->mInstance = instance;
    it->mHandle = handle;
    return handle;
}

/**
  \brief The instance of a handle.
  \param instance  Receives the instance when the handle is valid.
  \return          Whether the handle names a live instance.
*/
// 0x82F60538: InstanceManager<unsigned int, Scene *>
template <typename T, typename U>
inline bool InstanceManager<T, U>::FindInstance(T instanceHandle, U *instance)
{
    // FindIterator's lookup, written out again.
    bool result = false;
    const unsigned int index = RemoveRoll(instanceHandle) - 1;
    if (index < mInstanceVector.size())
    {
        InstanceWrapper_t &wrapper = *(mInstanceVector.begin() + index);
        if (wrapper.mHandle != 0 && IsMatchingHandle(instanceHandle, wrapper))
        {
            *instance = wrapper.mInstance;
            return true;
        }
    }
    return result;
}

/**
  \brief Deletes the instance of a handle and frees its slot.
  \return Whether the handle named a live instance.
*/
// 0x82F6CA98: InstanceManager<unsigned int, Scene *>
template <typename T, typename U>
inline bool InstanceManager<T, U>::DestroyInstance(T instanceHandle)
{
    bool result = false;
    InstanceWrapper_t *pWrapper;
    if (FindIterator(instanceHandle, pWrapper))
    {
        // Binary bug, kept: the slot is erased before it is used, so the instance deleted and the
        // slot cleared are those of the next slot, which the erase moved down (and every later
        // handle's index now points one slot too far).
        mInstanceVector.erase(pWrapper);
        delete pWrapper->mInstance;
        pWrapper->mHandle = 0;
        pWrapper->mInstance = NULL;
        return true;
    }
    return result;
}

/**
  \brief The number of slots (free ones included).
*/
// 0x82F5A9A8: InstanceManager<unsigned int, Scene *>
template <typename T, typename U>
inline unsigned int InstanceManager<T, U>::GetInstanceCount()
{
    return mInstanceVector.size();
}

/**
  \brief The instance in a slot (NULL for a free slot).
*/
// 0x82F5A9C8: InstanceManager<unsigned int, Scene *>
template <typename T, typename U>
inline U InstanceManager<T, U>::GetInstanceByIndex(unsigned int index)
{
    return mInstanceVector.begin()[index].mInstance;
}

/**
  \brief The handle of a slot (0 for a free slot).
*/
// 0x82F5A9E8: InstanceManager<unsigned int, Scene *>
template <typename T, typename U>
inline T InstanceManager<T, U>::GetHandleByIndex(unsigned int index)
{
    return mInstanceVector.begin()[index].mHandle;
}

/**
  \brief Whether a handle has the rolling number of a slot's handle.
*/
// 0x82F5AA80: InstanceManager<unsigned int, Scene *>
template <typename T, typename U>
inline bool InstanceManager<T, U>::IsMatchingHandle(T handle, InstanceWrapper_t &wrapper)
{
    return GetRoll(wrapper.mHandle ^ handle) == 0;
}

/**
  \brief The slot of a handle.
  \param outIterator  Receives the slot when the handle is valid.
  \return             Whether the handle names a live instance.
*/
// 0x82F5AAA0: InstanceManager<unsigned int, Scene *>
template <typename T, typename U>
inline bool InstanceManager<T, U>::FindIterator(T instanceHandle, InstanceWrapper_t *&outIterator)
{
    bool bFound = false;
    const unsigned int index = RemoveRoll(instanceHandle) - 1;
    if (index < mInstanceVector.size())
    {
        InstanceWrapper_t &wrapper = *(mInstanceVector.begin() + index);
        if (wrapper.mHandle != 0 && IsMatchingHandle(instanceHandle, wrapper))
        {
            outIterator = &wrapper;
            bFound = true;
        }
    }
    return bFound;
}

/**
  \brief Advances the rolling number (1 to 0xFFFF).
  \return The new rolling number.
*/
// 0x82F57BD8: InstanceManager<unsigned int, Scene *>
template <typename T, typename U>
inline unsigned int InstanceManager<T, U>::NextRoll()
{
    ++mRollingNum;
    if (mRollingNum == 0 || mRollingNum > 0xFFFF)
        mRollingNum = 1;
    return mRollingNum;
}

/**
  \brief A new handle for a slot: the next rolling number above the slot's index plus one.
*/
// 0x82F5AB18: InstanceManager<unsigned int, Scene *>
template <typename T, typename U>
inline T InstanceManager<T, U>::ApplyRoll(unsigned int num)
{
    return (NextRoll() << 16) | num;
}

/**
  \brief The slot index plus one of a handle (its low byte).
*/
// 0x82F57A80: InstanceManager<unsigned int, Scene *>
template <typename T, typename U>
inline unsigned int InstanceManager<T, U>::RemoveRoll(T num)
{
    return num & 0xFF;
}

/**
  \brief The rolling part of a handle (everything above the low byte).
*/
// 0x82F57C10: InstanceManager<unsigned int, Scene *>
template <typename T, typename U>
inline unsigned int InstanceManager<T, U>::GetRoll(T num)
{
    return num & 0xFFFFFF00;
}

} // namespace Scene
} // namespace Sk8

#endif // SCENE_SYS_INSTANCEMANAGER_H
