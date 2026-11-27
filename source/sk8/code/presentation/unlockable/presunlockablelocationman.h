// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::PresUnlockableLocationMan: the presentation side of the unlockable location manager.

#ifndef PRESENTATION_UNLOCKABLE_PRESUNLOCKABLELOCATIONMAN_H
#define PRESENTATION_UNLOCKABLE_PRESUNLOCKABLELOCATIONMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "unlockable/unlockablelocationman.h"

namespace pegasus {

struct tInstance;

} // namespace pegasus

namespace Sk8 {

/// Unlockable location manager of the presentation (4200 bytes, no members of its own): hands the render instances of
/// unlockable locations to the world presentation. AddToWorld adds one (WorldPresentation::AddRenderInstance),
/// AddToWorldQueue queues one (AddRenderInstanceToQueue), FlushWorldQueue flushes the queue and RemFromWorld removes one
/// (RemRenderInstance).
class PresUnlockableLocationMan : public UnlockableLocationMan
{
public:
    PresUnlockableLocationMan();

    virtual ~PresUnlockableLocationMan();

    virtual void AddToWorld(pegasus::tInstance *pInstance);

    virtual void AddToWorldQueue(pegasus::tInstance *pInstance);

    virtual void FlushWorldQueue();

    virtual void RemFromWorld(pegasus::tInstance *pInstance);
};

} // namespace Sk8

#endif // PRESENTATION_UNLOCKABLE_PRESUNLOCKABLELOCATIONMAN_H
