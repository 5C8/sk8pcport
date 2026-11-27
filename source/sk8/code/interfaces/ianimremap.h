// (c) Electronic Arts. All Rights Reserved.

/// \file
/// IAnimRemap, the UCOM interface through which an entity maps an animation name to the one it really plays.

#ifndef INTERFACES_IANIMREMAP_H
#define INTERFACES_IANIMREMAP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/FastString.h"
#include "scaffold/util/UCOM.h"

#include <xobjbase.h>
#include "singletons/theassetregistry.h"
namespace Anim {

/// UCOM interface of an entity that remaps requested animation names (Sk8::Pedestrian): RemapAnim writes the
/// name to play for a requested one.
struct IAnimRemap : public UCOM::IUnknown
{
    // 0x82AC80E8
    static const char *_IName()
    {
        return "IAnimRemap";
    }

    // 0x82AC80F8
    static const char *(*_IHandle())()
    {
        return _IName;
    }

    // 0x82AD5F50
    // UCOM::IUnknown's destructor removes the interface from its object.
    virtual ~IAnimRemap()
    {
    }

private:
    IAnimRemap(const IAnimRemap &);

protected:
    // 0x82AD5F70
    // Registers the interface with owner under _IName.
    IAnimRemap(UCOM::Object *owner)
        : UCOM::IUnknown(owner, _IName)
    {
    }

private:
    const IAnimRemap &operator=(const IAnimRemap &);

public:
    virtual void RemapAnim(const char *, Util::FastString<36> &) = 0;
};

} // namespace Anim

#endif // INTERFACES_IANIMREMAP_H
