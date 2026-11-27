// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::IAttributeChangedNotifiable: told when attribute collections change.

#ifndef INTERFACES_INOTIFIABLE_H
#define INTERFACES_INOTIFIABLE_H

#if defined _MSC_VER
    #pragma once
#endif
#include "interfaces/ischeduler.h"
#include "physics/physicsinventory.h"
namespace Sk8 {

/// Interface of the objects the skater attribute system (Sk8GameTalkProtocol) tells when an attribute collection
/// changes (OnAttributeChangedNotify gets the collection key): camera attributes, challenges, physics.
class IAttributeChangedNotifiable
{
public:
    virtual void OnAttributeChangedNotify(unsigned __int64) = 0;

    // 0x82961700
    virtual ~IAttributeChangedNotifiable()
    {
    }
};

} // namespace Sk8

#endif // INTERFACES_INOTIFIABLE_H
