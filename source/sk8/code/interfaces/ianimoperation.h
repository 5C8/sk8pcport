// (c) Electronic Arts. All Rights Reserved.

/// \file
/// IAnimOperation, the UCOM interface through which other code starts animations on an entity by name.

#ifndef INTERFACES_IANIMOPERATION_H
#define INTERFACES_IANIMOPERATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/FastString.h"
#include "scaffold/util/UCOM.h"

#include <xobjbase.h>

namespace Anim {

/// UCOM interface of an entity whose animations can be driven by name (Sk8::Pedestrian): play, sequence,
/// transition-blend and channel animations, and the cycle swapping percentage.
struct IAnimOperation : public UCOM::IUnknown
{
    // 0x82B207D8
    static const char *_IName()
    {
        return "IAnimOperation";
    }

    // 0x82B207E8
    static const char *(*_IHandle())()
    {
        return _IName;
    }

    // 0x82B27370
    // UCOM::IUnknown's destructor removes the interface from its object.
    virtual ~IAnimOperation()
    {
    }

private:
    IAnimOperation(const IAnimOperation &);

protected:
    // 0x82B27390
    // Registers the interface with owner under _IName.
    IAnimOperation(UCOM::Object *owner)
        : UCOM::IUnknown(owner, _IName)
    {
    }

private:
    const IAnimOperation &operator=(const IAnimOperation &);

public:
    virtual void PlayAnim(const Util::FastString<36> &) = 0;

    virtual void SequenceAnim(const Util::FastString<36> &) = 0;

    virtual void TransitionBlendAnim(const Util::FastString<36> &) = 0;

    virtual void PlayChannelAnim(const Util::FastString<36> &) = 0;

    virtual void SetCycleSwappingPercentage(float) = 0;

    virtual float GetCycleSwappingPercentage() = 0;
};

} // namespace Anim

#endif // INTERFACES_IANIMOPERATION_H
