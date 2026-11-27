// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ISkateboard, the UCOM interface of an entity's skateboard (its physics body, reload, sync logging).

#ifndef ENTITY_ISKATEBOARD_H
#define ENTITY_ISKATEBOARD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/UCOM.h"

#include <xobjbase.h>
#include "singletons/thedebugoverlay.h"
#include "util/typelists_algos.h"
#line 17
namespace Sk8 {

class SyncLog;

namespace Physics {

class SkateboardBody;

} // namespace Physics

/// UCOM interface of an entity's skateboard: its physics body, reloading after attribute changes, and
/// sync logging.
struct ISkateboard : public UCOM::IUnknown
{
    // 0x82A19290
    static const char *_IName()
    {
        return "ISkateboard";
    }

    // 0x82A192A0
    static const char *(*_IHandle())()
    {
        return _IName;
    }

    // 0x82D71370
    // UCOM::IUnknown's destructor removes the interface from its object.
    virtual ~ISkateboard()
    {
    }

protected:
    // 0x82D71390
    // Registers the interface with owner under _IName.
    ISkateboard(UCOM::Object *owner)
        : UCOM::IUnknown(owner, _IName)
    {
    }

public:
    virtual Physics::SkateboardBody *GetSkateboardBody() = 0;

    virtual void Reload() = 0;

    virtual void GetSyncLog(SyncLog &) const = 0;
};

} // namespace Sk8

#endif // ENTITY_ISKATEBOARD_H
