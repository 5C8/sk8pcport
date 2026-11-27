// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The library's view of the AptValue types: includes every value and object header and declares
/// the shared values (undefined, the global objects and prototypes, the native global functions).
/// Apt.lib shipped without debug info: this header was rebuilt from the binary, the linker map
/// (the globals and their types), the Skate 2 PDB file lists (source\apt\_aptvalue.h) and the
/// Apt 3.02.02 _AptValue.h. It holds what the rebuilt sources need so far.

#ifndef APT__APTVALUE_H
#define APT__APTVALUE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptValue/AptValue.h"
#include "AptValue/aptstring.h"
#include "AptValue/aptinteger.h"
#include "AptValue/aptboolean.h"
#include "AptValue/aptfloat.h"
#include "AptObject/AptObject.h"
#include "AptValue/aptarray.h"
#include "aptnativehash.h"
#include "AptObject/AptNativeFunction.h"

/// What a reference reported to AptValue::sReferenceRegistrationCb points at (its last argument;
/// Apt 3.02.02 _AptInternalDefines.h, a header the 2.03 file lists do not name).
#define APT_REFREG_IS_APTVALUE      0x00000000
#define APT_REFREG_IS_APTCIH        0x00000001
#define APT_REFREG_IS_DISPLAYLIST   0x00000002

// Registers a reference held outside any value with the GC (Apt 3.02.02 _AptInternalDefines.h);
// _SAFE skips a NULL pointer.
#define APT_REGISTER_REFERENCE_ANONYMOUS(pVar, sName, nFlageroo) \
    { \
        AptValue::sReferenceRegistrationCb(NULL, (AptValue *&)pVar, sName, nFlageroo); \
    }

#define APT_REGISTER_REFERENCE_ANONYMOUS_SAFE(pVar, sName, nFlageroo) \
    if (pVar) \
    { \
        AptValue::sReferenceRegistrationCb(NULL, (AptValue *&)pVar, sName, nFlageroo); \
    }

// The same for a reference held by the value pFrom.
#define APT_REGISTER_REFERENCE_FROM_SAFE(pFrom, pVar, sName, nFlageroo) \
    if (pVar) \
    { \
        AptValue::sReferenceRegistrationCb(pFrom, (AptValue *&)pVar, sName, nFlageroo); \
    }

// The same for a reference held by the value `this`.
#define APT_REGISTER_REFERENCE_SAFE(pVar, sName, nFlageroo) \
    if (pVar) \
    { \
        AptValue::sReferenceRegistrationCb(this, (AptValue *&)pVar, sName, nFlageroo); \
    }

/// The movie clip properties AptCIH::GetProceduralProperty / SetProceduralProperty read and
/// write (_x, _y, _xscale ...; the switch cases of both functions).
enum AptProceduralProperty
{
    AptProceduralProperty_X,
    AptProceduralProperty_Y,
    AptProceduralProperty_XScale,
    AptProceduralProperty_YScale,
    AptProceduralProperty_Width,
    AptProceduralProperty_Height,
    AptProceduralProperty_Rotation,
    AptProceduralProperty_Alpha,
    AptProceduralProperty_TR,
    AptProceduralProperty_TG,
    AptProceduralProperty_TB,
    AptProceduralProperty_Visible,
    AptProceduralProperty_NUMBER
};

/// The input word key and button clip events carry (Apt 3.02.02 _AptValue.h).
typedef unsigned int AptInput;
/// The empty input (no key, no button).
extern AptInput gNullInput;

class AptCIHNone;
class AptNone;
struct AptMatrix;
struct AptCXForm;

extern AptNativeFunction *gpCBsetInterval;
extern AptNativeFunction *gpCBclearInterval;
extern AptNativeFunction *gpCBisNaN;
extern AptNativeFunction *gpCBunescape;
extern AptNativeFunction *gpCBescape;
extern AptNativeFunction *gpCBboolean;
extern AptNativeFunction *gpASSetPropFlags;
extern AptMathObj *gpGlobalMathObject;
extern AptKey *gpGlobalKeyObject;
/// The undefined value (shared; reference counting does nothing on it).
extern AptNone *gpUndefinedValue;
/// The undefined character instance handle (replaces references to deleted characters).
extern AptCIHNone *gpUndefinedCIH;
extern AptPrototype *gpObjectPrototype;
extern AptValue *gpGlobalObjectPrototype;
extern AptValue *gpGlobalMovieclipPrototype;
/// The global String object (String.fromCharCode and the like; never deleted before shutdown).
extern AptString *gpGlobalStringObject;
/// The identity transformations (set up by AptValueInitialize).
extern AptMatrix gIdentityMatrix;
extern AptCXForm gIdentityCXForm;
extern int gbLeaksInPool;

void AptValueInitialize(void);

void AptValueShutdown(int bQuiet = 0);

void AptValueShutdownRemaining();

#endif // APT__APTVALUE_H
