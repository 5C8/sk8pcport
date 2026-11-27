// (c) Electronic Arts. All Rights Reserved.

/// \file
/// UCOM::Object's interface list: the interfaces of an object, sorted by interface handle.

#include "UCOM.h"

#include "EASTL/algorithm.h"
#include "xcore/impl/memory.h"

namespace UCOM {

/**
  \brief Creates an empty list with room for the expected number of interfaces.
  \param ExpectedInterfaceCount  Number of interfaces to reserve room for.
*/
// 0x83747D68
Object::_IList::_IList(unsigned int ExpectedInterfaceCount)
{
    reserve(ExpectedInterfaceCount);
}

/**
  \brief Destroys the list (the vector frees the entries).
*/
// 0x8373FF68
Object::_IList::~_IList()
{
}

/**
  \brief Adds an interface, after any entries with the same handle.
  \param handle  The interface's handle.
  \param ref     The interface.
*/
// 0x83747DB8
void Object::_IList::Add(const char *(*handle)(), IUnknown *ref)
{
    Object::_IPair pair(handle, ref);

    insert(eastl::upper_bound(begin(), end(), pair), pair);
}

/**
  \brief Finds the interface registered under a handle.
  \param handle  The interface handle.
  \return        The interface, or NULL when none has that handle.
*/
// 0x83741648
IUnknown *Object::_IList::Find(const char *(*handle)()) const
{
    const_iterator iter = eastl::lower_bound(begin(), end(), Object::_IPair(handle, NULL));

    if (iter == end() || iter->handle != handle)
        return NULL;
    else
        return iter->ref;
}

/**
  \brief Finds the handle under which an interface is registered.
  \param pUnk    The interface.
  \param handle  Receives the interface's handle when found; may be NULL.
  \return        Whether the interface is in the list.
*/
// 0x8373A8E8
bool Object::_IList::Find(const IUnknown *pUnk, const char *(**handle)()) const
{
    const_iterator iter = eastl::find_if(begin(), end(), Object::_IPair::_Finder(pUnk));

    if (iter != end())
    {
        if (handle != NULL)
            *handle = iter->handle;
        return true;
    }
    return false;
}

/**
  \brief Removes an interface, which must be in the list.
  \param pUnk  The interface.
*/
// 0x837445A0
#line 46
void Object::_IList::Remove(IUnknown *pUnk)
{
    iterator iter = eastl::remove_if(begin(), end(), Object::_IPair::_Finder(pUnk));
    XCORE_ASSERT(iter != end());
    erase(iter);
}

} // namespace UCOM
