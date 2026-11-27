// sk3_stategraph_base.h -- sk83 layout of the StateGraph base classes, GUEST build only.
//
// Lane E's conditions / behaviours derive from these in the guest build; the Skate 1 port
// compiles the same classes against Skate 1's own bases (only the bodies travel), so native
// builds must include Skate 1's statgraph headers instead of this file:
//
//   #if defined(SK3_GUEST)
//   #include "sk3_stategraph_base.h"
//   #else
//   #include "<Skate 1 StateGraph header>"
//   #endif
//
// Layout from the sk83 constructors (0x1C bytes each, lane E docs/lane_e.md):
//   StateGraph::Base::Base(Base *parent, IAttributeMap &)          0x82EC01A0
//     +0x00 vtable  +0x04 reference count (atomic, set to 0)  +0x08 name (built from the
//     attribute map by 0x826A0F20)  +0x0C 0  +0x10 parent  +0x14..+0x17 set from the parent
//   StateGraph::Condition::Condition(ExpressionOperator *, IAttributeMap &)   0x82EC3138
//     +0x18 = result of 0x82EBDAF8 (an id read from the attribute map)
//   behaviour base (ctor 0x82EC2FA8, name unknown): +0x18 = its data object (ref counted)
// Member names are role names; the constructors are externals (src/externals/a_support.tsv).
#pragma once
#if !defined(SK3_GUEST)
#error "guest-only: native builds use Skate 1's StateGraph base classes"
#endif
#include "sk3_config.h"

class IAttributeMap;   // global, as in sk83 (mangled ...AAVIAttributeMap@@); lane E: state/StateCommon.h

namespace StateGraph {

using ::IAttributeMap;
// opaque but complete (lane E): generated thunks size the pointee of every pointer argument; these are
// always guest pointers (passed through)
class ExpressionOperator
{
};
class State
{
};

class Base
{
public:
    SK3_VPTR                                  // +0x00
    SK3_F(int) mRefCount;                     // +0x04 (lwarx/stwcx)
    SK3_F(unsigned int) mName;                // +0x08 (string handle from the attribute map)
    SK3_F(unsigned int) mReserved0C;          // +0x0C (zeroed by the ctor)
    SK3_F(Base *) mParent;                    // +0x10
    SK3_F(unsigned int) mParentData14;        // +0x14 (copied from the parent when there is one)

    Base(Base *parent, IAttributeMap &attribs);
    Base() {}   // lane E add: lets generated ctor thunks of derived classes compile (writes nothing)
};
SK3_CHECK_OFFSET(Base, mParent, 0x10);
SK3_CHECK_SIZE(Base, 0x18);

class Condition : public Base
{
public:
    SK3_F(unsigned int) mId;                  // +0x18 (0x82EBDAF8)

    Condition(ExpressionOperator *op, IAttributeMap &attribs);
    Condition() {}   // lane E add (see Base())
};
SK3_CHECK_SIZE(Condition, 0x1C);

class Behaviour : public Base
{
public:
    SK3_F(void *) mData;                      // +0x18 (ref-counted data object)

    Behaviour(State *parent, IAttributeMap &attribs);   // 0x82EC2FA8 (lane E add; external in e.tsv)
    Behaviour() {}   // lane E add (see Base())
};
SK3_CHECK_SIZE(Behaviour, 0x1C);

}  // namespace StateGraph
