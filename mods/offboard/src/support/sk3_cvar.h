// sk3_cvar.h -- console variables, the ONE way decomp sources declare them (both builds):
//
//   SK3_CVAR_FLOAT(kX, 0x833CED94, "Section", "kX", "Desc", def, min, max);   // addr = the sk83 cVar*Ref
//
// Native (Skate 1 form):  static cVarFloatRef kX("Section", "kX", "Desc", def, min, max, NULL);
// Guest: the decomp reads the sk83 cVar*Ref instance at its address instead, exactly as the
// binary does (lane B's layout notes):
//   Int / Float: target = *(u32 *)(ref + 0x28), value at target + 0xD8
//   Bool:        target = *(u32 *)(ref + 0x20); p = *(u32 *)(target + 0xD0);
//                value = p ? *(bool *)p : *(bool *)(target + 0xCD)
// Every read goes to guest memory (a cvar changed in the game's console is seen at once).
#pragma once
#if !defined(SK3_GUEST)
#include "scaffold/core/confman/consolevar.h"
#define SK3_CVAR_INT(name, addr, sec, key, desc, def, mn, mx) static cVarIntRef name(sec, key, desc, def, mn, mx, NULL)
#define SK3_CVAR_FLOAT(name, addr, sec, key, desc, def, mn, mx) static cVarFloatRef name(sec, key, desc, def, mn, mx, NULL)
#define SK3_CVAR_BOOL(name, addr, sec, key, desc, def) static cVarBoolRef name(sec, key, desc, def, NULL)
#define SK3_CVAR_ENUM(name, addr, sec, key, desc, def, values) static cVarEnumRef name(sec, key, desc, def, values, NULL)
#else
#include "sk3_guest.h"

namespace sk3 {

struct CVarIntG
{
    u32 ref;
    int Get() const { return load_be<int>(G(load_be<u32>(G(ref + 0x28)) + 0xD8)); }
    operator int() const { return Get(); }
};
struct CVarFloatG
{
    u32 ref;
    float Get() const { return load_be<float>(G(load_be<u32>(G(ref + 0x28)) + 0xD8)); }
    operator float() const { return Get(); }
};
struct CVarBoolG
{
    u32 ref;
    bool Get() const
    {
        const u32 t = load_be<u32>(G(ref + 0x20));
        const u32 p = load_be<u32>(G(t + 0xD0));
        return p ? *G(p) != 0 : *G(t + 0xCD) != 0;
    }
    operator bool() const { return Get(); }
};
// enum cvar (lane E add): target = *(u32 *)(ref + 0x24), value word at target + 0xD0
// (SFXObj_OffBoard::CheckForFootSteps 0x8263F080: lwz 36(ref) -> lwz 208)
struct CVarEnumG
{
    u32 ref;
    int Get() const { return load_be<int>(G(load_be<u32>(G(ref + 0x24)) + 0xD0)); }
    operator int() const { return Get(); }
};

}  // namespace sk3

// same argument lists as the native forms; `addr` = the sk83 cVar*Ref object
#define SK3_CVAR_INT(name, addr, sec, key, desc, def, mn, mx) static const ::sk3::CVarIntG name{(addr)}
#define SK3_CVAR_FLOAT(name, addr, sec, key, desc, def, mn, mx) static const ::sk3::CVarFloatG name{(addr)}
#define SK3_CVAR_BOOL(name, addr, sec, key, desc, def) static const ::sk3::CVarBoolG name{(addr)}
#define SK3_CVAR_ENUM(name, addr, sec, key, desc, def, values) static const ::sk3::CVarEnumG name{(addr)}
#endif  // SK3_GUEST
