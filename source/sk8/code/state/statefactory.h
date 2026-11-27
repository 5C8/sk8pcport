// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateGraph::Factory: creates state graph objects (conditions, behaviours, transition hooks) by name.

#ifndef STATE_STATEFACTORY_H
#define STATE_STATEFACTORY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "statecondition.h"
#include "xcore/containers/xmap.h"
#include "physics/iphysical.h"
#include "rw/collision/aabbox.h"
#include "rw/collision/volume.h"
#include "rw/collision/featureintersection.h"
#include "rw/math/vpu/matrix44affine.h"
#include "score/trickpattern.h"
#include "util/collector.h"
#line 15
#include "EASTL/internal/red_black_tree.h"
#include "EASTL/map.h"
#include "xcore/containers/xcontainer_common.h"
#include "xcore/containers/xless.h"
#include "livingworld/entity/pedgroup/pedgroup.h"
namespace StateGraph {
/// Creates objects of base type T with parent U from their description: classes register under a name (case-insensitive) and Create builds the one its "name" attribute names.
template <typename T, typename U>
class Factory
{
public:
    // 0x829A7F48: Factory<Condition, ExpressionOperator> (0x829A7F90 <Behaviour, State>, 0x82BDB9C0 <TransitionHook, Transition>, 0x82BDBA08 <TransferCondition, TransferExpression>, 0x82BDBA50 <TransferableBehaviour, NodeBase>)
    Factory() : mbSafeMode(false) {}
    ~Factory();
    // 0x829AF188: Factory<Condition, ExpressionOperator> (0x829AF238, 0x82BE3558, 0x82BE3608, 0x82BE36B8 as for the constructor)
    bool Register(const char *name, T *(*func)(const char *, U *, IAttributeMap &))
    {
        XCORE_ASSERT(mFuncMap.find(name) == mFuncMap.end());
        mFuncMap[name] = func;
        return true;
    }

    /// Registers class C, constructed as C(parent, attr), under name (always returns true).
    // 0x829AFC38: RegisterNewClass<Sk8::Camera::SkaterIsOnRoad> on Factory<Condition, ExpressionOperator> (431 instantiations)
    template <typename C>
    bool RegisterNewClass(const char *name)
    {
        return Register(name, ClassHelper<C>);
    }

    // 0x82FEDDD0: Factory<Condition, ExpressionOperator> (0x82FEDEC0, 0x82FEDFB0, 0x82FEE0A0, 0x82FEE190 as for the constructor)
    T *Create(U *parent, IAttributeMap &attr)
    {
        const char *name = attr.GetString("name");
        typename tFactoryContainer::iterator iter = mFuncMap.find(name);
        if (iter == mFuncMap.end())
        {
            // An unregistered name is an error unless the factory is in safe mode.
            XCORE_ASSERT_MSG(mbSafeMode, "StateFactory Assertion: Couldn't find Function to Map to : %s\n", name);
            return NULL;
        }
        Func func = iter->second;
        return func(iter->first, parent, attr);
    }

    void SetSafeMode(bool);

private:
    typedef T *(*Func)(const char *, U *, IAttributeMap &);
    typedef xcore::xmap<char const *,T * (__cdecl*)(char const *,U *,IAttributeMap &),45,1,xcore::string_no_case_less> tFactoryContainer;

    /**
      \brief The creation function RegisterNewClass registers for class C: allocates it from the state graph
             heap, under the registered name, and constructs it.
      \param name    The registered name (the allocation's debug name).
      \param parent  Parent of the new object.
      \param attr    Its attributes.
      \return        The new object, or NULL when the allocation failed.
    */
    // 0x8296EBA0: ClassHelper<Sk8::Camera::SkaterIsOnRoad> on Factory<Condition, ExpressionOperator>
    // (431 instantiations)
    template <typename C>
    static T *ClassHelper(const char *name, U *parent, IAttributeMap &attr)
    {
        return new (name) C(parent, attr);
    }

    xcore::xmap<char const *,T * (__cdecl*)(char const *,U *,IAttributeMap &),45,1,xcore::string_no_case_less> mFuncMap;
    bool mbSafeMode;
};

} // namespace StateGraph

#endif // STATE_STATEFACTORY_H
