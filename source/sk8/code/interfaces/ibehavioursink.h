// (c) Electronic Arts. All Rights Reserved.

/// \file
/// IBehaviourSink, the UCOM interface of a living world entity that can host a transferable behaviour plugin.

#ifndef INTERFACES_IBEHAVIOURSINK_H
#define INTERFACES_IBEHAVIOURSINK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector3.h"
#include "scaffold/util/UCOM.h"

#include <xobjbase.h>

namespace BehaviourGraph {

class TransferableBehaviour;

} // namespace BehaviourGraph

namespace Sk8 {
namespace LivingWorld {

/// UCOM interface of a living world entity (ILivingEntity) that a transferable behaviour can attach to as its
/// plugin: the entity's position and type, setting, querying and removing the plugin.
class IBehaviourSink : public UCOM::IUnknown
{
public:
    // 0x82B1FFA0
    static const char *_IName()
    {
        return "IBehaviourSink";
    }

    // 0x82B1FFB0
    static const char *(*_IHandle())()
    {
        return _IName;
    }

    // 0x82B26A98
    // UCOM::IUnknown's destructor removes the interface from its object.
    virtual ~IBehaviourSink()
    {
    }

private:
    IBehaviourSink(const IBehaviourSink &);

protected:
    // 0x82B26AB8
    // Registers the interface with owner under _IName.
    IBehaviourSink(UCOM::Object *owner)
        : UCOM::IUnknown(owner, _IName)
    {
    }

private:
    const IBehaviourSink &operator=(const IBehaviourSink &);

public:
    virtual rw::math::vpu::Vector3 GetPosition() const = 0;

    virtual void SetBehaviourPlugin(BehaviourGraph::TransferableBehaviour *) = 0;

    virtual BehaviourGraph::TransferableBehaviour *GetBehaviourPlugin() const = 0;

    virtual bool CanSetBehaviourPlugin(BehaviourGraph::TransferableBehaviour *) = 0;

    virtual void ForceUnRegisterOfPlugin() = 0;

    virtual void RequestBehaviourPluginRemovalDuringStateGraphUpdate() = 0;

    virtual unsigned __int64 GetType() const = 0;
};

} // namespace LivingWorld
} // namespace Sk8

#endif // INTERFACES_IBEHAVIOURSINK_H
