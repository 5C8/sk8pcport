// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore::Response: the response message of the memory card library.

#ifndef REALMEMCARD_CORE_RESPONSE_H
#define REALMEMCARD_CORE_RESPONSE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "message.h"

namespace RealmcCore {

/// Message that carries a response value (none, or one of four options) to the message processor it is applied to.
class Response : public Message
{
public:
    enum Value
    {
        NONE = 0,
        OPTION1 = 1,
        OPTION2 = 2,
        OPTION3 = 3,
        OPTION4 = 4,
        TOTAL = 5,
    };

private:
    Response::Value mVal;

public:
    static void *operator new(unsigned int, void *);

    // 0x83A50000
    static void *operator new(unsigned int size)
    {
        return AllocateMem("Response", size);
    }

    static void operator delete(void *, void *);

    // 0x83A512B0
    static void operator delete(void *ptr, unsigned int size)
    {
        FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    Response(Response::Value);

    virtual ~Response();

    virtual void Apply(IMessageProcessor *) const;

    // 0x83A4E360
    Response::Value GetValue() const
    {
        return mVal;
    }
};

} // namespace RealmcCore

#endif // REALMEMCARD_CORE_RESPONSE_H
