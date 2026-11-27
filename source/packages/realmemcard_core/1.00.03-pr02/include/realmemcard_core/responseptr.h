// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore::ResponsePtr: reference-counted pointer to a Response message, and the compare of a
/// response value with it.

#ifndef REALMEMCARD_CORE_RESPONSEPTR_H
#define REALMEMCARD_CORE_RESPONSEPTR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "messageptr.h"
#include "response.h"

namespace RealmcCore {

/// MessagePtr to a Response (the answer a task gets back from SendMessage): GetValue is the
/// response's value; EMPTY_RESPONSE is a shared empty pointer.
class ResponsePtr : public MessagePtr
{
public:
    static void *operator new(unsigned int, void *);

    // 0x83A50010
    static void *operator new(unsigned int size)
    {
        return AllocateMem("ResponsePtr", size);
    }

    static void operator delete(void *, void *);

    // 0x83A51358
    static void operator delete(void *ptr, unsigned int size)
    {
        FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    ResponsePtr(const Response *);

    ResponsePtr(const ResponsePtr &);

    ResponsePtr();

    virtual ~ResponsePtr();

    static const ResponsePtr &EMPTY_RESPONSE();

    Response::Value GetValue() const;

    // operator= is compiler-generated (PDB attr 0x103; emitted at 0x83A51F10, it calls MessagePtr::operator=).
};

/**
  \brief Compare a response value with the value of the response a ResponsePtr points to.
  \param val  The response value.
  \param rsp  The response.
  \return     True if rsp's value is val.
*/
// 0x83A5AED0
inline bool operator==(const Response::Value &val, const ResponsePtr &rsp)
{
    return(val == rsp.GetValue());
}

} // namespace RealmcCore

#endif // REALMEMCARD_CORE_RESPONSEPTR_H
