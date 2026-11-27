// (c) Electronic Arts. All Rights Reserved.

/// \file
/// IBehaviourSource, the UCOM interface of a transferable behaviour source.

#ifndef INTERFACES_IBEHAVIOURSOURCE_H
#define INTERFACES_IBEHAVIOURSOURCE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/UCOM.h"
#include "state/transferable/transferablebehaviour.h"

#include <xobjbase.h>

namespace Sk8 {

class ILivingEntity;
namespace LivingWorld {

class IBehaviourSink;

/// UCOM interface of a source of transferable behaviours (props such as waypoint groups): the behaviours it holds,
/// the living entity containing it and the behaviour sinks registered with it.
class IBehaviourSource : public UCOM::IUnknown
{
public:
    // 0x82B21F38
    static const char *_IName()
    {
        return "IBehaviourSource";
    }

    static const char *(*_IHandle())()
    {
        return _IName;
    }

    // UCOM::IUnknown's destructor removes the interface from its object.
    virtual ~IBehaviourSource()
    {
    }

private:
    IBehaviourSource(const IBehaviourSource &);

protected:
    // Registers the interface with owner under _IName.
    IBehaviourSource(UCOM::Object *owner)
        : UCOM::IUnknown(owner, _IName)
    {
    }

private:
    const IBehaviourSource &operator=(const IBehaviourSource &);

public:
    virtual rw::math::vpu::Vector3 GetPosition() const = 0;

    virtual void AddTransferableBehaviour(eastl::intrusive_ptr< ::BehaviourGraph::TransferableBehaviour> behaviour) = 0;

    virtual unsigned int GetNumTransferableBehaviours() = 0;

    virtual eastl::intrusive_ptr< ::BehaviourGraph::TransferableBehaviour> GetTransferableBehaviour(unsigned int index) = 0;

    virtual void ForceUnRegisterOfAllSinks() = 0;

    virtual bool CanTransferBehaviourPlugin() const = 0;

    virtual void SetContainingEntity(Sk8::ILivingEntity *entity) = 0;

    // Overloads in source order (the vtable has the const one first, as this compiler orders overloads).
    virtual Sk8::ILivingEntity *GetContainingEntity() = 0;

    virtual const Sk8::ILivingEntity *GetContainingEntity() const = 0;

    virtual void AddBehaviourSink(IBehaviourSink &sink) = 0;

    virtual void RemoveBehaviourSink(IBehaviourSink &sink) = 0;

    virtual unsigned int GetBehaviourSinkCount() const = 0;
};

} // namespace LivingWorld
} // namespace Sk8

#endif // INTERFACES_IBEHAVIOURSOURCE_H
