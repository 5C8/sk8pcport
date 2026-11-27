// sk3_native.h -- the decomp's SK3_* macros in a Skate1PC (native) build: the drop-in the port force-includes.
//
// Added by lane G (integration, 2026-11-21; additive support code, docs/INTEGRATION.md section D).
//
// Use: Skate1PC compiles every decomp translation unit with
//          -include <Skate1PC>/port/xdk_shim/sk8_platform_prelude.h  (as every Skate1PC TU)
//          -include sk8/code/pch.h                                   (game modules)
//          -include support/sk3_native.h                             (this file; decomp TUs only)
// The force-include matters: in the port the decomp's `#include "physics/..."` lines resolve to Skate 1's
// real headers, which do not include sk3_config.h, so a TU that only reached the SK3_* macros through a
// decomp header (e.g. SK3_STR in physicswipeout.cpp) would not see them (native compile trial, lane G).
//
// What the macros become natively (sk3_config.h native branch, sk3_fpu.h, sk3_cvar.h):
//   SK3_F(T) mX;                 T mX;                         (layout is Skate 1's: no offset checks)
//   SK3_VPTR / SK3_SET_VPTR(a)   nothing / ((void)0)           (the compiler owns the vptr)
//   SK3_VIRTUAL(slot)            virtual
//   SK3_PURE                     = 0
//   SK3_CHECK_OFFSET / _SIZE     static_assert(true)           (sk83 offsets mean nothing in Skate 1 objects)
//   SK3_EXTERN(T) x;             extern T x;                   (each global must be DEFINED by the port:
//                                                               docs/integration/externals_map.tsv, kind=global)
//   SK3_STR(addr, "lit")         "lit"
//   SK3_ADDR(field)              &field
//   SK3_VCALL(C, M, obj, ...)    obj->M(...)                   (ordinary virtual dispatch)
//   SK3_GUEST_ADDRESS(p)         (unsigned int)p               (32-bit build: pointer fits)
//   SK3_MUTATE(tag)              false
//   SK3_FMADDS(a,b,c) ...        (float)fma((double)a,(double)b,(double)c)   one rounding to double then one
//                                to float: the recompiler's lowering the A/B gate verified against. The
//                                console's fmadds rounds once to single; fmaf() would be that. They differ
//                                only in rare double-rounding ties (docs/INTEGRATION.md section E).
//   SK3_FSEL / SK3_FRES / SK3_FRSQRTE   sk3_fpu.h helpers (fsel compare; exact reciprocal / rsqrt)
//   SK3_CVAR_INT/FLOAT/BOOL/ENUM static cVar*Ref name(section, key, desc, default...)  = Skate 1's cVar system
//                                (scaffold/core/confman/consolevar.h); the sk83 address argument is dropped
//   SK3_PTR_LOW_BYTE(p)          physstates_externals.h: (unsigned char)p (reproduces an sk83 bug)
// Guest-only macros (never expanded natively; their uses are inside #if defined(SK3_GUEST)):
//   SK3_WA_GET/SET/BINOP (sk3_guest_rwmath.h), SK3_UCOM_SLOT/SUBOBJECT (guest_ea/entity/entity.h),
//   SK3_POINTGRAPH_EVAL (guest_ea/util/pointgraph.h), SK3_SINGLETON_ADDR (guest_ea/.../singletonholder.h),
//   SK3_GUEST_WORDSWAP (sk3_guest.h).
#pragma once

#if defined(SK3_GUEST)
#error "sk3_native.h is the Skate1PC (native) drop-in; the verifier's guest build uses sk3_config.h + sk3_guest.h"
#endif

#ifndef SK3_NATIVE
#define SK3_NATIVE 1
#endif

#include "sk3_config.h"
#include "sk3_fpu.h"

#if defined(__cplusplus)

#include "sk3_cvar.h"

// State-graph factory singletons. Skate 1 declares these typedefs locally in each .cpp that registers
// conditions / behaviours (camera/controllers/game/CameraGraph.cpp, livingworld_ai/state/*.cpp); the
// decomp's graph classes register the same way, so they need the same names. A repeated typedef of the
// same type is legal, so a Skate 1 TU that also declares them is unaffected.
#if !defined(SK3_NATIVE_NO_STATEGRAPH_FACTORIES)
#include "scaffold/util/singletonholder.h"
#include "state/statefactory.h"
namespace StateGraph { class Condition; class ExpressionOperator; class Behaviour; class State; }
typedef StateGraph::Factory<StateGraph::Condition, StateGraph::ExpressionOperator> tConditionFactory;
typedef SingletonHolder<tConditionFactory, DynamicMemorySingletonTypeTraits<tConditionFactory> > tConditionFactorySingleton;
typedef StateGraph::Factory<StateGraph::Behaviour, StateGraph::State> tBehaviourFactory;
typedef SingletonHolder<tBehaviourFactory, DynamicMemorySingletonTypeTraits<tBehaviourFactory> > tBehaviourFactorySingleton;
#endif

#endif  // __cplusplus
