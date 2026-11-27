// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::PresUnlockableLocationMan: passes the unlockable locations' render instances to the world presentation.

#include "presunlockablelocationman.h"

#include "presentation/presentation.h"

namespace Sk8 {

// 0x82DF29E0
PresUnlockableLocationMan::PresUnlockableLocationMan()
{
}

// 0x82DF2A30
PresUnlockableLocationMan::~PresUnlockableLocationMan()
{
}

// 0x82E373E8
void PresUnlockableLocationMan::AddToWorld(pegasus::tInstance *pInstance)
{
    Presentation::Get()->GetWorldPresentation().AddRenderInstance(pInstance);
}

// 0x82E37400
void PresUnlockableLocationMan::AddToWorldQueue(pegasus::tInstance *pInstance)
{
    Presentation::Get()->GetWorldPresentation().AddRenderInstanceToQueue(pInstance);
}

// 0x82E17860
void PresUnlockableLocationMan::FlushWorldQueue()
{
    Presentation::Get()->GetWorldPresentation().FlushQueue();
}

// 0x82E0EF58
void PresUnlockableLocationMan::RemFromWorld(pegasus::tInstance *pInstance)
{
    Presentation::Get()->GetWorldPresentation().RemRenderInstance(pInstance);
}

} // namespace Sk8
