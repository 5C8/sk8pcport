// (c) Electronic Arts. All Rights Reserved.

/// \file
/// UCOM, a minimal COM-like component model: an Object holds the interfaces (IUnknown subclasses)
/// it implements, registered under their interface handles, and QueryInterface finds one by type.
///
/// The asserts pass __LINE__ to xcore::FailAssert and the binary has those numbers: the #line
/// directives put each assert on its line of the original file.

#ifndef SCAFFOLD_UTIL_UCOM_H
#define SCAFFOLD_UTIL_UCOM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/allocator.h"
#include "EASTL/vector.h"
#include "xcore/impl/assert.h"

#include <xobjbase.h>

namespace UCOM {

class IUnknown;
class Object;

/// A predicate matching one interface pointer (declared only: no code of the binary uses it).
struct Comparator
{
    const IUnknown *_MyPtr;

    Comparator(const IUnknown *);

    bool operator()(const IUnknown *);
};

/**
  \brief A UCOM object: the list of the interfaces it implements, each registered under its
         interface handle (the address of the interface's static _IName function, which returns
         the interface name), sorted by handle. The interfaces register themselves when
         constructed (IUnknown) and unregister when destroyed.
*/
class Object
{
    friend class IUnknown;   // the interfaces add and remove themselves in _mInterfaces

public:
    /**
      \brief Finds the interface T of this object.
      \param out  Receives the interface, or NULL when the object does not implement T.
      \return     Whether the object implements T.
    */
    // 0x827FCF00: Sk8::Skater::ISkaterAnim
    // 0x8296E170: Sk8::Physics::IPhysical
    // 0x82B26148: Sk8::IVehicle
    // 0x82B261A0: Sk8::IActor
    // 0x82B26250: Sk8::IPedestrian
    // 0x82B7E500: Sk8::LivingWorld::IBehaviourSink
    // 0x82B808F8: Sk8::ISecurityGuard
    // 0x82DF5058: Anim::IAnimatable
    // 0x82FE5F38: Anim::IAnimInfo
    // 0x83006300: Sk8::IActionGraph
    // 0x8300B300: Sk8::Skater::ISkaterMotionGraph
    // 0x8307F100: Sk8::IMotionGraph
    template <class T>
    bool QueryInterface(const T **out) const
    {
        *out = static_cast<const T *>(_mInterfaces.Find(T::_IName));
        return *out != 0;
    }

    /**
      \brief Finds the interface T of this object.
      \param out  Receives the interface, or NULL when the object does not implement T.
      \return     Whether the object implements T.
    */
    // 0x827FCF58: Sk8::Skater::ISkaterAnim
    // 0x828C9FF8: Sk8::IWaypointGroup
    // 0x829B6270: Sk8::IPedestrian
    // 0x82A1BAE8: Sk8::ISkateboard
    // 0x82A3DED0: Sk8::IActionGraph
    // 0x82A3DF28: Sk8::IMotionGraph
    // 0x82ACE8A0: Sk8::ICollidable
    // 0x82AD04A0: Sk8::IProp
    // 0x82B261F8: Sk8::IActor
    // 0x82B7E3B0: Anim::IAnimatable
    // 0x82B7E448: Anim::IAnimRemap
    // 0x82B80950: Sk8::ISecurityGuard
    // 0x82D0DC68: Sk8::Physics::IPhysical
    // 0x82FE5EC0: Sk8::Skater::ISkaterMotionGraph
    // 0x83021390: Anim::IChannelAnimatable
    // 0x8306F340: Anim::IAnimOperation
    // 0x83074260: Anim::IAnimInfo
    // 0x8308B7F0: Tests::COM::IAnimatable
    // 0x82ACE4D0: const Sk8::IVehicle
    // 0x82ACE528: const Sk8::IProp
    // 0x82FFCB00: const Sk8::Skater::ISkaterAnim
    // 0x830365B8: const Sk8::Physics::IPhysical
    template <class T>
    bool QueryInterface(T **out)
    {
        *out = static_cast<T *>(_mInterfaces.Find(T::_IName));
        return *out != 0;
    }

    /// One entry of the interface list: an interface and its interface handle.
    struct _IPair
    {
        /// Matches the entry of one interface.
        struct _Finder
        {
            const IUnknown *ref;

            // 0x837330A8
            _Finder(const IUnknown *pUnk)
                : ref(pUnk)
            {
            }

            // 0x837330B0
            bool operator()(const Object::_IPair &rhs) const
            {
                return ref == rhs.ref;
            }
        };

        const char *(*handle)();
        IUnknown *ref;

        // 0x83733050
        _IPair(const char *(*h)(), IUnknown *r)
            : handle(h)
            , ref(r)
        {
        }

        // 0x83733060
        bool operator<(const Object::_IPair &rhs) const
        {
            return handle < rhs.handle;
        }

        // 0x83733078
        bool operator==(const Object::_IPair &rhs) const
        {
            return handle == rhs.handle;
        }

        // 0x83733090
        Object::_IPair &operator=(const Object::_IPair &rhs)
        {
            handle = rhs.handle;
            ref = rhs.ref;
            return *this;
        }
    };

    /// The interface list: the entries sorted by interface handle (UCOM.cpp).
    class _IList : public eastl::vector<Object::_IPair,eastl::allocator>
    {
    public:
        _IList(unsigned int ExpectedInterfaceCount);

        ~_IList();

        void Add(const char *(*handle)(), IUnknown *ref);

        bool Find(const IUnknown *pUnk, const char *(**handle)()) const;

        IUnknown *Find(const char *(*handle)()) const;

        void Remove(IUnknown *pUnk);
    };

private:
    Object::_IList _mInterfaces;

protected:
    /**
      \brief Creates an object with no interfaces yet.
      \param ExpectedInterfaceCount  Number of interfaces to reserve room for.
    */
    // 0x82A3B318
    Object(unsigned int ExpectedInterfaceCount)
        : _mInterfaces(ExpectedInterfaceCount)
    {
    }

    /**
      \brief Destroys the object, whose interfaces must all have been destroyed before.
    */
    // 0x82A40610
    ~Object()
    {
#line 131
        XCORE_ASSERT(_mInterfaces.size()==0);
    }
};

/**
  \brief Base of the UCOM interfaces: registers the interface with its object under the
         interface's handle when constructed, and removes it when destroyed.
*/
class IUnknown
{
    Object *_mCOMObject;

public:
    // 0x827F1B50
    virtual ~IUnknown()
    {
        _mCOMObject->_mInterfaces.Remove(this);
    }

protected:
    /**
      \brief Adds the interface to its object.
      \param owner   The object implementing the interface.
      \param handle  Interface handle (the interface's _IName function), not yet registered with
                     owner.
    */
    // 0x827F1A90
    IUnknown(Object *owner, const char *(*handle)())
        : _mCOMObject(owner)
    {
#line 270
        XCORE_ASSERT(_mCOMObject != 0);
        XCORE_ASSERT(!_mCOMObject->_mInterfaces.Find(handle));
        _mCOMObject->_mInterfaces.Add(handle, this);
    }
};

/**
  \brief Finds the interface T of an object.
  \param object  The object, or NULL.
  \return        The interface, or NULL when object is NULL or does not implement T.
*/
// 0x82809978: Sk8::Skater::ISkaterAnim
// 0x828D3CC8: Sk8::IWaypointGroup
// 0x829BB038: Sk8::IPedestrian
// 0x82A42230: Sk8::IActionGraph
// 0x82A42258: Sk8::IMotionGraph
// 0x82ADA730: Sk8::IProp
// 0x82B2D648: Sk8::IActor
// 0x82B91830: Sk8::ISecurityGuard
template <class T>
inline T *QueryInterface(Object *object)
{
    T *result = NULL;
    if (object != NULL)
    {
        object->QueryInterface(&result);
    }
    return result;
}

/**
  \brief Finds the interface T of a const object.
  \param object  The object, or NULL.
  \return        The interface, or NULL when object is NULL or does not implement T.
*/
// 0x82809950: Sk8::Skater::ISkaterAnim
// 0x82A60CB0: Sk8::Physics::IPhysical
// 0x82B2D5F8: Sk8::IVehicle
// 0x82B2D620: Sk8::IActor
// 0x82B2D670: Sk8::IPedestrian
// 0x82B91808: Sk8::ISecurityGuard
// 0x82DFB7C0: Anim::IAnimatable
template <class T>
inline const T *QueryInterface(const Object *object)
{
    const T *result = NULL;
    if (object != NULL)
    {
        object->QueryInterface(&result);
    }
    return result;
}

} // namespace UCOM

#endif // SCAFFOLD_UTIL_UCOM_H
