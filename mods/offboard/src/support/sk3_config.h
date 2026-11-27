// sk3_config.h -- one decomp source, two builds (see docs/CONVENTIONS.md, verify/README.md).
//
//   native (default)  plain C++: what Skate1PC compiles (32-bit clang + port/compat). SK3_F(T)
//                     is T, SK3_VIRTUAL(n) is `virtual`, layout checks are off.
//   guest (SK3_GUEST) the same source inside the sk83_na_m verifier build (verify/): every
//                     object lives in big-endian guest memory of the recompiled game. SK3_F(T)
//                     is a byte-swapping wrapper of T's guest size; a pointer member converts to
//                     a host pointer into guest memory; `this` is such a host pointer. Classes
//                     must have exactly the sk83 layout (SK3_CHECK_OFFSET / SK3_CHECK_SIZE are
//                     enforced). Virtual methods are NOT C++-virtual in this build (there is no
//                     host vptr; the guest vtable pointer is the SK3_VPTR member).
//
// Field macro:   SK3_F(type) mName;             any type: scalars, bool, enums, pointers,
//                                              rw::math vpu/fpu types, __vector4, other
//                                              SK3-declared classes, arrays (SK3_F(float) m[3])
// Vtable:        SK3_VPTR                       first line of a ROOT polymorphic class (the guest
//                                              vtable pointer; nothing in native)
//                SK3_VIRTUAL(slot) void F();    instead of `virtual` (slot = sk83 vtable index)
//                SK3_VIRTUAL(3) void G() SK3_PURE;   instead of `= 0` (guest methods are not virtual)
//                SK3_SET_VPTR(0x823EA808)       in a ctor/dtor body: the guest build stores the
//                                              sk83 vtable address (native: the compiler does it)
// Layout:        SK3_CHECK_OFFSET(Class, mMember, 0xA0);   SK3_CHECK_SIZE(Class, 0xC0);
//                (after the class, at namespace scope; private members are fine: the guest
//                build compiles with access control off)
// Strings:       SK3_STR(0x823EA83C, "PhysState_OffBoard")  a string the original returns or
//                stores by address (guest: the sk83 .rdata copy at that address)
// Globals:       SK3_EXTERN(float) kOBIK_MaxCorrectionDist;   a global the code reads (listed in
//                src/externals/<lane>_globals.tsv; guest: a reference into guest memory)
// Address:       SK3_ADDR(mField)               &mField, for passing a scalar / rw::math field
//                                              by pointer to a NOT decompiled function
// Virtual call:  SK3_VCALL(Class, Method, obj, args...)  a call the original makes through the
//                vtable on a class whose own body is decompiled (guest: dispatch through the
//                guest vtable; native: obj->Method(args...))
// Address:       SK3_GUEST_ADDRESS(p)         a pointer the original passes as an integer (job user
//                                              data...): the guest address in the guest build
// Frame local:   SK3_FRAME_LOCAL(T, name, 0x100)  a local whose ADDRESS the original hands to a callee
//                                              that keeps it (job entry points, wait records): the
//                                              guest build places it at the original's r1 + off
// Arg home:      SK3_ARG_HOME(T, name, 1)       the original spills argument register r(3+slot) into the
//                                              caller's parameter save area (entry r1 + 0x14 + 8*slot)
//                                              and hands that address on: the guest build uses that slot
// Nested frame:  SK3_NESTED_FRAME(0x8263EF90)  first line of a decompiled function its decompiled
//                                              caller calls directly: the guest build gives it the
//                                              original's own frame (stack args, frame locals)
// Mutation:      SK3_MUTATE("tag")              false in native; in the guest build true only
//                when --sk3ob_mutate=tag (gate self-test: inject an error, the A/B must see it)
#pragma once

#include "sk3_fpu.h"

#define SK3_CAT_(a, b) a##b
#define SK3_CAT(a, b) SK3_CAT_(a, b)

// T spelled as one type-id (lets SK3_F / SK3_EXTERN take array and function types)
template <class T> struct sk3_identity { typedef T type; };
#define SK3_ID(...) sk3_identity<__VA_ARGS__>::type

#if defined(SK3_GUEST)

#include "sk3_guest.h"
#include "sk3_guest_rwmath.h"

#define SK3_F(...) ::sk3::field_t<__VA_ARGS__>
#define SK3_EXTERN(...) extern ::sk3::field_t<__VA_ARGS__> &
#define SK3_VIRTUAL(slot)
#define SK3_PURE
#define SK3_VPTR ::sk3::GuestVPtr _sk3_vptr;
#define SK3_SET_VPTR(addr) ::sk3::SetVPtr(this, (addr))
#define SK3_CHECK_OFFSET(C, m, off) \
    static_assert(__builtin_offsetof(C, m) == (off), "sk83 layout: " #C "::" #m " is not at " #off)
#define SK3_CHECK_SIZE(C, n) static_assert(sizeof(C) == (n), "sk83 layout: sizeof(" #C ") is not " #n)
#define SK3_STR(addr, lit) ((const char *)::sk3::CheckedString((addr), (lit)))
#define SK3_ADDR(field) ((field).guest_ptr())
#define SK3_VCALL(C, M, obj, ...) ::sk3::VDispatch<&C::M>::call(::sk3::as_ptr(obj), ##__VA_ARGS__)
#define SK3_MUTATE(tag) ::sk3::Mutate(tag)
#define SK3_GUEST_ADDRESS(p) ((unsigned int)::sk3::GuestAddressOf(p))
#define SK3_FRAME_LOCAL(T, name, off) T &name = *::sk3::FrameLocal<T>(off)
#define SK3_ARG_HOME(T, name, slot) ::sk3::field_t<T> &name = *::sk3::ArgHome<::sk3::field_t<T>>(slot)
#define SK3_NESTED_FRAME(addr) const ::sk3::NestedFrame _sk3_nested_frame(addr)

#else  // native

#define SK3_F(...) __VA_ARGS__
#define SK3_EXTERN(...) extern SK3_ID(__VA_ARGS__)
#define SK3_VIRTUAL(slot) virtual
#define SK3_PURE = 0
#define SK3_VPTR
#define SK3_SET_VPTR(addr) ((void)0)
#define SK3_CHECK_OFFSET(C, m, off) static_assert(true, "")
#define SK3_CHECK_SIZE(C, n) static_assert(true, "")
#define SK3_STR(addr, lit) (lit)
#define SK3_ADDR(field) (&(field))
#define SK3_VCALL(C, M, obj, ...) ((obj)->M(__VA_ARGS__))
#define SK3_MUTATE(tag) false
#define SK3_GUEST_ADDRESS(p) ((unsigned int)(unsigned long)(p))
#define SK3_FRAME_LOCAL(T, name, off) T name
#define SK3_ARG_HOME(T, name, slot) T name
#define SK3_NESTED_FRAME(addr) ((void)0)

#endif
